// Fill out your copyright notice in the Description page of Project Settings.

#include "PursuerInteractor.h"
#include "Arena/ArenaCell.h"
#include "Character/EvaderCharacter.h"
#include "Character/PursuerCharacter.h"
#include "Config/ExperimentConfig.h"
#include "LearningAgentsManager.h"
#include "LearningAgentsObservations.h"
#include "LearningAgentsActions.h"

static constexpr int32 GBaseObsFloatCount = 16;
static constexpr float GMaxArenaDistNormCm = 2500.0f;

void UPursuerInteractor::SpecifyAgentObservation_Implementation(FLearningAgentsObservationSchemaElement& OutObservationSchemaElement, ULearningAgentsObservationSchema* InObservationSchema)
{
	const int32 TotalFloats = GBaseObsFloatCount + (FMath::Max(1, VisionRayCount) * 2);
	
	OutObservationSchemaElement = ULearningAgentsObservations::SpecifyContinuousObservation(
		InObservationSchema,
		TotalFloats,
		1.0f,
		TEXT("PursuerObs")
		);
}

void UPursuerInteractor::GatherAgentObservation_Implementation(FLearningAgentsObservationObjectElement& OutObservationObjectElement, ULearningAgentsObservationObject* InObservationObject, const int32 AgentId)
{
	const int32 NumRays = FMath::Max(1, VisionRayCount);
	const int32 TotalFloats = GBaseObsFloatCount + (NumRays * 2);
	
	TArray<float> Obs;
	Obs.Init(0.0f, TotalFloats);
	
	APursuerCharacter* Pursuer = Manager ? Cast<APursuerCharacter>(Manager->GetAgent(AgentId)) : nullptr;
	AArenaCell* Arena = Pursuer ? Pursuer->GetOwnerArena() : nullptr;
	const UExperimentConfig* Config = Arena ? Arena->GetConfig() : nullptr;
	
	if (Pursuer && Arena && Config)
	{
		const FTransform PursuerXform = Pursuer->GetActorTransform();
		const FVector PursuerLoc = Pursuer->GetActorLocation();
		const FVector ArenaOrigin = Arena->GetActorLocation();
		
		// [0..1] self local velocity (norm.d)
		const float MaxSpeed = FMath::Max(1.0f, Config->PursuerMaxWalkSpeedCmS);
		const FVector LocalVel = PursuerXform.InverseTransformVectorNoScale(Pursuer->GetVelocity());
		Obs[0] = FMath::Clamp(LocalVel.X / MaxSpeed, -1.0f, 1.0f);
		Obs[1] = FMath::Clamp(LocalVel.Y / MaxSpeed, -1.0f, 1.0f);
		
		// [2..3] arena position (norm.d)
		const FVector ArenaLocalPos = PursuerLoc - ArenaOrigin;
		Obs[2] = FMath::Clamp(ArenaLocalPos.X / 1200.0f, -1.0f, 1.0f);
		Obs[3] = FMath::Clamp(ArenaLocalPos.Y / 1200.0f, -1.0f, 1.0f);
		
		// [4..5] facing unit vector (cos/sin yaw)
		const FVector Forward = Pursuer->GetActorForwardVector();
		Obs[4] = Forward.X;
		Obs[5] = Forward.Y;
		
		// [6..9] frame relative vector from ExitA to ExitB
		const FVector LocalToExitA = PursuerXform.InverseTransformVectorNoScale(Arena->GetExitWorldLocation(0) - PursuerLoc);
		const FVector LocalToExitB = PursuerXform.InverseTransformVectorNoScale(Arena->GetExitWorldLocation(1) - PursuerLoc);
		Obs[6] = FMath::Clamp(LocalToExitA.X / GMaxArenaDistNormCm, -1.0f, 1.0f);
		Obs[7] = FMath::Clamp(LocalToExitA.Y / GMaxArenaDistNormCm, -1.0f, 1.0f);
		Obs[8] = FMath::Clamp(LocalToExitB.X / GMaxArenaDistNormCm, -1.0f, 1.0f);
		Obs[9] = FMath::Clamp(LocalToExitB.Y / GMaxArenaDistNormCm, -1.0f, 1.0f);
		
		// [10..12] evader vsual sighting los-gated; visible during sanity check
		FVector EvaderLoc = FVector::ZeroVector;
		bool bHasVisual = false;
		if (bSanityCheck1v1)
		{
			if (const AEvaderCharacter* Evader = Arena->GetEvader())
			{
				EvaderLoc = Evader->GetActorLocation();
				bHasVisual = true;
			}
		}
		else
		{
			bHasVisual = Pursuer->HasLineOfSightToEvader(EvaderLoc);
		}
		
		if (bHasVisual)
		{
			const FVector LocalToEvader = PursuerXform.InverseTransformVectorNoScale(EvaderLoc - PursuerLoc);
			Obs[10] = 1.0f;
			Obs[11] = FMath::Clamp(LocalToEvader.X / GMaxArenaDistNormCm, -1.0f, 1.0f);
			Obs[12] = FMath::Clamp(LocalToEvader.Y / GMaxArenaDistNormCm, -1.0f, 1.0f);
		}
		
		// [13..15] evader auditory cue
		FVector NoiseLoc = FVector::ZeroVector;
		if (!bSanityCheck1v1 && Pursuer->CanHearEvader(NoiseLoc))
		{
			const float HearRadius = FMath::Max(1.0f, Config->HearingRadiusCm);
			const FVector LocalToNoise = PursuerXform.InverseTransformVectorNoScale(NoiseLoc - PursuerLoc);
			Obs[13] = 1.0f;
			Obs[14] = FMath::Clamp(LocalToNoise.X / HearRadius, -1.0f, 1.0f);
			Obs[15] = FMath::Clamp(LocalToNoise.Y / HearRadius, -1.0f, 1.0f);
		}
		
		// [16..] Vision ray cast
		TArray<FVisionRayResult> Rays;
		Pursuer->GatherVisionRays(Rays);
		const int32 CopyCount = FMath::Min(NumRays, Rays.Num());
		for (int32 i = 0; i < CopyCount; i++)
		{
			const int32 BaseIdx = GBaseObsFloatCount + (i * 2);
			Obs[BaseIdx] = Rays[i].NormalizedDistance;
			Obs[BaseIdx + 1] = static_cast<float>(Rays[i].HitCategory) / 4.0f;
		}
	}
	
	OutObservationObjectElement = ULearningAgentsObservations::MakeContinuousObservation(
		InObservationObject,
		Obs,
		TEXT("PursuerObs")
	);
}

void UPursuerInteractor::SpecifyAgentAction_Implementation(FLearningAgentsActionSchemaElement& OutActionSchemaElement, ULearningAgentsActionSchema* InActionSchema)
{
	OutActionSchemaElement = ULearningAgentsActions::SpecifyContinuousAction(
		InActionSchema,
		3,
		1.0f,
		TEXT("PursuerMoveAction")
	);	
}

void UPursuerInteractor::PerformAgentAction_Implementation(const ULearningAgentsActionObject* InActionObject, const FLearningAgentsActionObjectElement& InActionObjectElement, const int32 AgentId)
{
	APursuerCharacter* Pursuer = Manager ? Cast<APursuerCharacter>(Manager->GetAgent(AgentId)) : nullptr;
	if (!Pursuer)
	{
		return;
	}
	
	TArray<float> ActionValues;
	if (!ULearningAgentsActions::GetContinuousAction(ActionValues, InActionObject, InActionObjectElement, TEXT("PursuerMoveAction")) || ActionValues.Num() < 3)
	{
		return;
	}
	
	float MoveForward = FMath::Clamp(ActionValues[0], -1.0f, 1.0f);
	float MoveRight = FMath::Clamp(ActionValues[1], -1.0f, 1.0f);
	const float YawInput = FMath::Clamp(ActionValues[2], -1.0f, 1.0f);
	
	// prevent diag speed boost
	const float PlanarMag = FMath::Sqrt((MoveForward * MoveForward) + (MoveRight * MoveRight));
	if (PlanarMag > 1.0f)
	{
		MoveForward /= PlanarMag;
		MoveRight /= PlanarMag;
	}
	
	const float DeltaTime = Pursuer->GetWorld() ? Pursuer->GetWorld()->GetDeltaSeconds() : (1.0f / 30.0f);
	Pursuer->ApplyClampedYawInput(YawInput, DeltaTime);
	Pursuer->AddMovementInput(Pursuer->GetActorForwardVector(), MoveForward);
	Pursuer->AddMovementInput(Pursuer->GetActorRightVector(), MoveRight);
}
