#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MissilePropulsion.generated.h"

struct FMissileState;
struct FMissilePropulsionParams;

USTRUCT(BlueprintType)
struct FMissilePropulsion
{
	GENERATED_BODY()

	void Initialize(const FMissilePropulsionParams& Params);
	void Step(const FMissilePropulsionParams& Params, FMissileState& State, double DeltaTime) const;

private:
	double TotalImpulse = 0.0;
	double BurnTime     = 0.0;
};
