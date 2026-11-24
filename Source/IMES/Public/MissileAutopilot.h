#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MissileAutopilot.generated.h"

class AMissile;
struct FMissileState;
struct FGuidanceCommand;

USTRUCT(BlueprintType)
struct FControlSurfaceDeflections
{
	GENERATED_BODY()

	double Roll  = 0.0;
	double Pitch = 0.0;
	double Yaw   = 0.0;
};

/**
 * Three-loop lateral acceleration autopilot.
 */
UCLASS(Blueprintable, EditInlineNew, DefaultToInstanced)
class IMES_API UMissileAutopilot : public UObject
{
	GENERATED_BODY()

public:
	void Reset();

	FControlSurfaceDeflections ComputeDeflections(
		const AMissile&         Missile,
		const FMissileState&    State,
		const FGuidanceCommand& Command,
		double                  DeltaTime
	);

protected:
	// Closed-loop natural frequency omega_n (rad/s)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Autopilot|Siouris Ch. 5", meta = (ClampMin = "1.0"))
	double OmegaN = 14.0;

	// Closed-loop damping ratio zeta (0.90 = smooth, no overshoot)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Autopilot|Siouris Ch. 5",
		meta = (ClampMin = "0.2", ClampMax = "2.0"))
	double Zeta = 0.90;

	// Outer-loop integrator gain Ki (rad/s)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Autopilot|Siouris Ch. 5", meta = (ClampMin = "0.1"))
	double OmegaI = 4.5;

	// Fin servo actuator speed (rad/s)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Autopilot|Siouris Ch. 5", meta = (ClampMin = "5.0"))
	double ServoBandwidth = 45.0;

private:
	double SolveThreeLoopAxis(
		double  CmdAccel,
		double  MeasuredAccel,
		double  AngularRate,
		double  NormalSlope,
		double  StabilityMoment,
		double  DampingMoment,
		double  ControlMoment,
		double  Airspeed,
		double  MaxDeflectionRad,
		double& InOutIntegral,
		double& InOutActuator,
		double  DeltaTime
	) const;

	// Saved state between physics ticks
	double PitchIntegral = 0.0;
	double YawIntegral   = 0.0;

	double PitchActuator = 0.0;
	double YawActuator   = 0.0;
	double RollActuator  = 0.0;
};
