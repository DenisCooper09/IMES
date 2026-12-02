#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GuidanceLaw.h"
#include "MissileAutopilot.h"
#include "MissileConfigData.h"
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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Missile|Config")
	TObjectPtr<const UMissileConfigData> Config;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Missile|Autopilot")
	TObjectPtr<UMissileAutopilot> Autopilot;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Missile|Guidance")
	TObjectPtr<UGuidanceLaw> GuidanceLaw;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Missile|Guidance")
	TObjectPtr<AActor> TargetActor;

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
