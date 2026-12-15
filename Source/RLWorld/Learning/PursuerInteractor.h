// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LearningAgentsInteractor.h"
#include "PursuerInteractor.generated.h"

/**
 * 
 */
UCLASS(Blueprintable, BlueprintType)
class RLWORLD_API UPursuerInteractor : public ULearningAgentsInteractor
{
	GENERATED_BODY()
	
public:
	// 16 base features + 2 * VisionRayCount (default 11rays) => 38 floats
	virtual void SpecifyAgentObservation_Implementation(FLearningAgentsObservationSchemaElement& OutObservationSchemaElement, ULearningAgentsObservationSchema* InObservationSchema) override;
	virtual void GatherAgentObservation_Implementation(FLearningAgentsObservationObjectElement& OutObservationObjectElement, ULearningAgentsObservationObject* InObservationObject, const int32 AgentId) override;
	virtual void SpecifyAgentAction_Implementation(FLearningAgentsActionSchemaElement& OutActionSchemaElement, ULearningAgentsActionSchema* InActionSchema) override;
	virtual void PerformAgentAction_Implementation(const ULearningAgentsActionObject* InActionObject, const FLearningAgentsActionObjectElement& InActionObjectElement, const int32 AgentId) override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL")
	int32 VisionRayCount = 11;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL")
	bool bSanityCheck1v1 = true;
};
