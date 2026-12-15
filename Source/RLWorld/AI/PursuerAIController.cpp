// Fill out your copyright notice in the Description page of Project Settings.

#include "PursuerAIController.h"

#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Config/ExperimentType.h"

void APursuerAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	
	if (bBehaviorTreeEnabled && Tier0BehaviorTree)
	{
		RunBehaviorTree(Tier0BehaviorTree);
	}
}

void APursuerAIController::OnEpisodeReset()
{
	StopMovement();
	if (!bBehaviorTreeEnabled)
	{
		return;
	}
	
	if (UBlackboardComponent* BB = GetBlackboardComponent())
	{
		BB->SetValueAsEnum(TEXT("AlertState"), static_cast<uint8>(EPursuerAlertState::Patrol));
		BB->ClearValue(TEXT("TargetLocation"));
		BB->ClearValue(TEXT("PatrolLocation"));
		BB->ClearValue(TEXT("FlankLocation"));
	}
	
	if (UBehaviorTreeComponent* BTComp = Cast<UBehaviorTreeComponent>(BrainComponent))
	{
		BTComp->RestartTree();
	}
}

void APursuerAIController::SetBehaviorTreeActive(bool bEnable)
{
	bBehaviorTreeEnabled = bEnable;
	if (!bEnable)
	{
		StopMovement();
		if (BrainComponent)
		{
			BrainComponent->StopLogic(TEXT("Switched to RL Control"));
		}
	}
	else if (Tier0BehaviorTree && GetPawn())
	{
		RunBehaviorTree(Tier0BehaviorTree);
	}
}
