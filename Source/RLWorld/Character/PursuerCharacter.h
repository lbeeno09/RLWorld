// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Config/ExperimentType.h"
#include "PursuerCharacter.generated.h"

class AArenaCell;
class UExperimentConfig;

UENUM(BlueprintType)
enum class ERayHitCategory : uint8 
{
	None = 0,
	Wall,
	Evader,
	Teammate,
	Exit
};

USTRUCT(BlueprintType)
struct FVisionRayResult
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadOnly)
	float NormalizedDistance = 1.0f;
	
	UPROPERTY(BlueprintReadOnly)
	ERayHitCategory HitCategory = ERayHitCategory::None;
};

UCLASS()
class RLWORLD_API APursuerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	APursuerCharacter();

	void InitializeForArena(AArenaCell* InArena, int32 InSlotIndex, const UExperimentConfig* InConfig);
	void ResetForNewEpisode(const FTransform& SpawnTransform);
	
	// shared PO query used by BT and LA
	UFUNCTION(BlueprintCallable, Category = "Perception")
	bool HasLineOfSightToEvader(FVector& OutEvaderLocation) const;
	
	UFUNCTION(BlueprintCallable, Category = "Perception")
	bool CanHearEvader(FVector& OutNoiseLocation) const;
	
	void GatherVisionRays(TArray<FVisionRayResult>& OutRays) const;
	
	// Used by Tier 2/3 RL controller
	void ApplyClampedYawInput(float NormalizedYawInput, float DeltaTime);
	
	UFUNCTION(BlueprintPure, Category = "Arena")
	AArenaCell* GetOwnerArena() const { return OwnerArena;}
	
	UFUNCTION(BlueprintPure, Category = "Arena")
	int32 GetPursuerSlotIndex() const { return PursuerSlotIndex; }
	
	UFUNCTION(BlueprintPure, Category = "Arena")
	int32 GetArenaId() const { return ArenaId; }
	
	void SetDirectRLControlMode(bool bEnable);
	
	UFUNCTION(BlueprintPure, Category = "RL")
	bool IsDirectRLControl() const { return bDirectRLControl; }
	
protected:
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<AArenaCell> OwnerArena = nullptr;
	
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<const UExperimentConfig> Config = nullptr;
	
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Arena")
	int32 ArenaId = -1;
	
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Arena")
	int32 PursuerSlotIndex = -1;
	
	UPROPERTY(EditDefaultsOnly, Category = "Perception")
	float EyeHeightOffsetCm = 60.0f;
	
	bool bDirectRLControl = false;
};
