#pragma once

#include "CoreMinimal.h"
#include "GuidanceLaw.h"
#include "PurePursuitGuidance.generated.h"

/**
 * Steers the missile directly towards the target without accounting for its velocity (zero lead angle).
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Pure Pursuit Guidance"))
struct IMES_API FPurePursuitGuidance : public FGuidanceLaw
{
	GENERATED_BODY()

	/** Proportional steering gain (higher means tighter nose tracking). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.1"))
	double PursuitGain = 2.0;

protected:
	virtual FGuidanceCommand ComputeGuidanceCommand(
		const FMissileState&       MissileState,
		const FEngagementGeometry& Geometry,
		double                     DeltaTime
	) const override;
};
