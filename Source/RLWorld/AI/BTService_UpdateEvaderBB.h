// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTService_UpdateEvaderBB.generated.h"

/**
 * 
 */
UCLASS()
class RLWORLD_API UBTService_UpdateEvaderBB : public UBTService
{
	GENERATED_BODY()
	
public:
	UBTService_UpdateEvaderBB();
	
protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	
	UPROPERTY(EditAnywhere, Category = "Evader")
	float DirectSprintToExitDistCm = 520.0f;
	
	UPROPERTY(EditAnywhere, Category = "Evader")
	float ThreatEvasionRadiusCm = 350.0f;
	
	UPROPERTY(EditAnywhere, Category = "Evader")
	float SwitcherIntervalSec = 5.5f;

	UPROPERTY(EditAnywhere, Category = "Evader")
	float ExitCommitNoSwitchDistCm = 750.0f;
	
private:
	float LastSwitchTimeSec = 0.0f;
};
