// Fill out your copyright notice in the Description page of Project Settings.

#include "BTService_UpdatePursuerTier0.h"

#include "AIController.h"
#include "Arena/ArenaCell.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Character/PursuerCharacter.h"
#include "Navigation/PathFollowingComponent.h"

UBTService_UpdatePursuerTier0::UBTService_UpdatePursuerTier0()
{
	NodeName = TEXT("Update Pursuer Tier 0 Intel");
	Interval = 0.2f;
	RandomDeviation = 0.02f;
	bCallTickOnSearchStart = true;
}

void UBTService_UpdatePursuerTier0::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	
	AAIController* AIC = OwnerComp.GetAIOwner();
	APursuerCharacter* Pursuer = AIC ? Cast<APursuerCharacter>(AIC->GetPawn()) : nullptr;
	AArenaCell* Arena = Pursuer ? Pursuer->GetOwnerArena() : nullptr;
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	
	if (!Pursuer || !Arena || !BB)
	{
		return;
	}
	
	const int32 Slot = Pursuer->GetPursuerSlotIndex();
	FVector PerceivedLoc = FVector::ZeroVector;
	
	// Direct Visual sighting => chase + broadcast to shared intel
	if (Pursuer->HasLineOfSightToEvader(PerceivedLoc))
	{
		Arena->ReportTier0Intel(Slot, PerceivedLoc);
		BB->SetValueAsEnum(TEXT("AlertState"), static_cast<uint8>(EPursuerAlertState::Chase));
		BB->SetValueAsVector(TEXT("TargetLocation"), PerceivedLoc);
		BB->ClearValue(TEXT("FlankLocation"));
		
		return;
	}
	
	// Footstep hearing => Search + broadcast to shared intel
	if (Pursuer->CanHearEvader(PerceivedLoc))
	{
		Arena->ReportTier0Intel(Slot, PerceivedLoc);
		BB->SetValueAsEnum(TEXT("AlertState"), static_cast<uint8>(EPursuerAlertState::Search));
		BB->SetValueAsVector(TEXT("TargetLocation"), PerceivedLoc);
		if (!BB->IsVectorValueSet(TEXT("FlankLocation")))
		{
			BB->SetValueAsVector(TEXT("FlankLocation"), PerceivedLoc);
		}
		
		return;
	}
	
	// Squad shared intel fresh => search/flank around last know loc
	if (Arena->IsTier0AlertFresh(AlertMemorySec))
	{
		const FVector LastKnown = Arena->GetTier0Intel().LastKnownEvaderLoc;
		if (FVector::Dist2D(Pursuer->GetActorLocation(), LastKnown) <= ClearIntelRadiusCm)
		{
			Arena->ClearTier0Intel();
			BB->ClearValue(TEXT("FlankLocation"));
		}
		else
		{
			BB->SetValueAsEnum(TEXT("AlertState"), static_cast<uint8>(EPursuerAlertState::Search));
			BB->SetValueAsVector(TEXT("TargetLocation"), Arena->GetTier0Intel().LastKnownEvaderLoc);
			if (!BB->IsVectorValueSet(TEXT("FlankLocation")))
			{
				BB->SetValueAsVector(TEXT("FlankLocation"), LastKnown);
			}

			return;
		}
	}
	
	// no fresh intel => patrol lane
	BB->SetValueAsEnum(TEXT("AlertState"), static_cast<uint8>(EPursuerAlertState::Patrol));
	BB->ClearValue(TEXT("FlankLocation"));
	
	const bool bHasPatrol = BB->IsVectorValueSet(TEXT("PatrolLocation"));
	const FVector CurrentPatrol = bHasPatrol ? BB->GetValueAsVector(TEXT("PatrolLocation")) : FVector::ZeroVector;
	const bool bIsIdle = (AIC->GetMoveStatus() == EPathFollowingStatus::Idle);
	
	if (!bHasPatrol || bIsIdle || FVector::Dist2D(Pursuer->GetActorLocation(), CurrentPatrol) <= PatrolArrivalRadiusCm)
	{
		BB->SetValueAsVector(TEXT("PatrolLocation"), Arena->GetPatrolPointForSlot(Slot));
	}
}
