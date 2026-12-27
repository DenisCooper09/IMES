#pragma once

#include "CoreMinimal.h"

struct FMissileConfig;
struct FMissileState;
struct FMissileAutopilotParams;
struct FGuidanceCommand;

struct FThreeLoopAxisInput
{
	double CmdAccel        = 0.0;
	double MeasuredAccel   = 0.0;
	double AngularRate     = 0.0;
	double NormalSlope     = 0.0;
	double StabilityMoment = 0.0;
	double DampingMoment   = 0.0;
	double ControlMoment   = 0.0;
	double Airspeed        = 0.0;
};

struct FThreeLoopAxisState
{
	double Integral = 0.0;
	double Actuator = 0.0;

	void Reset()
	{
		Integral = 0.0;
		Actuator = 0.0;
	}
};

/**
 * Three-loop lateral acceleration autopilot.
 */
class IMES_API FMissileAutopilot
{
public:
	void Reset();

	FVector ComputeDeflections(
		const FMissileConfig&   Config,
		const FMissileState&    State,
		const FGuidanceCommand& Command,
		double                  DeltaTime
	);

private:
	static double SolveThreeLoopAxis(
		const FMissileAutopilotParams& Params,
		const FThreeLoopAxisInput&     In,
		double                         MaxDeflectionRad,
		FThreeLoopAxisState&           InOutState,
		double                         DeltaTime
	);

	FThreeLoopAxisState PitchState;
	FThreeLoopAxisState YawState;
	double              RollActuator = 0.0;
};
