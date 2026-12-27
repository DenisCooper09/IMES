#pragma once

#include "CoreMinimal.h"

enum class EMissileSimStatus : uint8
{
	Flying,
	StructuralFailure
};

struct FTargetState
{
	FVector Position = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;
};

/**
 * 
 */
class IMES_API FMissileSimulation
{
public:
	void Initialize();
};
