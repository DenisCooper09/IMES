#include "Guidance/GuidanceConfigData.h"

FGuidanceCommand UGuidanceConfigData::ComputeGuidance(
	const FMissileState& State,
	const FVector&       TargetPosition,
	const FVector&       TargetVelocity,
	const double         DeltaTime) const
{
	const FGuidanceLaw* Law = GuidanceLaw.GetPtr<FGuidanceLaw>();

	if (!Law)
		return FGuidanceCommand();

	return Law->ComputeGuidance(State, TargetPosition, TargetVelocity, DeltaTime);
}
