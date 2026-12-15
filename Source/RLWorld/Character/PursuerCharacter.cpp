// Fill out your copyright notice in the Description page of Project Settings.

#include "PursuerCharacter.h"
#include "AI/PursuerAIController.h"
#include "Arena/ArenaCell.h"
#include "Config/ExperimentConfig.h"
#include "Character/EvaderCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"

APursuerCharacter::APursuerCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->bOrientRotationToMovement = true;
		MoveComp->bUseControllerDesiredRotation = false;
		MoveComp->bUseRVOAvoidance = false;
		MoveComp->AvoidanceConsiderationRadius = 120.0f;
	}
	
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void APursuerCharacter::InitializeForArena(AArenaCell* InArena, int32 InSlotIndex, const UExperimentConfig* InConfig)
{
	OwnerArena = InArena;
	PursuerSlotIndex = InSlotIndex;
	Config = InConfig;
	ArenaId = InArena ? InArena->GetArenaId() : -1;
	
	if (Config)
	{
		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			MoveComp->MaxWalkSpeed = Config->PursuerMaxWalkSpeedCmS;
			MoveComp->RotationRate = FRotator(0.0f, Config->PursuerMaxYawRateDegS, 0.0f);
		}
	}
}

void APursuerCharacter::ResetForNewEpisode(const FTransform& SpawnTransform)
{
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
	
	if (APursuerAIController* PursuerAIC = Cast<APursuerAIController>(GetController()))
	{
		PursuerAIC->OnEpisodeReset();
	}
}

bool APursuerCharacter::HasLineOfSightToEvader(FVector& OutEvaderLocation) const
{
	if (!OwnerArena || !Config)
	{
		return false;
	}	
	
	const AEvaderCharacter* Evader = OwnerArena->GetEvader();
	if (!Evader)
	{
		return false;
	}
	
	const FVector EyeLoc = GetActorLocation() + FVector(0.0f, 0.0f, EyeHeightOffsetCm);
	const FVector TargetLoc = Evader->GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);
	const FVector ToTarget = TargetLoc - EyeLoc;
	const float DistSq = ToTarget.SizeSquared();
	if (DistSq > FMath::Square(Config->VisionRangeCm) || DistSq < KINDA_SMALL_NUMBER)
	{
		return false;
	}
	
	const FVector Forward2D = FVector(GetActorForwardVector().X, GetActorForwardVector().Y, 0.0f).GetSafeNormal();
	const FVector ToTarget2D = FVector(ToTarget.X, ToTarget.Y, 0.0f).GetSafeNormal();
	const float CosHalfAngle = FMath::Cos(FMath::DegreesToRadians(Config->VisionHalfAngleDeg));
	if (FVector::DotProduct(Forward2D, ToTarget2D) < CosHalfAngle)
	{
		return false;
	}
	
	// ignore self and evader; hit<=> geometry hides sight
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PursuerLOS), false, this);
	Params.AddIgnoredActor(Evader);
	FHitResult Hit;
	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, EyeLoc, TargetLoc, ECC_Visibility, Params);
	if (!bBlocked)
	{
		OutEvaderLocation = Evader->GetActorLocation();
		return true;
	}
	
	return false;
}

bool APursuerCharacter::CanHearEvader(FVector& OutNoiseLocation) const
{
	if (!OwnerArena || !Config || Config->HearingRadiusCm <= 0.0f)
	{
		return false;
	}
	
	const AEvaderCharacter* Evader = OwnerArena->GetEvader();
	if (!Evader)
	{
		return false;
	}
	
	const float DistSq = FVector::DistSquared(GetActorLocation(), Evader->GetActorLocation());
	if (DistSq > FMath::Square(Config->HearingRadiusCm))
	{
		return false;
	}
	
	// evader makes noise when walking in fast mode
	const float EvaderSpeed = Evader->GetVelocity().Size2D();
	if (EvaderSpeed > (Config->EvaderMaxWalkSpeedCmS * 0.45f))
	{
		OutNoiseLocation = Evader->GetActorLocation();
		return true;
	}
	
	return false;
}

void APursuerCharacter::GatherVisionRays(TArray<FVisionRayResult>& OutRays) const
{
	OutRays.Reset();
	if (!Config || !GetWorld())
	{
		return;
	}
	
	const int32 NumRays = FMath::Max(1, Config->VisionRayCount);
	OutRays.Reserve(NumRays);
	
	const FVector EyeLoc = GetActorLocation() + FVector(0.0f, 0.0f, EyeHeightOffsetCm);
	const FRotator BaseRot = GetActorRotation();
	const float HalfAngle = Config->VisionHalfAngleDeg;
	const float Range = Config->VisionRangeCm;
	
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PursuerVisionFan), false, this);
	for (int32 i = 0; i < NumRays; i++)
	{
		const float Alpha = (NumRays > 1) ? static_cast<float>(i) / static_cast<float>(NumRays - 1) : 0.5f;
		const float YawOffset = FMath::Lerp(-HalfAngle, HalfAngle, Alpha);
		const FVector RayDir = (BaseRot + FRotator(0.0f, YawOffset, 0.0f)).Vector();
		const FVector EndLoc = EyeLoc + RayDir * Range;
		
		FVisionRayResult Result;
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, EyeLoc, EndLoc, ECC_Visibility, Params))
		{
			Result.NormalizedDistance = FMath::Clamp(Hit.Distance / Range, 0.0f, 1.0f);
			
			const AActor* HitActor = Hit.GetActor();
			if (const AEvaderCharacter* HitEvader = Cast<AEvaderCharacter>(HitActor))
			{
				Result.HitCategory = (HitEvader->GetArenaId() == ArenaId) ? ERayHitCategory::Evader : ERayHitCategory::Wall;
			}
			else if (const APursuerCharacter* HitTeammate = Cast<APursuerCharacter>(HitActor))
			{
				Result.HitCategory = (HitTeammate->GetArenaId() == ArenaId) ? ERayHitCategory::Teammate : ERayHitCategory::Wall;
			}
			else
			{
				Result.HitCategory =ERayHitCategory::Wall;
			}
		}
		
		OutRays.Add(Result);
	}
}

void APursuerCharacter::ApplyClampedYawInput(float NormalizedYawInput, float DeltaTime)
{
	if (!Config)
	{
		return;
	}
	
	const float ClampedInput = FMath::Clamp(NormalizedYawInput, -1.0f, 1.0f);
	const float DeltaYaw = ClampedInput * Config->PursuerMaxYawRateDegS * DeltaTime;
	AddActorWorldRotation(FRotator(0.0f, DeltaYaw, 0.0f));
}

void APursuerCharacter::SetDirectRLControlMode(bool bEnable)
{
	bDirectRLControl = bEnable;
	
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->bOrientRotationToMovement = !bEnable;
		MoveComp->bUseControllerDesiredRotation = false;
	}
	
	if (APursuerAIController* PursuerAI = Cast<APursuerAIController>(GetController()))
	{
		PursuerAI->SetBehaviorTreeActive(!bEnable);
	}
}
