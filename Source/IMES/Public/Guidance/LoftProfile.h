#pragma once

#include "CoreMinimal.h"
#include "LoftProfile.generated.h"

struct FMissileState;
struct FEngagementGeometry;

/**
 * Modular midcourse lofting profile that biases guidance upward to conserve energy in thinner high-altitude air.
 */
USTRUCT(BlueprintType)
struct IMES_API FLoftProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loft")
	bool bEnable = true;

	/** X = Horizontal Range (km), Y = Desired Climb Pitch Angle (degrees) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loft", meta = (EditCondition = "bEnable"))
	FRuntimeFloatCurve DesiredClimbAngleDegByRangeKm;

	/** Pitch angle proportional gain (1/s) converting angle error into vertical acceleration. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loft", meta = (EditCondition = "bEnable", ClampMin = "0.1"))
	double PitchAngleGain = 1.5;

	/** Maximum upward acceleration bias (m/s^2) so lofting never overpowers Proportional Navigation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loft", meta = (EditCondition = "bEnable", ClampMin = "0.0"))
	double MaxLoftAcceleration = 25.0;

	double ComputeLoftAccelerationZ(
		const FMissileState&       State,
		const FEngagementGeometry& Geometry
	) const;
};
