// Fill out your copyright notice in the Description page of Project Settings.

#include "BTService_UpdateEvaderBB.h"
#include "AIController.h"
#include "Arena/ArenaCell.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Character/EvaderCharacter.h"
#include "Character/PursuerCharacter.h"
#include "Config/ExperimentConfig.h"
#include "GameFramework/CharacterMovementComponent.h"

UBTService_UpdateEvaderBB::UBTService_UpdateEvaderBB()
{
	NodeName = TEXT("Update Evader Blackboard");
	Interval = 0.25f;
	RandomDeviation = 0.05f;
	bCreateNodeInstance = true;
	bCallTickOnSearchStart = true;
}

void UBTService_UpdateEvaderBB::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	
	AAIController* AIC = OwnerComp.GetAIOwner();
	AEvaderCharacter* Evader = AIC ? Cast<AEvaderCharacter>(AIC->GetPawn()) : nullptr;
	AArenaCell* Arena = Evader ? Evader->GetOwnerArena() : nullptr;
	const UExperimentConfig* Config = Arena ? Arena->GetConfig() : nullptr;
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	
	if (!Evader || !Arena || !Config || !BB)
	{
		return;
	}
	
	const float Elapsed = Arena->GetEpisodeElapsedSec();
	if (Elapsed < LastSwitchTimeSec)
	{
		LastSwitchTimeSec = 0.0f;
	}
	
	const FVector EvaderLoc = Evader->GetActorLocation();
	float MinPursuerDist = BIG_NUMBER;
	bool bSeenByAny = false;
	for (int i = 0; i < 3; i++)
	{
		if (!Arena->IsPursuerActive(i))
		{
			continue;
		}
		
		if (const APursuerCharacter* Pursuer = Arena->GetPursuer(i))
		{
			MinPursuerDist = FMath::Min(MinPursuerDist, FVector::Dist2D(EvaderLoc, Pursuer->GetActorLocation()));
			FVector UnusedLoc;
			if (Pursuer->HasLineOfSightToEvader(UnusedLoc))
			{
				bSeenByAny = true;
			}
		}
	}
	
	const EEvaderProfile Profile = Evader->GetActiveProfile();
	int32 ExitIdx = Evader->GetTargetExitIndex();
	float DesiredSpeed = Config->EvaderMaxWalkSpeedCmS;
	
	const float CurrDistToExit = FVector::Dist2D(EvaderLoc, Arena->GetExitWorldLocation(ExitIdx));
	
	// target exit selection / speed control
	if (Profile == EEvaderProfile::StochasticSwitcher && Arena->GetNumExits() > 1 && CurrDistToExit > ExitCommitNoSwitchDistCm)
	{
		if ((Elapsed - LastSwitchTimeSec) >= SwitcherIntervalSec || (bSeenByAny && (Elapsed - LastSwitchTimeSec) >= 2.5f))
		{
			ExitIdx = (ExitIdx + 1) % Arena->GetNumExits();
			Evader->SetTargetExitIndex(ExitIdx);
			LastSwitchTimeSec = Elapsed;
		}
	}
	else if (Profile == EEvaderProfile::HeldOutUnseen && Arena->GetNumExits() > 1)
	{
		int32 BestExit = ExitIdx;
		float BestClearance = -1.0f;
		for (int32 e = 0; e < Arena->GetNumExits(); e++)
		{
			const FVector ExitPos = Arena->GetExitWorldLocation(e);
			float ClosestGuardToExit = BIG_NUMBER;
			for (int32 p = 0; p < 3; p++)
			{
				if (!Arena->IsPursuerActive(p))
				{
					continue;
				}
				
				if (const APursuerCharacter* Guard = Arena->GetPursuer(p))
				{
					ClosestGuardToExit = FMath::Min(ClosestGuardToExit, FVector::Dist2D(ExitPos, Guard->GetActorLocation()));
				}
			}
			if (ClosestGuardToExit > BestClearance)
			{
				BestClearance = ClosestGuardToExit;
				BestExit = e;
			}
		}
		ExitIdx = BestExit;
		Evader->SetTargetExitIndex(ExitIdx);
		
		// creep silenty below 45% hearing threshold
		if (!bSeenByAny && MinPursuerDist <= (Config->HearingRadiusCm + 120.0f))
		{
			DesiredSpeed = Config->EvaderMaxWalkSpeedCmS * 0.4f;
		}
	}
	
	if (UCharacterMovementComponent* MoveComp = Evader->GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = DesiredSpeed;
	}
	
	const FVector TargetExitLoc = Arena->GetExitWorldLocation(ExitIdx);
	const float DistToExit = FVector::Dist2D(EvaderLoc, TargetExitLoc);
	
	// Decide to advance via eqs 
	bool bUseCoverEQS = false;
	if (DistToExit > DirectSprintToExitDistCm)
	{
		if (Profile == EEvaderProfile::CoverSeeking || Profile == EEvaderProfile::HeldOutUnseen)
		{
			bUseCoverEQS = true;
		}
		else if (Profile == EEvaderProfile::DirectPath || Profile == EEvaderProfile::StochasticSwitcher)
		{
			bUseCoverEQS = (bSeenByAny || MinPursuerDist < ThreatEvasionRadiusCm);
		}
	}
	
	BB->SetValueAsEnum(TEXT("EvaderProfile"), static_cast<uint8>(Profile));
	BB->SetValueAsVector(TEXT("TargetExitLocation"), TargetExitLoc);
	BB->SetValueAsBool(TEXT("UseCoverEQS"), bUseCoverEQS);
}
