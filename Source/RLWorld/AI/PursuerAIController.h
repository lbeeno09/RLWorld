// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "PursuerAIController.generated.h"

class UBehaviorTree;

/**
 * 
 */
UCLASS()
class RLWORLD_API APursuerAIController : public AAIController
{
	GENERATED_BODY()
	
public:
	void OnEpisodeReset();
	void SetBehaviorTreeActive(bool bEnable);
	
protected:
	virtual void OnPossess(APawn* InPawn) override;
	
	UPROPERTY(EditDefaultsOnly, Category = "AI")
	TObjectPtr<UBehaviorTree> Tier0BehaviorTree = nullptr;;
	
	bool bBehaviorTreeEnabled = true;
};
