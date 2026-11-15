#include "PurePursuitGuidance.h"

#include "Missile.h"

FGuidanceCommand UPurePursuitGuidance::ComputeGuidance(
	const FMissileState& Missile,
	const FVector&       TargetPosition,
	const FVector&,
	const double MaxDeflectionRad,
	const double) const
{
	FGuidanceCommand Command;

	const FVector LosEarth = TargetPosition - Missile.Position;

	const FVector LosBody = FVector(
		Missile.Dcm[0][0] * LosEarth.X + Missile.Dcm[1][0] * LosEarth.Y + Missile.Dcm[2][0] * LosEarth.Z,
		Missile.Dcm[0][1] * LosEarth.X + Missile.Dcm[1][1] * LosEarth.Y + Missile.Dcm[2][1] * LosEarth.Z,
		Missile.Dcm[0][2] * LosEarth.X + Missile.Dcm[1][2] * LosEarth.Y + Missile.Dcm[2][2] * LosEarth.Z
	);

	const double PitchError = FMath::Atan2(-LosBody.Z, LosBody.X);
	const double YawError   = FMath::Atan2(LosBody.Y, LosBody.X);

	const double RawPitchCmd = (-PursuitGain * PitchError) + (RateDampingGain * Missile.PitchRate);
	const double RawYawCmd   = (-PursuitGain * YawError) + (RateDampingGain * Missile.YawRate);

	Command.DeltaPitch = FMath::Clamp(RawPitchCmd, -MaxDeflectionRad, MaxDeflectionRad);
	Command.DeltaYaw   = FMath::Clamp(RawYawCmd, -MaxDeflectionRad, MaxDeflectionRad);

	return Command;
}
