#pragma once

#include "CoreMinimal.h"
#include "Guidance/GuidanceConfigData.h"
#include "GameFramework/Actor.h"
#include "Guidance/Laws/GuidanceLaw.h"
#include "Missile/Sim/MissileAutopilot.h"
#include "MissileConfigData.h"
#include "Missile/Sim/MissilePropulsion.h"
#include "Physics/RigidBody6DOF.h"
#include "Missile.generated.h"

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
	double FlightTime = 0.0;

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

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	double CurrentThrust = 0.0;

	void Update(const FRigidBody6DOF& Kinematics);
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
	bool bMotorBurned = false;

	double TotalImpulse = 0.0;
	double BurnTime     = 0.0;
};

USTRUCT(BlueprintType)
struct FMissileState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FRigidBody6DOF Kinematics;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FMissilePropulsion Propulsion;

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

	const FMissileConfig& GetConfig() const { return Config; }
	FMissileConfig&       GetMutableConfig() { return Config; }
	const FMissileState&  GetState() const { return State; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	virtual void Tick(float DeltaTime) override;

	void ResetAndReinitialize();

	void SetTarget(AActor* Target) { TargetActor = Target; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Missile|Config")
	TObjectPtr<const UMissileConfigData> InitialConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Guidance")
	TObjectPtr<UGuidanceConfigData> GuidanceConfig;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Missile|Guidance")
	TObjectPtr<AActor> TargetActor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|Telemetry")
	double MinimumMissDistance = -1.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|Telemetry")
	double PeakLateralGForce = 0.0;

private:
	static constexpr double FixedTimeStep   = 1.0 / 100.0;
	double                  TimeAccumulator = 0.0;

	FMissileState  State;
	FMissileConfig Config;

	FMissileAutopilot Autopilot;

	FTransform InitialTransform;

	void StepSimulation(double DeltaTime);
	void UpdateGuidance(double DeltaTime);
	void UpdateAutopilot(double DeltaTime);
	void CheckProximityFuze(const FVector& PrevPosition);

	// Logging
	FString TelemetryCsvBuffer;
	double  LastLogTime = -1.0;

	void RecordTelemetrySample();
	void SaveTelemetryLog() const;
};
