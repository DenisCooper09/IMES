#include "Guidance/Laws/PurePursuitGuidance.h"

#include "Missile/Missile.h"

FGuidanceCommand FPurePursuitGuidance::ComputeGuidanceCommand(
	const FMissileState&       MissileState,
	const FEngagementGeometry& Geometry,
	double) const
{
	FGuidanceCommand Command;

	const FVector VelocityUnit      = MissileState.Kinematics.Velocity.GetSafeNormal();
	const FVector TurnAxis          = VelocityUnit ^ Geometry.LosUnit;
	const FVector DesiredOmegaEarth = TurnAxis * PursuitGain;

	Command.AccelerationEarth = DesiredOmegaEarth ^ MissileState.Kinematics.Velocity;

	return Command;
}
