// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Config/ExperimentType.h"
#include "EvaderCharacter.generated.h"

class AArenaCell;
class UExperimentConfig;

UCLASS()
class RLWORLD_API AEvaderCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEvaderCharacter();

	void InitializeForArena(AArenaCell* InArena, const UExperimentConfig* InConfig);
	void ResetForNewEpisode(const FTransform& SpawnTransform, EEvaderProfile NewProfile, int32 NewTargetExitIndex);
	
	UFUNCTION(BlueprintPure, Category = "Arena")
	AArenaCell* GetOwnerArena() const { return OwnerArena;}

	UFUNCTION(BlueprintPure, Category = "Arena")
	int32 GetArenaId() const { return ArenaId; }

	UFUNCTION(BlueprintPure, Category = "Evader")
	EEvaderProfile GetActiveProfile() const { return ActiveProfile; }

	UFUNCTION(BlueprintPure, Category = "Evader")
	int32 GetTargetExitIndex() const { return TargetExitIndex; }
	UFUNCTION(BlueprintCallable, Category = "Evader")
	void SetTargetExitIndex(int32 NewExitIndex) { TargetExitIndex = NewExitIndex; }

protected:
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<AArenaCell> OwnerArena = nullptr;
	
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<const UExperimentConfig> Config = nullptr;
	
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Arena")
	int32 ArenaId = -1;
	
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Evader")
	EEvaderProfile ActiveProfile = EEvaderProfile::CoverSeeking;
	
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Evader")
	int32 TargetExitIndex = -1;

};
