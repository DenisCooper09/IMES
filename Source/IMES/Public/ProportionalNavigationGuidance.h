#pragma once

#include "CoreMinimal.h"
#include "GuidanceLaw.h"
#include "ProportionalNavigationGuidance.generated.h"

/**
 * Two objects are on a collision course if the LOS between them does not change direction as distance closes.
 * Proportional navigation zeroes the LOS rate by applying a lateral acceleration to missile proportional to that rate.
 */
UCLASS()
class IMES_API UProportionalNavigationGuidance : public UGuidanceLaw
{
	GENERATED_BODY()

public:
	virtual FGuidanceCommand ComputeGuidance(
		const FMissileState& MissileState,
		const FVector&       TargetPosition,
		const FVector&       TargetVelocity,
		double               MaxDeflectionRad,
		double               DeltaTime
	) const override;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1.0", ClampMax = "10.0"))
	double NavigationConstant = 4.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.0001"))
	double AccelerationToFinGain = 0.002;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.0"))
	double RateDampingGain = 0.8;
};
