// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Config/ExperimentType.h"
#include "LearningOrchestrator.generated.h"

class ULearningAgentsManager;
class ULearningAgentsNeuralNetwork;
class AArenaCell;

UCLASS(Blueprintable)
class RLWORLD_API ALearningOrchestrator : public AActor
{
	GENERATED_BODY()
	
public:	
	ALearningOrchestrator();
	
	UFUNCTION(BlueprintCallable, Category = "MARL")
	int32 RegisterAllArenaPursuers();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MARL")
	TObjectPtr<ULearningAgentsManager> LearningManager;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL|Mode")
	EPursuerTier TargetTier = EPursuerTier::Tier2_BottomUpHybrid;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL|Mode")
	bool bSanityCheck1v1 = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL|Mode")
	bool bIsTraining = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL|Mode")
	int32 RandomSeed = 1234;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL|Networks")
	TObjectPtr<ULearningAgentsNeuralNetwork> EncoderNetwork = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL|Networks")
	TObjectPtr<ULearningAgentsNeuralNetwork> PolicyNetwork = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL|Networks")
	TObjectPtr<ULearningAgentsNeuralNetwork> DecoderNetwork = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MARL|Networks")
	TObjectPtr<ULearningAgentsNeuralNetwork> CriticNetwork = nullptr;
	
protected:
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "MARL")
	TArray<TObjectPtr<AArenaCell>> ManagedArenas;
};
