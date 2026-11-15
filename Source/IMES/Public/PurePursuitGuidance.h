#pragma once

#include "CoreMinimal.h"
#include "GuidanceLaw.h"
#include "PurePursuitGuidance.generated.h"

/**
 * Steers the missile directly towards the target without accounting for its velocity (zero lead angle).
 */
UCLASS()
class IMES_API UPurePursuitGuidance : public UGuidanceLaw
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
	/** Proportional steering gain (higher means tighter nose tracking). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.1"))
	double PursuitGain = 2.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.0"))
	double RateDampingGain = 0.8;
};
