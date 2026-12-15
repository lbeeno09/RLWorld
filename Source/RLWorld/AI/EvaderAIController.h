// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "EvaderAIController.generated.h"

class UBehaviorTree;

/**
 * 
 */
UCLASS()
class RLWORLD_API AEvaderAIController : public AAIController
{
	GENERATED_BODY()

public:
	void OnEpisodeReset();
	
protected:
	virtual void OnPossess(APawn* InPawn) override;
	
	UPROPERTY(EditDefaultsOnly, Category = "AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset = nullptr;;
};
