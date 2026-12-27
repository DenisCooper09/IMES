#include "Missile/Sim/MissileAutopilot.h"
#include "Missile/Missile.h"
#include "Missile/MissileConfigData.h"
#include "Environment/StandardAtmosphere.h"
#include "PhysicsEngine/PhysicsSettings.h"

void FMissileAutopilot::Reset()
{
	PitchState.Reset();
	YawState.Reset();
	RollActuator = 0.0;
}

FVector FMissileAutopilot::ComputeDeflections(
	const FMissileConfig&   Config,
	const FMissileState&    State,
	const FGuidanceCommand& Command,
	const double            DeltaTime)
{
	const double AirDensity = FStandardAtmosphere::GetAirDensity(State.Telemetry.Altitude);
	const double q          = 0.5 * AirDensity * FMath::Square(State.Telemetry.Airspeed);

	// Wait until dynamic pressure builds enough authority for fin control
	if (q < Config.Autopilot.MinControlDynamicPressure)
	{
		return FVector::ZeroVector;
	}

	const double Speed         = FMath::Max(State.Telemetry.Airspeed, 40.0);
	const double Mass          = FMath::Max(State.Kinematics.Mass, 1.0);
	const double S             = Config.Aero.GetReferenceArea();
	const double d             = Config.Aero.ReferenceLength;
	const double MaxDeflection = FMath::DegreesToRadians(Config.Airframe.MaxFinDeflectionDeg);

	// Gravity Compensation & Dynamic-Pressure G-Limit
	FVector      CmdEarth     = Command.AccelerationEarth;
	const double WorldGravity = -UPhysicsSettings::Get()->DefaultGravityZ / 100.0;
	CmdEarth.Z                -= WorldGravity; // NED Z is Down; subtract gravity to pitch up

	FVector CmdBody = State.Kinematics.EarthToBody(CmdEarth);

	constexpr double StandardGravity = 9.80665;
	const double MaxSafeAoARad = FMath::DegreesToRadians(Config.Airframe.MaxSafeAoADeg);
	const double MaxAeroForce = q * S * Config.Aero.LiftCoefficient * MaxSafeAoARad;
	const double MaxAeroAccel = MaxAeroForce / Mass;
	const double StructuralLimit = Config.Airframe.MaxGForce * StandardGravity;
	const double EffectiveMax = FMath::Min(StructuralLimit, FMath::Max(MaxAeroAccel, Config.Autopilot.MinAccelLimit));

	const double LateralMag = FMath::Sqrt(FMath::Square(CmdBody.Y) + FMath::Square(CmdBody.Z));
	if (LateralMag > EffectiveMax)
	{
		CmdBody.Y *= EffectiveMax / LateralMag;
		CmdBody.Z *= EffectiveMax / LateralMag;
	}

	// Pitch Channel
	const double PitchDeflection = SolveThreeLoopAxis(
		Config.Autopilot,
		{
			.CmdAccel        = -CmdBody.Z,
			.MeasuredAccel   = -State.Telemetry.FeltBodyAcceleration.Z,
			.AngularRate     = State.Kinematics.AngularVelocity.Y,
			.NormalSlope     = q * S * Config.Aero.LiftCoefficient / Mass,
			.StabilityMoment = q * S * d * Config.Aero.CmAlpha / Config.Airframe.Iyy,
			.DampingMoment   = q * S * FMath::Square(d) * Config.Aero.CmQ / (2.0 * Speed * Config.Airframe.Iyy),
			.ControlMoment   = q * S * d * Config.Aero.CmDelta / Config.Airframe.Iyy,
			.Airspeed        = Speed
		},
		MaxDeflection,
		PitchState,
		DeltaTime
	);

	// Yaw Channel
	const double YawDeflection = SolveThreeLoopAxis(
		Config.Autopilot,
		{
			.CmdAccel        = CmdBody.Y,
			.MeasuredAccel   = State.Telemetry.FeltBodyAcceleration.Y,
			.AngularRate     = State.Kinematics.AngularVelocity.Z,
			.NormalSlope     = q * S * Config.Aero.SideForceCoefficient / Mass,
			.StabilityMoment = -(q * S * d * Config.Aero.CnAlphaYaw) / Config.Airframe.Izz,
			.DampingMoment   = q * S * FMath::Square(d) * Config.Aero.CnR / (2.0 * Speed * Config.Airframe.Izz),
			.ControlMoment   = q * S * d * Config.Aero.CnDelta / Config.Airframe.Izz,
			.Airspeed        = Speed
		},
		MaxDeflection,
		YawState,
		DeltaTime
	);

	// Roll Hold Channel (Relaxed Stabilization + Subtle Aero Roll)
	const double RollOmegaN = Config.Autopilot.RollOmegaN;
	const double RollZeta   = Config.Autopilot.RollZeta;

	const double Time         = State.Telemetry.FlightTime;
	const double AeroRollBias = 0.06 * FMath::Sin(Time * 1.3) + 0.03 * FMath::Cos(Time * 2.7);
	const double RollError    = -State.Kinematics.Dcm(2, 1) + AeroRollBias * Config.Autopilot.RollPerturbationScale;

	const double ControlMoment = FMath::Max((q * S * d * Config.Aero.ClDelta) / Config.Airframe.Ixx, 1.0);
	const double DampingMoment = q * S * FMath::Square(d) * Config.Aero.ClP / (2.0 * Speed * Config.Airframe.Ixx);

	const double StiffnessTerm = FMath::Square(RollOmegaN) * RollError;
	const double DampingTerm   = (2.0 * RollZeta * RollOmegaN + DampingMoment) * State.Kinematics.AngularVelocity.X;
	const double RollAccCmd    = StiffnessTerm - DampingTerm;

	const double ClampedRoll = FMath::Clamp(RollAccCmd / ControlMoment, -MaxDeflection, MaxDeflection);
	RollActuator             = FMath::FInterpTo(RollActuator, ClampedRoll, DeltaTime, Config.Autopilot.ServoBandwidth);

	return FVector(RollActuator, PitchDeflection, YawDeflection);
}

double FMissileAutopilot::SolveThreeLoopAxis(
	const FMissileAutopilotParams& Params,
	const FThreeLoopAxisInput&     In,
	const double                   MaxDeflectionRad,
	FThreeLoopAxisState&           InOutState,
	const double                   DeltaTime)
{
	// Compute Three-Loop Gains (Kr, Ka, Ki)
	const double SafeControl = FMath::Min(In.ControlMoment, -1.0);
	const double DampingTerm = 2.0 * Params.Zeta * Params.OmegaN + In.DampingMoment;
	const double TurnRateLag = In.NormalSlope / In.Airspeed;
	const double Kr          = (DampingTerm - TurnRateLag) / SafeControl;

	const double MinKaNum = 0.35 * FMath::Square(Params.OmegaN);
	const double KaNum    = FMath::Max(FMath::Square(Params.OmegaN) + In.StabilityMoment, MinKaNum);
	const double KaDen    = FMath::Max(In.NormalSlope * SafeControl * Kr, 200.0);
	const double Ka       = KaNum / KaDen;

	const double Ki = Params.OmegaI;

	// Outer Integral Loop with Anti-Windup
	const double Error        = In.CmdAccel - In.MeasuredAccel;
	const double Proportional = Kr * (Ka * Error - In.AngularRate);
	const double CandidateCmd = InOutState.Integral + Proportional;

	const double TrimRate     = Kr * Ka * Ki * Error;
	const bool   bUnsaturated = FMath::Abs(CandidateCmd) <= MaxDeflectionRad;
	const bool   bUnwinding   = FMath::Sign(TrimRate) != FMath::Sign(InOutState.Integral);

	if (bUnsaturated || bUnwinding)
	{
		const double NextIntegral = InOutState.Integral + TrimRate * DeltaTime;
		InOutState.Integral       = FMath::Clamp(NextIntegral, -MaxDeflectionRad, MaxDeflectionRad);
	}

	// Control Law & Servo Lag
	const double ClampedCmd = FMath::Clamp(InOutState.Integral + Proportional, -MaxDeflectionRad, MaxDeflectionRad);
	InOutState.Actuator     = FMath::FInterpTo(InOutState.Actuator, ClampedCmd, DeltaTime, Params.ServoBandwidth);
	return InOutState.Actuator;
}
