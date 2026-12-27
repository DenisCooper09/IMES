#include "Missile/Sim/MissileAerodynamics6DOF.h"
#include "Missile/Missile.h"
#include "Missile/MissileConfigData.h"
#include "Environment/StandardAtmosphere.h"

void FMissileAerodynamics6DOF::ComputeForcesAndMoments(
	const FMissileConfig& Config,
	const FMissileState&  State,
	FVector&              OutNetBodyForce,
	FVector&              OutNetBodyMoment)
{
	const double AirDensity = FStandardAtmosphere::GetAirDensity(State.Telemetry.Altitude);
	const double q          = 0.5 * AirDensity * FMath::Square(State.Telemetry.Airspeed);
	const double S          = Config.Aero.GetReferenceArea();
	const double d          = Config.Aero.ReferenceLength;

	const double Alpha = State.Telemetry.AngleOfAttack;
	const double Beta  = State.Telemetry.SideslipAngle;

	// Force Coefficients & Induced Drag Polar
	const double EffectiveCl = Config.Aero.LiftCoefficient * Alpha;
	const double EffectiveCy = Config.Aero.SideForceCoefficient * Beta;

	const double TotalLiftSq = FMath::Square(EffectiveCl) + FMath::Square(EffectiveCy);
	const double InducedDrag = Config.Aero.InducedDragFactor * TotalLiftSq;
	const double TotalCd     = Config.Aero.DragCoefficient + InducedDrag;

	// Wind-to-Body Linear Forces & Propulsion
	const double Lift      = EffectiveCl * q * S;
	const double Drag      = TotalCd * q * S;
	const double SideForce = EffectiveCy * q * S;
	const double Thrust    = State.Control.bMotorBurned ? 0.0 : Config.Propulsion.Thrust;

	const FVector    WindForce  = FVector(-Drag, -SideForce, -Lift);
	const FMatrix3X3 WindToBody = FMatrix3X3::WindToBody(Alpha, Beta);

	OutNetBodyForce = WindToBody * WindForce + FVector(Thrust, 0.0, 0.0);

	// Rotational Moment Coefficients (Stability, Control & Damping)
	const double SafeAirspeed = FMath::Max(State.Telemetry.Airspeed, 1.0);
	const double RateScale    = d / (2.0 * SafeAirspeed);

	const FVector& FinDeflection = State.Control.FinDeflections;
	const FVector& Omega         = State.Kinematics.AngularVelocity;

	const double TotalCl =
		Config.Aero.ClAlphaPitch * Alpha
		+ Config.Aero.ClAlphaYaw * Beta
		+ Config.Aero.ClDelta * FinDeflection.X
		+ Config.Aero.ClP * Omega.X * RateScale;

	const double TotalCm =
		Config.Aero.CmAlpha * Alpha
		+ Config.Aero.CmDelta * FinDeflection.Y
		+ Config.Aero.CmQ * Omega.Y * RateScale;

	const double TotalCn =
		Config.Aero.CnAlphaYaw * Beta
		+ Config.Aero.CnDelta * FinDeflection.Z
		+ Config.Aero.CnR * Omega.Z * RateScale;

	const double MomentFactor = q * S * d;
	OutNetBodyMoment          = FVector(TotalCl, TotalCm, TotalCn) * MomentFactor;
}
