// Fill out your copyright notice in the Description page of Project Settings.

#include "EvaderCharacter.h"
#include "AI/EvaderAIController.h"
#include "Arena/ArenaCell.h"
#include "Config/ExperimentConfig.h"
#include "GameFramework/CharacterMovementComponent.h"

AEvaderCharacter::AEvaderCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->bOrientRotationToMovement = true;
		MoveComp->RotationRate = FRotator(0.0f, 360.0f, 0.0f);
	}
	
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void AEvaderCharacter::InitializeForArena(AArenaCell* InArena, const UExperimentConfig* InConfig)
{
	OwnerArena = InArena;
	Config = InConfig;
	ArenaId = InArena ? InArena->GetArenaId() : -1;
	
	if (Config)
	{
		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			MoveComp->MaxWalkSpeed = Config->EvaderMaxWalkSpeedCmS;
		}
	}
}

void AEvaderCharacter::ResetForNewEpisode(const FTransform& SpawnTransform, EEvaderProfile NewProfile, int32 NewTargetExitIndex)
{
	ActiveProfile = NewProfile;
	TargetExitIndex = NewTargetExitIndex;
	
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->Velocity = FVector::ZeroVector;
	}
	
	SetActorLocationAndRotation(
		SpawnTransform.GetLocation(),
		SpawnTransform.GetRotation().Rotator(),
		false,
		nullptr,
		ETeleportType::TeleportPhysics
	);
	
	if (AEvaderAIController* EvaderAIC = Cast<AEvaderAIController>(GetController()))
	{
		EvaderAIC->OnEpisodeReset();
	}
}
