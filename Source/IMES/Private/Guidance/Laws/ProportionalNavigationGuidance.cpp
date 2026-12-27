#include "Guidance/Laws/ProportionalNavigationGuidance.h"

#include "Missile/Missile.h"

FGuidanceCommand FProportionalNavigationGuidance::ComputeGuidanceCommand(
	const FMissileState&       State,
	const FEngagementGeometry& Geometry,
	double) const
{
	FGuidanceCommand Command;

	// Clamp closing velocity about 150 m/s so guidance stays active during beaming or tail-chase engagements
	const double EffectiveClosingVelocity = FMath::Max(Geometry.ClosingVelocity,
	                                                   FMath::Max(State.Telemetry.Airspeed, 100.0));

	// Gain-scheduled navigation constant (N)
	const double NavRamp    = FMath::SmoothStep(0.15, 0.65, State.Telemetry.FlightTime);
	const double EffectiveN = NavigationConstant * NavRamp;

	// Pure proportional navigation term
	FVector AccelerationCmd = EffectiveN * EffectiveClosingVelocity * (Geometry.LosRate ^ Geometry.LosUnit);

	// Loft upward on long-range engagements to conserve kinetic energy in thinner high-altitude air
	AccelerationCmd.Z += LoftProfile.ComputeLoftAccelerationZ(State, Geometry);

	Command.AccelerationEarth = AccelerationCmd;
	return Command;
}
