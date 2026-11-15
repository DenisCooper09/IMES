#include "PurePursuitGuidance.h"

#include "Missile.h"

FGuidanceCommand UPurePursuitGuidance::ComputeGuidance(
	const FMissileState& MissileState,
	const FVector&       TargetPosition,
	const FVector&,
	const double MaxDeflectionRad,
	const double) const
{
	FGuidanceCommand Command;

	const FVector LosEarth = TargetPosition - MissileState.Position;

	const FVector LosBody = MissileState.EarthToBody(LosEarth);

	const double PitchError = FMath::Atan2(-LosBody.Z, LosBody.X);
	const double YawError   = FMath::Atan2(LosBody.Y, LosBody.X);

	const double RawPitchCmd = (-PursuitGain * PitchError) + (RateDampingGain * MissileState.PitchRate);
	const double RawYawCmd   = (-PursuitGain * YawError) + (RateDampingGain * MissileState.YawRate);

	Command.DeltaPitch = FMath::Clamp(RawPitchCmd, -MaxDeflectionRad, MaxDeflectionRad);
	Command.DeltaYaw   = FMath::Clamp(RawYawCmd, -MaxDeflectionRad, MaxDeflectionRad);

	return Command;
}
