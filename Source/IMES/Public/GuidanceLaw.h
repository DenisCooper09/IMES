#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GuidanceLaw.generated.h"

struct FMissileState;

USTRUCT(BlueprintType)
struct FGuidanceCommand
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FVector AccelerationEarth = FVector::ZeroVector;
};

struct FEngagementGeometry
{
	FVector TargetPosition = FVector::ZeroVector;
	FVector TargetVelocity = FVector::ZeroVector;

	FVector RelativePosition = FVector::ZeroVector;
	FVector RelativeVelocity = FVector::ZeroVector;

	FVector LosUnit = FVector::ZeroVector;
	FVector LosRate = FVector::ZeroVector;

	double Range           = 0.0;
	double RangeSquared    = 0.0;
	double HorizontalRange = 0.0;
	double ClosingVelocity = 0.0;
};

/**
 * Base struct for stateless missile guidance algorithms.
 */
USTRUCT(BlueprintType)
struct IMES_API FGuidanceLaw
{
	GENERATED_BODY()

	virtual ~FGuidanceLaw() = default;

	/** Computes engagement geometry and delegates steering command generation to the derived guidance law. */
	FGuidanceCommand ComputeGuidance(
		const FMissileState& State,
		const FVector&       TargetPosition,
		const FVector&       TargetVelocity,
		double               DeltaTime
	) const;

protected:
	virtual FGuidanceCommand ComputeGuidanceCommand(
		const FMissileState&       State,
		const FEngagementGeometry& Geometry,
		double                     DeltaTime
	) const PURE_VIRTUAL(UGuidanceLaw::ComputeGuidanceCommand, return FGuidanceCommand();)

private:
	static bool ComputeEngagementGeometry(
		const FMissileState& State,
		const FVector&       TargetPosition,
		const FVector&       TargetVelocity,
		FEngagementGeometry& Geometry
	);
};
