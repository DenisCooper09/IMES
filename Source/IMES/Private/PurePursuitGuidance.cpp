#include "PurePursuitGuidance.h"

#include "Missile.h"

FGuidanceCommand UPurePursuitGuidance::ComputeGuidance(
	const FMissileState& MissileState,
	const FVector&       TargetPosition,
	const FVector&,
	const double) const
{
	FGuidanceCommand Command;

	const FVector LosEarth = TargetPosition - MissileState.Position;
	const double  Range    = LosEarth.Size();

	if (Range < UE_DOUBLE_SMALL_NUMBER || MissileState.Airspeed < 1.0)
	{
		return Command;
	}

	const FVector LosUnit           = LosEarth / Range;
	const FVector VelocityUnit      = MissileState.Velocity.GetSafeNormal();
	const FVector TurnAxis          = VelocityUnit ^ LosUnit;
	const FVector DesiredOmegaEarth = TurnAxis * PursuitGain;

	Command.AccelerationEarth = DesiredOmegaEarth ^ MissileState.Velocity;

	return Command;
}
