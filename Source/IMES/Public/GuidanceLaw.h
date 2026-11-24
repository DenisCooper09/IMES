#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GuidanceLaw.generated.h"

struct FMissileState;

USTRUCT(BlueprintType)
struct FGuidanceCommand
{
	GENERATED_BODY()

	FVector AccelerationEarth = FVector::ZeroVector;
};

/**
 * Base class for missile guidance algorithms.
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced)
class IMES_API UGuidanceLaw : public UObject
{
	GENERATED_BODY()

public:
	/** Computes the steering command for the current simulation step. */
	virtual FGuidanceCommand ComputeGuidance(
		const FMissileState& MissileState,
		const FVector&       TargetPosition,
		const FVector&       TargetVelocity,
		double               DeltaTime
	) const PURE_VIRTUAL(UGuidanceLaw::ComputeGuidance, return FGuidanceCommand();)
};
