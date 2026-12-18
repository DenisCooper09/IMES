#include "MissileAutopilot.h"
#include "Missile.h"
#include "MissileConfigData.h"
#include "StandardAtmosphere.h"
#include "PhysicsEngine/PhysicsSettings.h"

void UMissileAutopilot::Reset()
{
	PitchIntegral = 0.0;
	YawIntegral   = 0.0;
	PitchActuator = 0.0;
	YawActuator   = 0.0;
	RollActuator  = 0.0;
}

FVector UMissileAutopilot::ComputeDeflections(const FMissileConfig&   Config, const FMissileState& State,
                                              const FGuidanceCommand& Command, double              DeltaTime)
{
	const double AirDensity      = FStandardAtmosphere::GetAirDensity(State.Telemetry.Altitude);
	const double DynamicPressure = 0.5 * AirDensity * FMath::Square(State.Telemetry.Airspeed);

	// Wait until airspeed builds enough dynamic pressure for fin control
	if (DynamicPressure < 350.0)
	{
		return {};
	}

	// --- Step 1: Gravity Compensation & Dynamic-Pressure G-Limit ---
	FVector      CmdEarth = Command.AccelerationEarth;
	const double Gravity  = -UPhysicsSettings::Get()->DefaultGravityZ / 100.0;
	CmdEarth.Z            -= Gravity; // NED Z is Down, so subtract gravity to lift up

	FVector CmdBody = State.Kinematics.EarthToBody(CmdEarth);

	// Cap commanded G to what the airframe can physically generate at current Dynamic Pressure
	constexpr double MaxSafeAoARad = 0.26; // ~15 deg max AoA
	const double     MaxAeroForce  = DynamicPressure * Config.Aero.ReferenceArea * Config.Aero.LiftCoefficient *
		MaxSafeAoARad;
	const double MaxAeroAccel    = MaxAeroForce / FMath::Max(State.Control.Mass, 1.0);
	const double StructuralLimit = Config.Airframe.MaxGForce * 9.80665;

	const double EffectiveMaxAccel = FMath::Min(StructuralLimit, FMath::Max(MaxAeroAccel, 15.0));

	const double LateralMag = FMath::Sqrt(FMath::Square(CmdBody.Y) + FMath::Square(CmdBody.Z));
	if (LateralMag > EffectiveMaxAccel)
	{
		CmdBody.Y *= EffectiveMaxAccel / LateralMag;
		CmdBody.Z *= EffectiveMaxAccel / LateralMag;
	}

	const double Speed   = FMath::Max(State.Telemetry.Airspeed, 40.0);
	const double Mass    = FMath::Max(State.Control.Mass, 1.0);
	const double S       = Config.Aero.ReferenceArea;
	const double d       = Config.Aero.ReferenceLength;
	const double MaxDefl = FMath::DegreesToRadians(Config.Airframe.MaxFinDeflectionDeg);

	// --- Step 2: Pitch Channel (Siouris Ch. 5 Three-Loop Autopilot) ---
	const double ZAlpha = (DynamicPressure * S * Config.Aero.LiftCoefficient) / Mass;
	const double MAlpha = (DynamicPressure * S * d * Config.Aero.CmAlpha) / Config.Airframe.Iyy;
	const double Mq = (DynamicPressure * S * FMath::Square(d) * Config.Aero.CmQ) / (2.0 * Speed * Config.Airframe.Iyy);
	const double MDelta = (DynamicPressure * S * d * Config.Aero.CmDelta) / Config.Airframe.Iyy;

	const double PitchDeflection = SolveThreeLoopAxis(
		-CmdBody.Z, -State.Telemetry.FeltBodyAcceleration.Z, State.Kinematics.AngularVelocity.Y,
		ZAlpha, MAlpha, Mq, MDelta,
		Speed, MaxDefl, PitchIntegral, PitchActuator, DeltaTime
	);

	// --- Step 3: Yaw Channel (Siouris Ch. 5 Three-Loop Autopilot) ---
	const double YBeta = (DynamicPressure * S * Config.Aero.SideForceCoefficient) / Mass;
	const double NBeta = -(DynamicPressure * S * d * Config.Aero.CnAlphaYaw) / Config.Airframe.Izz;
	const double Nr = (DynamicPressure * S * FMath::Square(d) * Config.Aero.CnR) / (2.0 * Speed * Config.Airframe.Izz);
	const double NDelta = (DynamicPressure * S * d * Config.Aero.CnDelta) / Config.Airframe.Izz;

	const double YawDeflection = SolveThreeLoopAxis(
		CmdBody.Y, State.Telemetry.FeltBodyAcceleration.Y, State.Kinematics.AngularVelocity.Z,
		YBeta, NBeta, Nr, NDelta,
		Speed, MaxDefl, YawIntegral, YawActuator, DeltaTime
	);

	// --- Step 4: Roll Hold Channel (Keeps Wings Level) ---
	// --- Step 4: Roll Hold Channel (Realistic Soft Stabilization + Aero Micro-Roll) ---
	const double LDelta = FMath::Max((DynamicPressure * S * d * Config.Aero.ClDelta) / Config.Airframe.Ixx, 1.0);
	const double Lp = (DynamicPressure * S * FMath::Square(d) * Config.Aero.ClP) / (2.0 * Speed * Config.Airframe.Ixx);

	// Subtle, slow aerodynamic roll bias (~3-5 deg) so the airframe feels alive in airflow
	const double AeroRollBias = 0.06 * FMath::Sin(State.Telemetry.FlightTime * 1.3)
		+ 0.03 * FMath::Cos(State.Telemetry.FlightTime * 2.7);

	const double RollError = -State.Kinematics.Dcm(2, 1) + AeroRollBias;

	// Relaxed roll bandwidth (omega_roll = 4.5 rad/s -> gain ~20.0 instead of 100.0)
	constexpr double RollOmegaN = 4.5;
	constexpr double RollZeta   = 0.70;
	const double     RollAccCmd = (FMath::Square(RollOmegaN) * RollError)
		- ((2.0 * RollZeta * RollOmegaN + Lp) * State.Kinematics.AngularVelocity.X);
	const double ClampedRoll = FMath::Clamp(RollAccCmd / LDelta, -MaxDefl, MaxDefl);

	RollActuator = FMath::FInterpTo(RollActuator, ClampedRoll, DeltaTime, ServoBandwidth);

	return {RollActuator, PitchDeflection, YawDeflection};
}

double UMissileAutopilot::SolveThreeLoopAxis(double CmdAccel, double          MeasuredAccel, double   AngularRate,
                                             double NormalSlope, double       StabilityMoment, double DampingMoment,
                                             double ControlMoment, double     Airspeed,
                                             double MaxDeflectionRad, double& InOutIntegral, double& InOutActuator,
                                             double DeltaTime) const
{
	// 1. Compute Siouris Three-Loop Gains (Kr, Ka, Ki)
	const double SafeControl = FMath::Min(ControlMoment, -1.0);
	const double Kr          = (2.0 * Zeta * OmegaN + DampingMoment - (NormalSlope / Airspeed)) / SafeControl;
	const double Ka          = FMath::Max(FMath::Square(OmegaN) + StabilityMoment, 10.0)
		/ FMath::Max(NormalSlope * SafeControl * Kr, 200.0);
	const double Ki = OmegaI;

	// 2. Outer Integral Loop (with anti-windup stop when fins hit deflection limit)
	const double Error        = CmdAccel - MeasuredAccel;
	const double Proportional = Kr * (Ka * Error - AngularRate);
	const double CandidateCmd = InOutIntegral + Proportional;

	const double TrimRate     = Kr * Ka * Ki * Error;
	const bool   bUnsaturated = FMath::Abs(CandidateCmd) <= MaxDeflectionRad;
	const bool   bUnwinding   = FMath::Sign(TrimRate) != FMath::Sign(InOutIntegral);

	if (bUnsaturated || bUnwinding)
	{
		InOutIntegral = FMath::Clamp(InOutIntegral + TrimRate * DeltaTime, -MaxDeflectionRad, MaxDeflectionRad);
	}

	// 3. Siouris Control Law: delta = Kr * (Ka * (a_cmd + Ki * integral - a_meas) - rate)
	const double ClampedCmd = FMath::Clamp(InOutIntegral + Proportional, -MaxDeflectionRad, MaxDeflectionRad);
	InOutActuator           = FMath::FInterpTo(InOutActuator, ClampedCmd, DeltaTime, ServoBandwidth);
	return InOutActuator;
}
