#pragma once

#include "CoreMinimal.h"
#include "GuidanceLaw.h"
#include "Guidance/LoftProfile.h"
#include "ProportionalNavigationGuidance.generated.h"

/**
 * Two objects are on a collision course if the LOS between them does not change direction as distance closes.
 * Proportional navigation zeroes the LOS rate by applying a lateral acceleration to missile proportional to that rate.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "Proportional Navigation Guidance"))
struct IMES_API FProportionalNavigationGuidance : public FGuidanceLaw
{
	GENERATED_BODY()

	/** Navigation ratio N (typically 3.0 to 5.0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guidance", meta = (ClampMin = "1.0"))
	double NavigationConstant = 4.0;

	/** Optional midcourse loft profile (inherited by APN, excluded from Pure Pursuit). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guidance")
	FLoftProfile LoftProfile;

protected:
	virtual FGuidanceCommand ComputeGuidanceCommand(
		const FMissileState&       State,
		const FEngagementGeometry& Geometry,
		double                     DeltaTime
	) const override;
};
