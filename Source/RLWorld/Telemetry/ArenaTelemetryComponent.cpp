// Fill out your copyright notice in the Description page of Project Settings.

#include "ArenaTelemetryComponent.h"
#include "AIController.h"
#include "Arena/ArenaCell.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Character/PursuerCharacter.h"
#include "Config/ExperimentConfig.h"
#include "Navigation/PathFollowingComponent.h"

UArenaTelemetryComponent::UArenaTelemetryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UArenaTelemetryComponent::BeginEpisode(AArenaCell* InArena, const UExperimentConfig* InConfig, int32 InEpisodeIndex, EPursuerTier InTier, EEvaderProfile InProfile)
{
	OwnerArena = InArena;
	Config = InConfig;
	EpisodeIndex = InEpisodeIndex;
	ActiveTier = InTier;
	ActiveProfile = InProfile;
	
	VisitedSweepCells.Reset();
	TotalSampleSteps = 0;
	CumulativePairwiseDispersionCm = 0.0;
	TotalRadioBroadcasts = 0;
	
	for (int32 i = 0; i < 3; i++)
	{
		PursuerTracks[i] = FPursuerTrack();
		if (OwnerArena)
		{
			if (const APursuerCharacter* Pursuer = OwnerArena->GetPursuer(i))
			{
				PursuerTracks[i].StartLoc = Pursuer->GetActorLocation();
				PursuerTracks[i].PrevLoc = PursuerTracks[i].StartLoc;
				PursuerTracks[i].PrevYawDeg = Pursuer->GetActorRotation().Yaw;
				PursuerTracks[i].bInitialized = true;
			}
		}
	}
	
	StuckIdleSteps = 0;
	StuckBlockedSteps = 0;
	StuckPatrolSteps = 0;
	StuckSearchSteps = 0;
	StuckChaseSteps = 0;
}

void UArenaTelemetryComponent::SampleStep(float DeltaTime)
{
	if (!OwnerArena || !Config || DeltaTime <= KINDA_SMALL_NUMBER)
	{
		return;
	}	
	
	TotalSampleSteps++;
	
	FVector Positions[3] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector };
	int32 ValidCount = 0;
	
	const FVector ArenaOrigin = OwnerArena->GetActorLocation();
	const float CellSize = FMath::Max(50.0f, Config->SweepGridCellSizeCm);
	
	for (int32 i = 0; i < 3; i++)
	{
		const APursuerCharacter* Pursuer = OwnerArena->GetPursuer(i);
		if (!Pursuer)
		{
			continue;
		}
		
		const FVector CurrLoc = Pursuer->GetActorLocation();
		const float CurrYaw = Pursuer->GetActorRotation().Yaw;
		Positions[ValidCount++] = CurrLoc;
		
		FPursuerTrack& Track = PursuerTracks[i];
		if (!Track.bInitialized)
		{
			Track.StartLoc = CurrLoc;
			Track.PrevLoc = CurrLoc;
			Track.PrevYawDeg = CurrYaw;
			Track.bInitialized = true;
			continue;			
		}
		
		const float StepDist = FVector::Dist2D(Track.PrevLoc, CurrLoc);
		Track.TotalPathLengthCm += StepDist;
		
		const float YawDelta = FMath::Abs(FMath::FindDeltaAngleDegrees(Track.PrevYawDeg, CurrYaw));
		Track.CumulativeAbsYawDeltaDeg += YawDelta;
		
		// only moving 5 cm/s
		if ((StepDist / DeltaTime) < 5.0f)
		{
			Track.StuckSteps++;
			
			const AAIController* AIC = Cast<AAIController>(Pursuer->GetController());
			const bool bIsIdle = !AIC || (AIC->GetMoveStatus() == EPathFollowingStatus::Idle);
			if (bIsIdle)
			{
				StuckIdleSteps++;
			}
			else
			{
				StuckBlockedSteps++;
			}
			
			if (const UBlackboardComponent* BB = AIC ? AIC->GetBlackboardComponent() : nullptr)
			{
				const EPursuerAlertState State= static_cast<EPursuerAlertState>(BB->GetValueAsEnum(TEXT("AlertState")));
				if (State == EPursuerAlertState::Patrol)
				{
					StuckPatrolSteps++;
				}
				else if (State == EPursuerAlertState::Search)
				{
					StuckSearchSteps++;
				}
				else if (State == EPursuerAlertState::Chase)
				{
					StuckChaseSteps++;
				}
			}
		}
		
		// detecting goal-camping
		// check if lingering near exist without evader in sight
		FVector UnusedEvaderLoc;
		const bool bHasLOS = Pursuer->HasLineOfSightToEvader(UnusedEvaderLoc);
		if (!bHasLOS && OwnerArena->IsLocationNearAnyExit(CurrLoc, Config->ExitCampRadiusCm))
		{
			Track.GoalCampSteps++;
		}
		
		// record visited arena 
		const FVector LocalPos = CurrLoc - ArenaOrigin;
		const FIntPoint CellCoord(FMath::FloorToInt(LocalPos.X / CellSize), FMath::FloorToInt(LocalPos.Y / CellSize));
		VisitedSweepCells.Add(CellCoord);
		
		Track.PrevLoc = CurrLoc;
		Track.PrevYawDeg = CurrYaw;
	}
	
	if (ValidCount == 3)
	{
		const double PairSum = 
			FVector::Dist2D(Positions[0], Positions[1]) + 
				FVector::Dist2D(Positions[1], Positions[2]) + 
					FVector::Dist2D(Positions[2] , Positions[0]);
		CumulativePairwiseDispersionCm += (PairSum / 3.0);
	}
}

void UArenaTelemetryComponent::RecordRadioBroadcast(int32 SenderSlot, int32 TokenId)
{
	if (TokenId > 0)
	{
		TotalRadioBroadcasts++;
	}	
}

void UArenaTelemetryComponent::FinalizeAndWriteCSV(EEpisodeOutcome Outcome, float EpisodeDurationSec, const FString& OutputFileName)
{
	if (!OwnerArena || TotalSampleSteps <= 0)
	{
		return;
	}	
	
	float SumTortuosity = 0.0f;
	float SumYawJitterDegS = 0.0f;
	float SumGoalCampRatio = 0.0f;
	float SumStuckRatio = 0.0f;
	int32 CountedPursuers = 0;
	
	const float SafeDuration = FMath::Max(0.01f, EpisodeDurationSec);
	
	for (int32 i = 0; i < 3; i++)
	{
		const FPursuerTrack& Track = PursuerTracks[i];
		if (!Track.bInitialized)
		{
			continue;
		}
		
		const float NetDisp = FMath::Max(1.0f, FVector::Dist2D(Track.StartLoc, Track.PrevLoc));
		SumTortuosity += (Track.TotalPathLengthCm / NetDisp);
		SumYawJitterDegS += (Track.CumulativeAbsYawDeltaDeg / SafeDuration);
		SumGoalCampRatio += static_cast<float>(Track.GoalCampSteps) / static_cast<float>(TotalSampleSteps);
		SumStuckRatio += static_cast<float>(Track.StuckSteps) / static_cast<float>(TotalSampleSteps);
		CountedPursuers++;
	}
	
	const float Denom = FMath::Max(1, CountedPursuers);
	const float AvgTortuosity = SumTortuosity / Denom;
	const float AvgYawJitter = SumYawJitterDegS / Denom;
	const float AvgCampRatio = SumGoalCampRatio / Denom;
	const float AvgStuckRatio = SumStuckRatio / Denom;
	const float AvgDispersion = static_cast<float>(CumulativePairwiseDispersionCm) / static_cast<double>(TotalSampleSteps);
	
	const int32 EvaderWin = (Outcome == EEpisodeOutcome::EvaderEscaped) ? 1 : 0;
	const int32 Capture = (Outcome == EEpisodeOutcome::PursuerCapture) ? 1 : 0;
	const int32 Timeout = (Outcome == EEpisodeOutcome::Timeout) ? 1 : 0;

	const FString DirPath = FPaths::ProjectSavedDir() / TEXT("Telemetry");
	IFileManager::Get().MakeDirectory(*DirPath, true);
	
	const FString SafeName = OutputFileName.IsEmpty() ? TEXT("telemetry_log.csv") : OutputFileName;
	const FString FullPath = DirPath / SafeName;
	
	FString Buffer;
	if (!FPaths::FileExists(FullPath))
	{
		Buffer += TEXT("ArenaId,EpisodeIndex,Tier,EvaderProfile,Outcome,EvaderWin,Capture,Timeout,DurationSec,AvgTortuosity,AvgYawJitterDegS,AvgGoalCampRatio,AvgStuckRatio,SweepCellsVisited,AvgDispersionCm,RadioBroadcasts\n");
	}
	Buffer += FString::Printf(
		TEXT("%d,%d,%d,%d,%d,%d,%d,%d,%.3f,%.4f,%.4f,%.4f,%.4f,%d,%.2f,%d\n"),
		OwnerArena->GetArenaId(),
		EpisodeIndex,
		static_cast<int32>(ActiveTier),
		static_cast<int32>(ActiveProfile),
		static_cast<int32>(Outcome),
		EvaderWin,
		Capture,
		Timeout,
		EpisodeDurationSec,
		AvgTortuosity,
		AvgYawJitter,
		AvgCampRatio,
		AvgStuckRatio,
		VisitedSweepCells.Num(),
		AvgDispersion,
		TotalRadioBroadcasts
	);
	
	FFileHelper::SaveStringToFile(
		Buffer,
		*FullPath,
		FFileHelper::EEncodingOptions::AutoDetect,
		&IFileManager::Get(),
		FILEWRITE_Append
		);
	
	const float TotalPursuerSteps = FMath::Max(1.0f, static_cast<float>(TotalSampleSteps * FMath::Max(1, CountedPursuers)));
	const float P0Stuck = static_cast<float>(PursuerTracks[0].StuckSteps) / static_cast<float>(TotalPursuerSteps);
	const float P1Stuck = static_cast<float>(PursuerTracks[1].StuckSteps) / static_cast<float>(TotalPursuerSteps);
	const float P2Stuck = static_cast<float>(PursuerTracks[2].StuckSteps) / static_cast<float>(TotalPursuerSteps);
	
	// UE_LOG(LogTemp, Warning,
	// 	TEXT("[Ep %d | Out=%d | Dur=%.1fs] Stuck=%.2f (P0=%.2f P1=%.2f P2=%.2f) | Idle=%.2f Blocked=%.2f | Patrol=%.2f Search=%.2f Chase=%.2f"),
	// 	EpisodeIndex, static_cast<int32>(Outcome), EpisodeDurationSec,
	// 	AvgStuckRatio, P0Stuck, P1Stuck, P2Stuck,
	// 	StuckIdleSteps / TotalPursuerSteps, StuckBlockedSteps / TotalPursuerSteps,
	// 	StuckPatrolSteps / TotalPursuerSteps, StuckSearchSteps / TotalPursuerSteps, StuckChaseSteps / TotalPursuerSteps
	// 	);
}
