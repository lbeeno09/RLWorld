// Fill out your copyright notice in the Description page of Project Settings.

#include "ArenaEQSContext.h"
#include "Arena/ArenaCell.h"
#include "Character/EvaderCharacter.h"
#include "Character/PursuerCharacter.h"
#include "EnvironmentQuery/EnvQueryTypes.h"
#include "EnvironmentQuery/Items/EnvQueryItemType_Actor.h"
#include "EnvironmentQuery/Items/EnvQueryItemType_Point.h"

namespace
{
	APawn* ResolveQuerierPawn(const FEnvQueryInstance& QueryInstance)
	{
		UObject* OwnerObj = QueryInstance.Owner.Get();
		if (APawn* Pawn = Cast<APawn>(OwnerObj))
		{
			return Pawn;
		}
		
		if (const AController* Controller = Cast<AController>(OwnerObj))
		{
			return Controller->GetPawn();
		}
		
		return nullptr;
	}	
}

void UEQC_ArenaPursuers::ProvideContext(FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const
{
	const AEvaderCharacter* Evader = Cast<AEvaderCharacter>(ResolveQuerierPawn(QueryInstance));
	const AArenaCell* Arena = Evader ? Evader->GetOwnerArena() : nullptr;
	if (!Arena)
	{
		return;
	}
	
	TArray<AActor*> PursuerActors;
	for (int32 i = 0; i < 3; i++)
	{
		if (!Arena->IsPursuerActive(i))
		{
			continue;
		}
		
		if (APursuerCharacter* Pursuer = Arena->GetPursuer(i))
		{
			PursuerActors.Add(Pursuer);
		}
	}
	
	UEnvQueryItemType_Actor::SetContextHelper(ContextData, PursuerActors);
}

void UEQC_EvaderTargetExit::ProvideContext(FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const
{
	const AEvaderCharacter* Evader = Cast<AEvaderCharacter>(ResolveQuerierPawn(QueryInstance));
	const AArenaCell* Arena = Evader ? Evader->GetOwnerArena() : nullptr;
	if (!Arena)
	{
		return;
	}
	
	const FVector ExitLoc = Arena->GetExitWorldLocation(Evader->GetTargetExitIndex());
	
	UEnvQueryItemType_Point::SetContextHelper(ContextData, ExitLoc);
}

void UEQC_PursuerSearchCenter::ProvideContext(FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const
{
	const APursuerCharacter* Pursuer = Cast<APursuerCharacter>(ResolveQuerierPawn(QueryInstance));
	const AArenaCell* Arena = Pursuer ? Pursuer->GetOwnerArena() : nullptr;
	if (!Arena)
	{
		return;
	}
	
	const FTier0SharedIntel& Intel = Arena->GetTier0Intel();
	const FVector Center = Intel.bHasAlert ? Intel.LastKnownEvaderLoc : Pursuer->GetActorLocation();
	
	UEnvQueryItemType_Point::SetContextHelper(ContextData, Center);
}

void UEQC_PursuerTeammates::ProvideContext(FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const
{
	const APursuerCharacter* SelfPursuer = Cast<APursuerCharacter>(ResolveQuerierPawn(QueryInstance));
	const AArenaCell* Arena = SelfPursuer ? SelfPursuer->GetOwnerArena() : nullptr;
	if (!Arena)
	{
		return;
	}
	
	TArray<AActor*> Teammates;
	for (int32 i = 0; i < 3; i++)
	{
		if (!Arena->IsPursuerActive(i))
		{
			continue;
		}
		APursuerCharacter* Other = Arena->GetPursuer(i);
		if (Other && Other != SelfPursuer)
		{
			Teammates.Add(Other);
		}
	}
	
	UEnvQueryItemType_Actor::SetContextHelper(ContextData, Teammates);
}
