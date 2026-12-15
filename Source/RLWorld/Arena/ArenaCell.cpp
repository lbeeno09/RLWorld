// Fill out your copyright notice in the Description page of Project Settings.

#include "ArenaCell.h"

#include "Character/EvaderCharacter.h"
#include "Character/PursuerCharacter.h"
#include "Telemetry/ArenaTelemetryComponent.h"
#include "Components/BoxComponent.h"
#include "Config/ExperimentConfig.h"
#include "NavigationSystem.h"

AArenaCell::AArenaCell()
{
	PrimaryActorTick.bCanEverTick = true;

	ArenaRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ArenaRoot"));
	SetRootComponent(ArenaRoot);
	
	PursuerSpawn0 = CreateDefaultSubobject<USceneComponent>(TEXT("PursuerSpawn0"));
	PursuerSpawn0->SetupAttachment(ArenaRoot);
	PursuerSpawn0->SetRelativeLocation(FVector(150.0f, -600.0f, 100.0f));
	PursuerSpawn0->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));

	PursuerSpawn1 = CreateDefaultSubobject<USceneComponent>(TEXT("PursuerSpawn1"));
	PursuerSpawn1->SetupAttachment(ArenaRoot);
	PursuerSpawn1->SetRelativeLocation(FVector(250.0f, 0.0f, 100.0f));
	PursuerSpawn1->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	
	PursuerSpawn2 = CreateDefaultSubobject<USceneComponent>(TEXT("PursuerSpawn2"));
	PursuerSpawn2->SetupAttachment(ArenaRoot);
	PursuerSpawn2->SetRelativeLocation(FVector(150.0f, 600.0f, 100.0f));
	PursuerSpawn2->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));

	EvaderSpawnA = CreateDefaultSubobject<USceneComponent>(TEXT("EvaderSpawnA"));
	EvaderSpawnA->SetupAttachment(ArenaRoot);
	EvaderSpawnA->SetRelativeLocation(FVector(-950.0f, -550.0f, 100.0f));

	EvaderSpawnB = CreateDefaultSubobject<USceneComponent>(TEXT("EvaderSpawnB"));
	EvaderSpawnB->SetupAttachment(ArenaRoot);
	EvaderSpawnB->SetRelativeLocation(FVector(-950.0f, 550.0f, 100.0f));
	
	ExitZoneA = CreateDefaultSubobject<UBoxComponent>(TEXT("ExitZoneA"));
	ExitZoneA->SetupAttachment(ArenaRoot);
	ExitZoneA->SetBoxExtent(FVector(150.0f, 150.0f, 150.0f));
	ExitZoneA->SetRelativeLocation(FVector(900.0f, -650.0f, 150.0f));
	ExitZoneA->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ExitZoneB = CreateDefaultSubobject<UBoxComponent>(TEXT("ExitZoneB"));
	ExitZoneB->SetupAttachment(ArenaRoot);
	ExitZoneB->SetBoxExtent(FVector(150.0f, 150.0f, 150.0f));
	ExitZoneB->SetRelativeLocation(FVector(900.0f, 650.0f, 150.0f));
	ExitZoneB->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	 
	TelemetryComp = CreateDefaultSubobject<UArenaTelemetryComponent>(TEXT("TelemetryComp"));
}

void AArenaCell::BeginPlay()
{
	Super::BeginPlay();
	
	PursuerSpawns = { PursuerSpawn0, PursuerSpawn1, PursuerSpawn2 };
	EvaderSpawns = { EvaderSpawnA, EvaderSpawnB };
	ExitZones = { ExitZoneA, ExitZoneB };
	
	if (!Config)
	{
		UE_LOG(LogTemp, Error, TEXT("ArenaCell %d has no ExperimentConfig assigned!"), ArenaId);
		return;
	}
	
	SpawnArenaAgents();
	ResetArena(true);
}

void AArenaCell::SpawnArenaAgents()
{
	UWorld* World = GetWorld();
	if (!World || !PursuerClass || !EvaderClass)
	{
		UE_LOG(LogTemp, Error, TEXT("ArenaCell %d missing PursuerClass or EvaderClass!"), ArenaId);
		return;
	}
	
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	
	Pursuers.SetNum(3);
	for (int32 i = 0; i < 3; i++)
	{
		const FTransform SpawnXform = PursuerSpawns[i]->GetComponentTransform();
		APursuerCharacter* Pursuer = World->SpawnActor<APursuerCharacter>(PursuerClass, SpawnXform, SpawnParams);
		if (Pursuer)
		{
			Pursuer->InitializeForArena(this, i, Config);
			Pursuers[i] = Pursuer;
		}
	}
	
	const FTransform EvaderXform = EvaderSpawns[0]->GetComponentTransform();
	Evader = World->SpawnActor<AEvaderCharacter>(EvaderClass, EvaderXform, SpawnParams);
	if (Evader)
	{
		Evader->InitializeForArena(this, Config);
	}
}

void AArenaCell::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!Config || !Evader || Pursuers.Num() < 3)
	{
		return;
	}
	
	if (CurrentOutcome != EEpisodeOutcome::InProgress)
	{
		return;
	}
	
	EpisodeElapsedSec += DeltaTime;
	
	if (bRecordTelemetry && TelemetryComp)
	{
		TelemetryComp->SampleStep(DeltaTime);
	}
	
	EvaluateMatchRules();
	
	if (CurrentOutcome == EEpisodeOutcome::InProgress)
	{
		return;
	}
	
	if (bRecordTelemetry && TelemetryComp)
	{
		TelemetryComp->FinalizeAndWriteCSV(CurrentOutcome, EpisodeElapsedSec, TelemetryFileName);
	}
	
	if (bAutoResetOnFinish)
	{
		if (EpisodeCounter < Config->EvalEpisodeCount)
		{
			ResetArena(true);
		}
		else
		{
			UE_LOG(LogTemp, Display, TEXT("ArenaCell %d finished %d evaluation episodes."), ArenaId, EpisodeCounter);
			SetActorTickEnabled(false);
		}
	}
}

void AArenaCell::EvaluateMatchRules()
{
	const FVector EvaderLoc = Evader->GetActorLocation();
	
	// check physical capture by pursuers
	const float CaptureRadiusSq = FMath::Square(Config->CaptureRadiusCm);
	for (int32 i = 0; i < 3; i++)
	{
		if (!IsPursuerActive(i))
		{
			continue;
		}
		
		if (Pursuers[i] && FVector::DistSquared2D(Pursuers[i]->GetActorLocation(), EvaderLoc) <= CaptureRadiusSq)
		{
			CurrentOutcome = EEpisodeOutcome::PursuerCapture;
			return;
		}
	}
	
	// check if evader reached exit
	for (const UBoxComponent* Zone : ExitZones)
	{
		if (IsPointInsideExitZone(Zone, EvaderLoc))
		{
			CurrentOutcome = EEpisodeOutcome::EvaderEscaped;
			return;
		}
	}
	
	// check timeout
	if (EpisodeElapsedSec >= Config->EpisodeTimeLimitSec)
	{
		CurrentOutcome = EEpisodeOutcome::Timeout;
	}
}

bool AArenaCell::IsPointInsideExitZone(const UBoxComponent* Zone, const FVector& WorldPoint) const
{
	if (!Zone)
	{
		return false;
	}
	
	const FVector LocalPt = Zone->GetComponentTransform().InverseTransformPosition(WorldPoint);
	const FVector Extent = Zone->GetUnscaledBoxExtent();
	
	return FMath::Abs(LocalPt.X) <= Extent.X
	&& FMath::Abs(LocalPt.Y) <= Extent.Y
	&& FMath::Abs(LocalPt.Z) <= Extent.Z;
}

void AArenaCell::ResetArena(bool bForce)
{
	if (!bForce && LastResetFrame == GFrameCounter)
	{
		return;
	}
	LastResetFrame = GFrameCounter;
	
	EpisodeCounter++;
	Rng.Initialize(BaseRandomSeed + (ArenaId * 10000) + EpisodeCounter);
	
	CurrentOutcome = EEpisodeOutcome::InProgress;
	EpisodeElapsedSec = 0.0f;
	
	for (int32 i = 0; i < 3; i++)
	{
		RadioBuffer[i].Reset();
		LastBroadcastTimestamp[i] = -999.0f;
		
		if (Pursuers.IsValidIndex(i) && Pursuers[i])
		{
			if (!IsPursuerActive(i))
			{
				Pursuers[i]->SetActorHiddenInGame(true);	
				Pursuers[i]->SetActorEnableCollision(false);	
				Pursuers[i]->SetActorLocation(GetActorLocation() + FVector(0.0f, 0.0f, -2000.0f));
			}
			else if (PursuerSpawns.IsValidIndex(i))
			{
				const int32 SpawnIndex = (bSanityCheck1v1 && i == 0) ? 1 : i;
				Pursuers[i]->ResetForNewEpisode(PursuerSpawns[SpawnIndex]->GetComponentTransform());
			}
		}
	}
	
	const EEvaderProfile NextProfile = SelectEvaderProfileForEpisode();
	const int32 SpawnIdx = Rng.RandRange(0, EvaderSpawns.Num() - 1);
	const int32 ExitIdx = Rng.RandRange(0, ExitZones.Num() - 1);
	
	if (Evader && EvaderSpawns.IsValidIndex(SpawnIdx))
	{
		Evader->ResetForNewEpisode(EvaderSpawns[SpawnIdx]->GetComponentTransform(), NextProfile, ExitIdx);
	}
	
	if (bRecordTelemetry && TelemetryComp)
	{
		TelemetryComp->BeginEpisode(this, Config, EpisodeCounter, ActiveTier, NextProfile);
	}
}

EEvaderProfile AArenaCell::SelectEvaderProfileForEpisode()
{
	if (bUseHeldOutEvaderOnly)
	{
		return EEvaderProfile::HeldOutUnseen;
	}
	
	const int32 Pick = Rng.RandRange(0, 2);
	
	return static_cast<EEvaderProfile>(Pick);
}

void AArenaCell::ReportTier0Intel(int32 ReporterSlot, const FVector& WorldLocation)
{
	Tier0Intel.bHasAlert = true;
	Tier0Intel.LastKnownEvaderLoc = WorldLocation;
	Tier0Intel.LastAlertTimeSec = EpisodeElapsedSec;
	Tier0Intel.ReporterSlot = ReporterSlot;

}

bool AArenaCell::IsTier0AlertFresh(float MaxAgeSec) const
{
	return Tier0Intel.bHasAlert && ((EpisodeElapsedSec - Tier0Intel.LastAlertTimeSec) <= MaxAgeSec);
}

FVector AArenaCell::GetPatrolPointForSlot(int32 SlotIndex)
{
	float MinY = -850.0f;
	float MaxY = 850.0f;
	if (SlotIndex == 0)
	{
		MinY = -880.0f;
		MaxY = -280.0f;
	}
	else if (SlotIndex == 1)
	{
		MinY = -360.0f;
		MaxY = 360.0f;
	}
	else if (SlotIndex == 2)
	{
		MinY = 280.0f;
		MaxY = 880.0f;
	}
	
	const APursuerCharacter* Pursuer = GetPursuer(SlotIndex);
	const FVector CurrentLoc = Pursuer ? Pursuer->GetActorLocation() : GetActorLocation();
	FVector FallbackLoc = GetActorLocation();
	
	if (const UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		for (int32 Attempt = 0; Attempt < 12; Attempt++)
		{
			const FVector LocalSample(Rng.FRandRange(-450.0f, 600.0f), Rng.FRandRange(MinY, MaxY), 50.0f);
			const FVector WorldSample = GetActorTransform().TransformPosition(LocalSample);

			FNavLocation Projected;
			if (NavSys->ProjectPointToNavigation(WorldSample, Projected, FVector(200.0f, 200.0f, 200.0f)))
			{
				FallbackLoc = Projected.Location;
				if (FVector::Dist2D(CurrentLoc, Projected.Location) >= 450.f)
				{
					return Projected.Location;
				}
			}
		}
	}
	
	return FallbackLoc;
}

void AArenaCell::SubmitRadioToke(int32 SenderSlot, int32 TokenId)
{
	if (!Config || SenderSlot < 0 || SenderSlot >= 3 || !Pursuers.IsValidIndex(SenderSlot) || !Pursuers[SenderSlot])
	{
		return;
	}
	
	const int32 ClampedToken = FMath::Clamp(TokenId, 0, Config->RadioVocabSize - 1);
	if (ClampedToken == 0)
	{
		RadioBuffer[SenderSlot].Reset();
		return;
	}
	
	// enforce cooldown
	if ((EpisodeElapsedSec - LastBroadcastTimestamp[SenderSlot]) < Config->RadioCooldownSec)
	{
		RadioBuffer[SenderSlot].Reset();
		return;
	}
	
	LastBroadcastTimestamp[SenderSlot] = EpisodeElapsedSec;
	RadioBuffer[SenderSlot].TokenId = ClampedToken;
	RadioBuffer[SenderSlot].SenderWorldLocation = Pursuers[SenderSlot]->GetActorLocation();
	RadioBuffer[SenderSlot].TimestampSec = EpisodeElapsedSec;
	RadioBuffer[SenderSlot].bValid = true;
	
	if (bRecordTelemetry && TelemetryComp)
	{
		TelemetryComp->RecordRadioBroadcast(SenderSlot, ClampedToken);
	}
}

FRadioPacket AArenaCell::GetTeammateRadioPacket(int32 ReceiverSlot, int32 TeammateSlot) const
{
	FRadioPacket Empty;
	if (!Config || ReceiverSlot < 0 || ReceiverSlot >= 3 || TeammateSlot < 0 || TeammateSlot >= 3 || ReceiverSlot == TeammateSlot)
	{
		return Empty;
	}
	
	const FRadioPacket& Packet = RadioBuffer[TeammateSlot];
	if (!Packet.bValid || !Pursuers.IsValidIndex(ReceiverSlot) || !Pursuers[ReceiverSlot])
	{
		return Empty;
	}
	
	const float DistSq = FVector::DistSquared2D(Pursuers[ReceiverSlot]->GetActorLocation(), Packet.SenderWorldLocation);
	if (DistSq > FMath::Square(Config->RadioRangeCm))
	{
		return Empty;
	}
	
	return Packet;
}

bool AArenaCell::IsLocationNearAnyExit(const FVector& WorldLocation, float RadiusCm) const
{
	const float RadiusSq = FMath::Square(RadiusCm);
	for (const UBoxComponent* Zone : ExitZones)
	{
		if (Zone && FVector::DistSquared2D(WorldLocation, Zone->GetComponentLocation()) <= RadiusSq)
		{
			return true;
		}
	}
	
	return false;
}

FVector AArenaCell::GetExitWorldLocation(int32 ExitIndex) const
{
	if (ExitZones.IsValidIndex(ExitIndex) && ExitZones[ExitIndex])
	{
		return ExitZones[ExitIndex]->GetComponentLocation();
	}	
	
	return GetActorLocation();
}

APursuerCharacter* AArenaCell::GetPursuer(int32 SlotIndex) const
{
	return Pursuers.IsValidIndex(SlotIndex) ? Pursuers[SlotIndex].Get() : nullptr;
}

void AArenaCell::ConfigureForRL(EPursuerTier InTier, bool bInSanityCheck1v1)
{
	ActiveTier = InTier;
	bSanityCheck1v1 = bInSanityCheck1v1;
	bAutoResetOnFinish = false;
	
	const bool bDirectRL = (ActiveTier == EPursuerTier::Tier3_PureMARL) || bSanityCheck1v1;
	for (int32 i = 0; i < Pursuers.Num(); i++)
	{
		if (!Pursuers[i])
		{
			continue;
		}
		
		Pursuers[i]->SetDirectRLControlMode(bDirectRL);
		
		const bool bActive = IsPursuerActive(i);
		Pursuers[i]->SetActorHiddenInGame(!bActive);
		Pursuers[i]->SetActorEnableCollision(bActive);
		if(!bActive)
		{
			Pursuers[i]->SetActorLocation(GetActorLocation() + FVector(0.0f, 0.0f, -2000.0f));
		}
	}
	
	ResetArena(true);
}
