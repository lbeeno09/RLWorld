// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ExperimentType.generated.h"

UENUM(BlueprintType)
enum class EPursuerTier : uint8 
{
	Tier0_PureTraditional UMETA(DisplayName = "Tier 0: Pure Traditional"),
	Tier1_TopDownHybrid UMETA(DisplayName = "Tier 1: Top-Down Hybrid"),
	Tier2_BottomUpHybrid UMETA(DisplayName = "Tier 2: Bottom-Up Hybrid"),
	Tier3_PureMARL UMETA(DisplayName = "Tier 3: Pure MARL")
};

UENUM(BlueprintType)
enum class EEvaderProfile : uint8 
{
	CoverSeeking UMETA(DisplayName = "Cover-Seeking (Train/Eval)"),
	DirectPath UMETA(DisplayName = "Direct-Path (Train/Eval)"),
	StochasticSwitcher UMETA(DisplayName = "Stochastic Switcher (Train/Eval)"),
	HeldOutUnseen UMETA(DisplayName = "Held-Out Unseen (Eval Only)")
};

UENUM(BlueprintType)
enum class EEpisodeOutcome : uint8 
{
	InProgress UMETA(DisplayName = "In Progress"),
	PursuerCapture UMETA(DisplayName = "Pursuer Capture"),
	EvaderEscaped UMETA(DisplayName = "Evader Escaped"),
	Timeout UMETA(DisplayName = "Timeout")
};

// Tier 1 selected by MARL, executed by BT/EQS
UENUM(BlueprintType)
enum class ETacticalIntent : uint8 
{
	SweepNearestBlindSpot UMETA(DisplayName = "Sweep Nearest Blind Spot"),
	CutOffExitA UMETA(DisplayName = "Cut Off Exit A"),
	CutOffExitB UMETA(DisplayName = "Cut Off Exit B"),
	FlankLastKnown UMETA(DisplayName = "Flank Last Known Position"),
	RespondToRadio UMETA(DisplayName = "Respond To Radio Alert"),
	MAX UMETA(Hidden)
};

// Radio Trans per pursuer slot
USTRUCT(BlueprintType)
struct RLWORLD_API FRadioPacket
{
	GENERATED_BODY()
	
	// 0 = Silent/No trans.
	// 1..(VocabSize - 1) = Learned discrete tokens
	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	int32 TokenId = 0;
	
	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	FVector SenderWorldLocation = FVector::ZeroVector;
	
	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	float TimestampSec = -999.0f;
	
	UPROPERTY(BlueprintReadOnly, Category = "Radio")
	bool bValid = false;
	
	void Reset()
	{
		TokenId = 0;
		SenderWorldLocation = FVector::ZeroVector;
		TimestampSec = -999.0f;
		bValid = false;
	}
};

UENUM(BlueprintType)
enum class EPursuerAlertState : uint8 
{
	Patrol UMETA(DisplayName = "Patrol"),	
	Search UMETA(DisplayName = "Search / Investigate"),	
	Chase UMETA(DisplayName = "Chase"),	
};

USTRUCT(BlueprintType)
struct RLWORLD_API FTier0SharedIntel
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadOnly, Category = "Intel")
	bool bHasAlert = false;
	
	UPROPERTY(BlueprintReadOnly, Category = "Intel")
	FVector LastKnownEvaderLoc = FVector::ZeroVector;
	
	UPROPERTY(BlueprintReadOnly, Category = "Intel")
	float LastAlertTimeSec = -999.0f;
	
	UPROPERTY(BlueprintReadOnly, Category = "Intel")
	int32 ReporterSlot = -1;
	
	void Reset()
	{
		bHasAlert = false;
		LastKnownEvaderLoc = FVector::ZeroVector;
		LastAlertTimeSec = -999.0f;
		ReporterSlot = -1;
	}
};