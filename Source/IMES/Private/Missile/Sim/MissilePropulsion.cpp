#include "Missile/Sim/MissilePropulsion.h"
#include "Missile/Missile.h"
#include "Missile/MissileConfigData.h"

void FMissilePropulsion::Initialize(const FMissilePropulsionParams& Params)
{
	TotalImpulse = 0.0;
	BurnTime     = 0.0;

	if (const FRichCurve* Curve = Params.ThrustCurve.GetRichCurveConst(); Curve && Curve->Keys.Num() > 1)
	{
		const TArray<FRichCurveKey>& Keys = Curve->Keys;

		BurnTime = Keys.Last().Time;

		for (int32 i = 0; i < Keys.Num() - 1; ++i)
		{
			const double DeltaTime    = Keys[i + 1].Time - Keys[i].Time;
			const double AverageScale = 0.5 * (Keys[i].Value + Keys[i + 1].Value);
			TotalImpulse              += AverageScale * Params.Thrust * DeltaTime;
		}
	}
}

void FMissilePropulsion::Step(
	const FMissilePropulsionParams& Params,
	FMissileState&                  State,
	const double                    DeltaTime) const
{
	if (State.Control.bMotorBurned)
	{
		State.Telemetry.CurrentThrust = 0.0;
		return;
	}

	const double T = State.Telemetry.FlightTime;
	if (T >= BurnTime || TotalImpulse <= UE_DOUBLE_SMALL_NUMBER)
	{
		State.Kinematics.Mass         = Params.DryMass;
		State.Telemetry.CurrentThrust = 0.0;
		State.Control.bMotorBurned    = true;
		return;
	}

	const FRichCurve* Curve = Params.ThrustCurve.GetRichCurveConst();
	const double      Scale = Curve ? FMath::Clamp<double>(Curve->Eval(T), 0.0, 1.0) : 0.0;

	State.Telemetry.CurrentThrust = Params.Thrust * Scale;

	const double MassFlowRate = Params.PropellantMass * (State.Telemetry.CurrentThrust / TotalImpulse);
	State.Kinematics.Mass     = FMath::Max(Params.DryMass, State.Kinematics.Mass - MassFlowRate * DeltaTime);
}
