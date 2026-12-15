// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTService_UpdatePursuerTier0.generated.h"

/**
 * 
 */
UCLASS()
class RLWORLD_API UBTService_UpdatePursuerTier0 : public UBTService
{
	GENERATED_BODY()
	
public:
	UBTService_UpdatePursuerTier0();
	
protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	
	UPROPERTY(EditAnywhere, Category = "Tier0")
	float AlertMemorySec = 6.5f;
	
	UPROPERTY(EditAnywhere, Category = "Tier0")
	float PatrolArrivalRadiusCm = 260.0f;
	
	UPROPERTY(EditAnywhere, Category = "Tier0")
	float ClearIntelRadiusCm = 150.0f;
};
