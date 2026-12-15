// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Config/ExperimentType.h"
#include "GameFramework/Actor.h"
#include "ArenaCell.generated.h"

class UBoxComponent;
class USceneComponent;

class UExperimentConfig;
class APursuerCharacter;
class AEvaderCharacter;
class UArenaTelemetryComponent;

UCLASS()
class RLWORLD_API AArenaCell : public AActor
{
	GENERATED_BODY()
	
public:	
	AArenaCell();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	// Only called when all puruser finish
	UFUNCTION(BlueprintCallable, Category = "Arena")
	void ResetArena(bool bForce = false);
	
	// shared intel (tier 0)
	void ReportTier0Intel(int32 RporterSlot, const FVector& WorldLocation);
	void ClearTier0Intel() { Tier0Intel.Reset(); }
	const FTier0SharedIntel GetTier0Intel() const { return Tier0Intel; }
	bool IsTier0AlertFresh(float MaxAgeSec = 8.0f) const;
	
	// Return waypoint relative to pursuer's lane
	FVector GetPatrolPointForSlot(int32 SlotIndex);
	
	// Radio buffer (tier 1~3)
	void SubmitRadioToke(int32 SenderSlot, int32 TokenId);
	FRadioPacket GetTeammateRadioPacket(int32 ReceiverSlot, int32 TeammateSlot) const;
	
	// Spatial & rule query
	bool IsLocationNearAnyExit(const FVector& WorldLocation, float RadiusCm) const;
	FVector GetExitWorldLocation(int32 ExitIndex) const;
	int32 GetNumExits() const { return ExitZones.Num(); }
	
	// Accessors
	UFUNCTION(BlueprintPure, Category = "Arena")
	int32 GetArenaId() const { return ArenaId; }
	
	UFUNCTION(BlueprintPure, Category = "Arena")
	EEpisodeOutcome GetEpisodeOutcome() const { return CurrentOutcome; }	
	
	UFUNCTION(BlueprintPure, Category = "Arena")
	bool IsEpisodeFinished() const { return CurrentOutcome != EEpisodeOutcome::InProgress; }
	
	UFUNCTION(BlueprintPure, Category = "Arena")
	float GetEpisodeElapsedSec() const { return EpisodeElapsedSec; }

	UFUNCTION(BlueprintPure, Category = "Arena")
	APursuerCharacter* GetPursuer(int32 SlotIndex) const;
	
	UFUNCTION(BlueprintPure, Category = "Arena")
	AEvaderCharacter* GetEvader() const { return Evader; }
	
	UFUNCTION(BlueprintPure, Category = "Arena")
	const UExperimentConfig* GetConfig() const { return Config; }

	void ConfigureForRL(EPursuerTier InTier, bool bInSanityCheck1v1);
	
	UFUNCTION(BlueprintPure, Category = "Arena")
	bool IsPursuerActive(int32 SlotIndex) const { return !(bSanityCheck1v1 && SlotIndex > 0); }
	
	UFUNCTION(BlueprintPure, Category = "Arena")
	bool IsSanityCheck1v1() const { return bSanityCheck1v1; }
	
protected:
	void SpawnArenaAgents();
	void EvaluateMatchRules();
	bool IsPointInsideExitZone(const UBoxComponent* Zone, const FVector& WorldPoint) const;
	EEvaderProfile SelectEvaderProfileForEpisode();
	
	// Scene Components
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> ArenaRoot;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> PursuerSpawn0;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> PursuerSpawn1;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> PursuerSpawn2;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> EvaderSpawnA;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> EvaderSpawnB;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> ExitZoneA;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> ExitZoneB;
	 
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UArenaTelemetryComponent> TelemetryComp;

	// Editor Configuration
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena|Setup")
	int32 ArenaId = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena|Setup")
	TObjectPtr<UExperimentConfig> Config = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena|Setup")
	TSubclassOf<APursuerCharacter> PursuerClass;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena|Setup")
	TSubclassOf<AEvaderCharacter> EvaderClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena|Experiment")
	EPursuerTier ActiveTier = EPursuerTier::Tier0_PureTraditional;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena|Experiment")
	bool bUseHeldOutEvaderOnly = false;
	
	// TRUE for Tier 0 standalone run
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena|Experiment")
	bool bAutoResetOnFinish = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena|Experiment")
	bool bRecordTelemetry = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena|Experiment")
	FString TelemetryFileName = TEXT("tier0_dev.csv");
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena|Experiment")
	int32 BaseRandomSeed = 1337;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arena|Experiment")
	bool bSanityCheck1v1 = false;
	
private:
	UPROPERTY()
	TArray<TObjectPtr<UBoxComponent>> ExitZones;
	
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> PursuerSpawns;
	
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> EvaderSpawns;
	
	UPROPERTY()
	TArray<TObjectPtr<APursuerCharacter>> Pursuers;
	
	UPROPERTY()
	TObjectPtr<AEvaderCharacter> Evader = nullptr;
	
	FTier0SharedIntel Tier0Intel;
	
	FRadioPacket RadioBuffer[3];
	float LastBroadcastTimestamp[3] = { -999.0f, -999.0f, -999.0f };
	
	EEpisodeOutcome CurrentOutcome = EEpisodeOutcome::InProgress;
	float EpisodeElapsedSec = 0.0f;
	int32 EpisodeCounter = 0;
	uint64 LastResetFrame = MAX_uint64;
	FRandomStream Rng;
};
