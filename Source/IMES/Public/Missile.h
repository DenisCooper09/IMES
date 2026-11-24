#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GuidanceLaw.h"
#include "MissileAutopilot.h"
#include "Missile.generated.h"

struct FAttitude
{
	double Roll;
	double Pitch;
	double Yaw;
};

USTRUCT(BlueprintType)
struct FMissileState
{
	GENERATED_BODY()

	FVector Position             = FVector::ZeroVector;
	FVector Velocity             = FVector::ZeroVector;
	FVector BodyVelocity         = FVector::ZeroVector;
	FVector FeltBodyAcceleration = FVector::ZeroVector;

	FGuidanceCommand GuidanceCommand;

	double LateralGForce = 0.0;
	double TotalGForce   = 0.0;

	double Mass    = 0.0;
	bool   bBurned = false;

	double Altitude      = 0.0;
	double Airspeed      = 0.0;
	double AngleOfAttack = 0.0;

	double Roll  = 0.0;
	double Pitch = 0.0;
	double Yaw   = 0.0;

	double RollRate  = 0.0;
	double PitchRate = 0.0;
	double YawRate   = 0.0;

	double DeltaRoll  = 0.0;
	double DeltaPitch = 0.0;
	double DeltaYaw   = 0.0;

	double QuatA = 0.0;
	double QuatB = 0.0;
	double QuatC = 0.0;
	double QuatD = 1.0;

	double Dcm[3][3]
	{
		1.0, 0.0, 0.0,
		0.0, 1.0, 0.0,
		0.0, 0.0, 1.0
	};

	FVector BodyToEarth(const FVector& Body) const;
	FVector EarthToBody(const FVector& Earth) const;
};

UCLASS()
class IMES_API AMissile : public AActor
{
	GENERATED_BODY()

public:
	AMissile();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Aerodynamics")
	double LiftCoefficient = 4.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Aerodynamics")
	double DragCoefficient = 0.35;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Aerodynamics")
	double SideForceCoefficient = 4.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Aerodynamics",
		meta = (DisplayName = "Reference Area (m²)"))
	double ReferenceArea = 0.132;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Aerodynamics",
		meta = (Units = "m", ClampMin = "0.01"))
	double ReferenceLength = 0.41;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Limits", meta = (Units = "g", ClampMin = "1.0"))
	double MaxGForce = 20.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Limits", meta = (Units = "g", ClampMin = "1.0"))
	double StructuralFailureGForce = 25.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Inertia", meta = (ClampMin = "0.1"))
	double Ixx = 19.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Inertia", meta = (ClampMin = "0.1"))
	double Iyy = 2100.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Inertia", meta = (ClampMin = "0.1"))
	double Izz = 2100.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Moments")
	double CmAlpha = -2.5; // Negative = nose pitches into wind (stable)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Moments")
	double CnAlphaYaw = 2.5; // Positive = nose yaws into sideslip (stable)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Moments")
	double CmQ = -15.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Moments")
	double CnR = -15.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Moments")
	double ClP = -2.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Moments")
	double ClAlphaPitch = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Moments")
	double ClAlphaYaw = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Control")
	double ClDelta = 1.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Control")
	double CmDelta = -3.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Control")
	double CnDelta = -3.0;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Missile|Guidance")
	TObjectPtr<UGuidanceLaw> GuidanceLaw;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Missile|Autopilot")
	TObjectPtr<UMissileAutopilot> Autopilot;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Missile|Guidance")
	TObjectPtr<AActor> TargetActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Guidance", meta = (Units = "deg", ClampMin = "1.0"))
	double MaxFinDeflectionDeg = 20.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Warhead", meta = (Units = "m", ClampMin = "0.5"))
	double ProximityFuzeRadius = 15.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Propulsion",
		meta = (Units = "kg", ClampMin = "1.0"))
	double DryMass = 530.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Propulsion",
		meta = (Units = "kg", ClampMin = "0.0"))
	double PropellantMass = 370.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Propulsion", meta = (Units = "N"))
	double Thrust = 120000.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Propulsion", meta = (Units = "s", ClampMin = "0.0"))
	double BurnTime = 11.5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Launch", meta = (Units = "m/s"))
	double InitialLaunchSpeed = 30.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|Telemetry")
	double MinimumMissDistance = -1.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|Telemetry")
	double PeakLateralGForce = 0.0;

private:
	static constexpr double FixedTimeStep   = 1.0 / 100.0;
	double                  TimeAccumulator = 0.0;

	FMissileState State;

	void Initialize6DOF(const double RollDeg, const double PitchDeg, const double YawDeg);
	void Step6DOF(double DeltaTime);

	void    UpdateGuidance(double DeltaTime);
	void    UpdateAutopilot(double DeltaTime);
	void    ComputeForcesAndMoments(FVector& OutEarthAcceleration, FAttitude& OutAngularAcceleration);
	void    IntegrateAttitude(const FAttitude& AngularAcceleration, double DeltaTime);
	FVector IntegrateTranslation(const FVector& EarthAcceleration, double DeltaTime);
	void    UpdatePropulsion(double DeltaTime);
	void    CheckProximityFuze(const FVector& PrevPosition);
};
