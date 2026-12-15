// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ExperimentConfig.generated.h"

UCLASS(BlueprintType)
class RLWORLD_API UExperimentConfig : public UDataAsset
{
	GENERATED_BODY()
	
public:
	// === Match Rules ===
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match Rules", meta = (ClampMin = "5.0"))
	float EpisodeTimeLimitSec = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match Rules", meta = (ClampMin = "50.0"))
	float CaptureRadiusCm = 120.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match Rules", meta = (ClampMin = "1"))
	int32 EvalEpisodeCount = 500;
	
	// === Shared Pursuer Kinematics ===
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kinematics", meta = (ClampMin = "100.0"))
	float PursuerMaxWalkSpeedCmS = 450.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kinematics", meta = (ClampMin = "30.0"))
	float PursuerMaxYawRateDegS = 180.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kinematics", meta = (ClampMin = "100.0"))
	float EvaderMaxWalkSpeedCmS = 470.0f;
	
	// === Shared Partial Observability Bounds ===
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perception", meta = (ClampMin = "100.0"))
	float VisionRangeCm = 1400.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perception", meta = (ClampMin = "10.0", ClampMax = "180.0"))
	float VisionHalfAngleDeg = 45.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perception", meta = (ClampMin = "3", ClampMax = "31"))
	int32 VisionRayCount = 11;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perception", meta = (ClampMin = "0.0"))
	float HearingRadiusCm = 550.0f;
	
	// === Constrained Radio Channel ===
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (ClampMin = "2", ClampMax = "16"))
	int32 RadioVocabSize = 4;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (ClampMin = "100.0"))
	float RadioRangeCm = 2000.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio", meta = (ClampMin = "0.0"))
	float RadioCooldownSec = 1.0f;
	
	// === Hybrid Seam Timing (for Tier 1) ===
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hybrid", meta = (ClampMin = "0.1"))
	float Tier1IntentUpdateIntervalSec = 0.75f;
	
	// === Reward Shaping Terms (R_talk + lambda1*R_anti_camp + lambda2*R_smooth + lambda3*R_comm) ===
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards")
	float RewardCapture = 10.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards")
	float PenaltyEvaderEscape = -10.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards")
	float PenaltyTimeout = -2.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards", meta = (ClampMin = "0.0"))
	float ExitCampRadiusCm = 400.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards")
	float Lambda1_AntiCamp = 0.02f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards")
	float Lambda2_Smoothness = 0.005f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rewards")
	float Lambda3_CommCost = 0.005f;
	
	// === Telemetry Grid ===
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Telemetry", meta = (ClampMin = "50.0"))
	float SweepGridCellSizeCm = 150.0f;	
};
