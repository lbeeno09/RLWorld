// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LearningAgentsTrainingEnvironment.h"
#include "PursuerTrainingEnv.generated.h"

/**
 * 
 */
UCLASS(Blueprintable, BlueprintType)
class RLWORLD_API UPursuerTrainingEnv : public ULearningAgentsTrainingEnvironment
{
	GENERATED_BODY()

public:
	virtual void GatherAgentReward_Implementation(float& OutReward, const int32 AgentId) override;
	virtual void GatherAgentCompletion_Implementation(ELearningAgentsCompletion& OutCompletion, const int32 AgentId) override;
	virtual void ResetAgentEpisode_Implementation(const int32 AgentId) override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL")
	bool bSanityCheck1v1 = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL|Reward")
	bool bPenalizeTimeoutAsEscape = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL|Reward")
	bool bTreatTimeoutAsTermination = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL|Reward")
	bool bRelaxSmoothnessDuringLOS = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL|Reward")
	float PerStepUrgencyCost = 0.005f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL|Reward")
	float FirstSightingBonus = 0.25;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL|Reward")
	float LOSClosingRewardScale = 0.25;
	
private:
	TMap<int32, float> PrevDistToEvaderCm;

	TMap<int32, float> PrevLOSDistToEvaderCm;
	
	TMap<int32, float> PrevYawDeg;
	
	TSet<int32> HasSightedEvaderThisEpisode;
};
