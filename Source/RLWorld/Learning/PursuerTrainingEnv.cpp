// Fill out your copyright notice in the Description page of Project Settings.

#include "PursuerTrainingEnv.h"
#include "Arena/ArenaCell.h"
#include "Character/EvaderCharacter.h"
#include "Character/PursuerCharacter.h"
#include "Config/ExperimentConfig.h"
#include "LearningAgentsManager.h"

void UPursuerTrainingEnv::GatherAgentReward_Implementation(float& OutReward, const int32 AgentId)
{
	OutReward = 0.0f;
	
	APursuerCharacter* Pursuer = Manager ? Cast<APursuerCharacter>(Manager->GetAgent(AgentId)) : nullptr;
	AArenaCell* Arena = Pursuer ? Pursuer->GetOwnerArena() : nullptr;
	const UExperimentConfig* Config = Arena ? Arena->GetConfig() : nullptr;
	const AEvaderCharacter* Evader = Arena ? Arena->GetEvader() : nullptr;
	
	if (!Pursuer || !Arena || !Config || !Evader)
	{
		return;
	}
	
	const EEpisodeOutcome Outcome = Arena->GetEpisodeOutcome();
	if (Outcome == EEpisodeOutcome::PursuerCapture)
	{
		OutReward = Config->RewardCapture;
		return;
	}
	if (Outcome == EEpisodeOutcome::EvaderEscaped)
	{
		OutReward = Config->PenaltyEvaderEscape;
		return;
	}
	if (Outcome == EEpisodeOutcome::Timeout)
	{
		OutReward = bPenalizeTimeoutAsEscape ? FMath::Min(Config->PenaltyTimeout, Config->PenaltyEvaderEscape) : Config->PenaltyTimeout;
		return;
	}
	
	// small per-step urgency cost
	float StepReward = -PerStepUrgencyCost;
	
	if (bSanityCheck1v1)
	{
		// Dense distance closing reward for milestone 2 pipeline verification
		const float CurrDist = FVector::Dist2D(Pursuer->GetActorLocation(), Evader->GetActorLocation());
		if (const float* PrevDist = PrevDistToEvaderCm.Find(AgentId))
		{
			const float Progress = (*PrevDist - CurrDist) / 250.0f;
			StepReward += FMath::Clamp(Progress, -0.15f, 0.15f);
		}
		PrevDistToEvaderCm.Add(AgentId, CurrDist);
	} 
	else
	{
		// anti-camping + angular smoothness
		FVector UnusedLoc;
		const bool bHasLOS = Pursuer->HasLineOfSightToEvader(UnusedLoc);
		if (bHasLOS)
		{
			if (!HasSightedEvaderThisEpisode.Contains(AgentId))
			{
				HasSightedEvaderThisEpisode.Add(AgentId);
				StepReward += FirstSightingBonus;
			}
			
			const float CurrLOSDist = FVector::Dist2D(Pursuer->GetActorLocation(), Evader->GetActorLocation());
			if (const float* PrevLOSDist = PrevLOSDistToEvaderCm.Find(AgentId))
			{
				const float Progress = (*PrevLOSDist - CurrLOSDist) / 250.0f;
				StepReward += LOSClosingRewardScale * FMath::Clamp(Progress, -0.15f, 0.15f);
			}
			PrevLOSDistToEvaderCm.Add(AgentId, CurrLOSDist);
		}
		else
		{
			PrevLOSDistToEvaderCm.Remove(AgentId);
			
			if (Arena->IsLocationNearAnyExit(Pursuer->GetActorLocation(), Config->ExitCampRadiusCm))
			{
				StepReward -= Config->Lambda1_AntiCamp;
			}
		}
		
		const float CurrYaw = Pursuer->GetActorRotation().Yaw;
		if (const float* LastYaw = PrevYawDeg.Find(AgentId))
		{
			const float DeltaYawNorm = FMath::Abs(FMath::FindDeltaAngleDegrees(*LastYaw, CurrYaw)) / 15.0f;
			if (!bRelaxSmoothnessDuringLOS || !bHasLOS)
			{
				StepReward -= Config->Lambda2_Smoothness * DeltaYawNorm;
			}
		}
		PrevYawDeg.Add(AgentId, CurrYaw);
	}
	
	OutReward = StepReward;
}

void UPursuerTrainingEnv::GatherAgentCompletion_Implementation(ELearningAgentsCompletion& OutCompletion, const int32 AgentId)
{
	OutCompletion = ELearningAgentsCompletion::Running;
	
	APursuerCharacter* Pursuer = Manager ? Cast<APursuerCharacter>(Manager->GetAgent(AgentId)) : nullptr;
	AArenaCell* Arena = Pursuer ? Pursuer->GetOwnerArena() : nullptr;
	if (!Arena)
	{
		return;
	}
	
	const EEpisodeOutcome Outcome = Arena->GetEpisodeOutcome();
	if (Outcome == EEpisodeOutcome::PursuerCapture || Outcome == EEpisodeOutcome::EvaderEscaped)
	{
		OutCompletion = ELearningAgentsCompletion::Termination;
	}
	else if (Outcome == EEpisodeOutcome::Timeout)
	{
		OutCompletion = bTreatTimeoutAsTermination ? ELearningAgentsCompletion::Termination : ELearningAgentsCompletion::Truncation;
	}
}

void UPursuerTrainingEnv::ResetAgentEpisode_Implementation(const int32 AgentId)
{
	APursuerCharacter* Pursuer = Manager ? Cast<APursuerCharacter>(Manager->GetAgent(AgentId)) : nullptr;
	AArenaCell* Arena = Pursuer ? Pursuer->GetOwnerArena() : nullptr;
	if (!Pursuer || !Arena)
	{
		return;
	}
	
	// guard by GFrameCounter so 3va agents trigger at the sme time per cycle
	Arena->ResetArena(false);
	
	if (const AEvaderCharacter* Evader = Arena->GetEvader())
	{
		PrevDistToEvaderCm.Add(AgentId, FVector::Dist2D(Pursuer->GetActorLocation(), Evader->GetActorLocation()));
	}
	PrevLOSDistToEvaderCm.Remove(AgentId);
	HasSightedEvaderThisEpisode.Remove(AgentId);
	PrevYawDeg.Add(AgentId, Pursuer->GetActorRotation().Yaw);
}
