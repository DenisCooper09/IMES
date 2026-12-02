#include "ProportionalNavigationGuidance.h"

#include "Missile.h"

FGuidanceCommand UProportionalNavigationGuidance::ComputeGuidance(
	const FMissileState& MissileState,
	const FVector&       TargetPosition,
	const FVector&       TargetVelocity,
	double) const
{
	FGuidanceCommand Command;

	const FVector RelativePosition = TargetPosition - MissileState.Kinematics.Position;
	const double  RangeSquared     = RelativePosition.SizeSquared();

	if (RangeSquared < UE_DOUBLE_SMALL_NUMBER)
	{
		return Command;
	}

	const double  Range   = FMath::Sqrt(RangeSquared);
	const FVector LosUnit = RelativePosition / Range;

	const FVector RelativeVelocity         = TargetVelocity - MissileState.Kinematics.Velocity;
	const double  ClosingVelocity          = -FVector::DotProduct(RelativePosition, RelativeVelocity) / Range;
	const double  EffectiveClosingVelocity = FMath::Max(ClosingVelocity, FMath::Max(MissileState.Telemetry.Airspeed, 100.0));

	const FVector LosRate     = (RelativePosition ^ RelativeVelocity) / RangeSquared;
	Command.AccelerationEarth = NavigationConstant * EffectiveClosingVelocity * (LosRate ^ LosUnit);

	return Command;
}
