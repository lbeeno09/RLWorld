// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EnvironmentQuery/EnvQueryContext.h"
#include "ArenaEQSContext.generated.h"

// Provide pursuers in querier's arena; used by Evader EQS
UCLASS()
class RLWORLD_API UEQC_ArenaPursuers : public UEnvQueryContext
{
	GENERATED_BODY()
	
	virtual void ProvideContext(FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const override;
};

// Provide evader's active target exit location; used by evader
UCLASS()
class RLWORLD_API UEQC_EvaderTargetExit : public UEnvQueryContext
{
	GENERATED_BODY()
	
	virtual void ProvideContext(FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const override;
};

// Provide tier0's LastKnownEvaderLoc; used for Pursuer 
UCLASS()
class RLWORLD_API UEQC_PursuerSearchCenter : public UEnvQueryContext
{
	GENERATED_BODY()
	
	virtual void ProvideContext(FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const override;
};

// Provide other 2 pursuer teammate; used by pursuer
UCLASS()
class RLWORLD_API UEQC_PursuerTeammates : public UEnvQueryContext
{
	GENERATED_BODY()
	
	virtual void ProvideContext(FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const override;
};
