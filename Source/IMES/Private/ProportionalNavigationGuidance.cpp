#include "ProportionalNavigationGuidance.h"

#include "Missile.h"

FGuidanceCommand UProportionalNavigationGuidance::ComputeGuidance(
	const FMissileState& MissileState,
	const FVector&       TargetPosition,
	const FVector&       TargetVelocity,
	const double         MaxDeflectionRad,
	double) const
{
	FGuidanceCommand Command;

	const FVector RelativePosition = TargetPosition - MissileState.Position;
	const double  RangeSquared     = RelativePosition.SizeSquared();

	if (RangeSquared < UE_DOUBLE_SMALL_NUMBER)
	{
		return Command;
	}

	const double  Range   = FMath::Sqrt(RangeSquared);
	const FVector LosUnit = RelativePosition / Range;

	const FVector RelativeVelocity = TargetVelocity - MissileState.Velocity;
	const double  ClosingVelocity  = -FVector::DotProduct(RelativePosition, RelativeVelocity) / Range;

	if (ClosingVelocity <= 0.0)
	{
		return Command;
	}

	const FVector LosRate              = (RelativePosition ^ RelativeVelocity) / RangeSquared;
	const FVector AccelerationCmdEarth = NavigationConstant * ClosingVelocity * (LosRate ^ LosUnit);

	const FVector AccelerationCmdBody = MissileState.EarthToBody(AccelerationCmdEarth);

	const double PitchAcceleration = -AccelerationCmdBody.Z;
	const double YawAcceleration   = AccelerationCmdBody.Y;

	const double RawPitchCmd = -AccelerationToFinGain * PitchAcceleration + RateDampingGain * MissileState.PitchRate;
	const double RawYawCmd   = -AccelerationToFinGain * YawAcceleration + RateDampingGain * MissileState.YawRate;

	Command.DeltaPitch = FMath::Clamp(RawPitchCmd, -MaxDeflectionRad, MaxDeflectionRad);
	Command.DeltaYaw   = FMath::Clamp(RawYawCmd, -MaxDeflectionRad, MaxDeflectionRad);

	return Command;
}
