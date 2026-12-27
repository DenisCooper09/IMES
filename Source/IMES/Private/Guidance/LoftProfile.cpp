#include "Guidance/LoftProfile.h"
#include "Guidance/Laws/GuidanceLaw.h"
#include "Missile/Missile.h"

double FLoftProfile::ComputeLoftAccelerationZ(
	const FMissileState&       State,
	const FEngagementGeometry& Geometry) const
{
	if (!bEnable || State.Telemetry.Airspeed < 50.0)
		return 0.0;

	const double RangeKm         = Geometry.HorizontalRange / 1000.0;
	const double DesiredPitchDeg = DesiredClimbAngleDegByRangeKm.GetRichCurveConst()->Eval(RangeKm, 0.0);
	const double DesiredPitchRad = FMath::DegreesToRadians(DesiredPitchDeg);

	// NED: -Velocity.Z is upward speed
	const double CurrentPitchRad = FMath::Asin(FMath::Clamp(-State.Kinematics.Velocity.Z / State.Telemetry.Airspeed,-1.0, 1.0));

	// Only bias upward when below desired climb angle; let PN handle pitch-over and dive
	const double PitchErrorRad = FMath::Max(0.0, DesiredPitchRad - CurrentPitchRad);
	const double NavRamp       = FMath::SmoothStep(0.15, 0.65, State.Telemetry.FlightTime);

	const double RawLoftAccel = PitchErrorRad * PitchAngleGain * 100.0 * NavRamp;
	return -FMath::Min(RawLoftAccel, MaxLoftAcceleration);
}
