// Fill out your copyright notice in the Description page of Project Settings.

#include "LearningOrchestrator.h"

#include "EngineUtils.h"
#include "Arena/ArenaCell.h"
#include "Character/PursuerCharacter.h"
#include "LearningAgentsManager.h"

ALearningOrchestrator::ALearningOrchestrator()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	
	LearningManager = CreateDefaultSubobject<ULearningAgentsManager>(TEXT("LearningManager"));
}
	
int32 ALearningOrchestrator::RegisterAllArenaPursuers()
{
	ManagedArenas.Reset();
	
	UWorld* World = GetWorld();
	if (!World || !LearningManager)
	{
		return 0;
	}
	
	int32 RegisteredCount = 0;
	
	for (TActorIterator<AArenaCell> It(World); It; ++It)
	{
		AArenaCell* Arena = *It;
		if (!Arena)
		{
			continue;
		}
		
		Arena->ConfigureForRL(TargetTier, bSanityCheck1v1);
		ManagedArenas.Add(Arena);
		
		for (int32 Slot = 0; Slot < 3; Slot++)
		{
			if (!Arena->IsPursuerActive(Slot))
			{
				continue;
			}
			
			if (APursuerCharacter* Pursuer = Arena->GetPursuer(Slot))
			{
				LearningManager->AddAgent(Pursuer);
				RegisteredCount++;
			}
		}
	}
	
	UE_LOG(LogTemp, Display, TEXT("LearningOrchestrator registered %d pursuers across %d arenas (Sanity1v1=%d)."), RegisteredCount, ManagedArenas.Num(), bSanityCheck1v1 ? 1 : 0);
	
	return RegisteredCount;
}
