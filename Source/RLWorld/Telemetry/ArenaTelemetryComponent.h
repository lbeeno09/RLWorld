// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Config/ExperimentType.h"
#include "ArenaTelemetryComponent.generated.h"

class AArenaCell;
class UExperimentConfig;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class RLWORLD_API UArenaTelemetryComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UArenaTelemetryComponent();

	void BeginEpisode(AArenaCell* InArena, const UExperimentConfig* InConfig, int32 InEpisodeIndex, EPursuerTier InTier, EEvaderProfile InProfile);
	void SampleStep(float DeltaTime);
	void RecordRadioBroadcast(int32 SenderSlot, int32 TokenId);
	void FinalizeAndWriteCSV(EEpisodeOutcome Outcome, float EpisodeDurationSec, const FString& OutputFileName);

private:
	struct FPursuerTrack
	{
		FVector StartLoc = FVector::ZeroVector;
		FVector PrevLoc = FVector::ZeroVector;
		float PrevYawDeg = 0.0f;
		float TotalPathLengthCm = 0.0;
		float CumulativeAbsYawDeltaDeg = 0.0f;
		int32 GoalCampSteps = 0;
		int32 StuckSteps = 0;
		bool bInitialized = false;
	};
	
	UPROPERTY()
	TObjectPtr<AArenaCell> OwnerArena = nullptr;

	UPROPERTY()
	TObjectPtr<const UExperimentConfig> Config = nullptr;
	
	int32 EpisodeIndex = 0;
	
	EPursuerTier ActiveTier = EPursuerTier::Tier0_PureTraditional;
	EEvaderProfile ActiveProfile = EEvaderProfile::CoverSeeking;
	
	FPursuerTrack PursuerTracks[3];
	TSet<FIntPoint> VisitedSweepCells;
	
	int32 TotalSampleSteps = 0;
	double CumulativePairwiseDispersionCm = 0.0;
	int32 TotalRadioBroadcasts = 0;
	
	int32 StuckIdleSteps = 0;
	int32 StuckBlockedSteps = 0;
	int32 StuckPatrolSteps = 0;
	int32 StuckSearchSteps = 0;
	int32 StuckChaseSteps = 0;
};
