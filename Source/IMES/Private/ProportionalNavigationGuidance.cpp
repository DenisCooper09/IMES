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
	const double  EffectiveClosingVelocity = FMath::Max(ClosingVelocity,
	                                                   FMath::Max(MissileState.Telemetry.Airspeed, 100.0));

	// 1. Gain-Scheduled Navigation Constant (N)
	const double NavRamp    = FMath::SmoothStep(0.15, 0.65, MissileState.Telemetry.FlightTime);
	const double EffectiveN = NavigationConstant * NavRamp;

	// 2. Pure Proportional Navigation term
	const FVector LosRate  = (RelativePosition ^ RelativeVelocity) / RangeSquared;
	FVector       AccelCmd = EffectiveN * EffectiveClosingVelocity * (LosRate ^ LosUnit);

	// 3. Range-Adaptive Biased PN Midcourse Loft
	const double HorizontalRange = FVector2D(RelativePosition.X, RelativePosition.Y).Size();
	const double RangeScale      = FMath::Clamp((HorizontalRange - 3000.0) / 22000.0, 0.0, 1.0);
	const double TerminalFade    = FMath::SmoothStep(1800.0, 3800.0, Range);

	const double MissileAboveTarget = TargetPosition.Z - MissileState.Kinematics.Position.Z;
	const double CeilingFade        = 1.0 - FMath::SmoothStep(1500.0, 4500.0, MissileAboveTarget);

	const double LoftAccel = (35.0 * RangeScale) * TerminalFade * CeilingFade * NavRamp;
	AccelCmd.Z             -= LoftAccel;

	Command.AccelerationEarth = AccelCmd;
	return Command;
}
