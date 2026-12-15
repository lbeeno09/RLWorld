// Fill out your copyright notice in the Description page of Project Settings.

#include "EvaderAIController.h"

#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"

void AEvaderAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	
	if (BehaviorTreeAsset)
	{
		RunBehaviorTree(BehaviorTreeAsset);
	}
}

void AEvaderAIController::OnEpisodeReset()
{
	StopMovement();
	
	if (UBlackboardComponent* BB = GetBlackboardComponent())
	{
		BB->ClearValue(TEXT("TargetExitLocation"));
		BB->ClearValue(TEXT("CoverLocation"));
		BB->ClearValue(TEXT("bUseCoverEQS"));
	}
	
	if (UBehaviorTreeComponent* BTComp = Cast<UBehaviorTreeComponent>(BrainComponent))
	{
		BTComp->RestartTree();
	}
}
