#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GuidanceLaw.h"
#include "MissileAutopilot.h"
#include "MissileMath.h"
#include "Missile.generated.h"

struct FAttitude
{
	double Roll;
	double Pitch;
	double Yaw;
};

USTRUCT(BlueprintType)
struct FMissileKinematics
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FVector Position = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FVector Velocity = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FVector AngularVelocity = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FQuaternion Orientation;

	FMatrix3X3 Dcm;

	FVector BodyToEarth(const FVector& Body) const;
	FVector EarthToBody(const FVector& Earth) const;
};

USTRUCT(BlueprintType)
struct FMissileTelemetry
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FVector BodyVelocity = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FVector FeltBodyAcceleration = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FVector EulerAnglesRad = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	double Altitude = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	double Airspeed = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	double AngleOfAttack = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	double SideslipAngle = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	double LateralGForce = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	double TotalGForce = 0.0;
};

USTRUCT(BlueprintType)
struct FMissileControlState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FGuidanceCommand GuidanceCommand;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FVector FinDeflections = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	double Mass = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool bMotorBurned = false;
};

USTRUCT(BlueprintType)
struct FMissileState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FMissileKinematics Kinematics;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FMissileTelemetry Telemetry;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FMissileControlState Control;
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
	void    ComputeForcesAndMoments(FVector& OutEarthAcceleration, FVector& OutAngularAcceleration);
	void    IntegrateAttitude(const FVector& AngularAcceleration, double DeltaTime);
	FVector IntegrateTranslation(const FVector& EarthAcceleration, double DeltaTime);
	void    UpdatePropulsion(double DeltaTime);
	void    CheckProximityFuze(const FVector& PrevPosition);
};
