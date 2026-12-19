#pragma once

#include "CoreMinimal.h"
#include "MissileConfigData.generated.h"

USTRUCT(BlueprintType)
struct FMissileAeroParams
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Force Coefficients",
		meta = (ClampMin = "0.1", ClampMax = "25.0", UIMin = "1.0", UIMax = "15.0"))
	double LiftCoefficient = 16.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Force Coefficients",
		meta = (ClampMin = "0.01", ClampMax = "2.5", UIMin = "0.1", UIMax = "1.2"))
	double DragCoefficient = 0.35;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Force Coefficients",
		meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.01", UIMax = "0.25"))
	double InducedDragFactor = 0.08;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Force Coefficients",
		meta = (ClampMin = "0.1", ClampMax = "25.0", UIMin = "1.0", UIMax = "15.0"))
	double SideForceCoefficient = 16.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Geometry",
		meta = (ForceUnits = "m²", ClampMin = "0.001", ClampMax = "2.0", UIMin = "0.004", UIMax = "0.5"))
	double ReferenceArea = 0.132;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Geometry",
		meta = (Units = "m", ClampMin = "0.03", ClampMax = "2.0", UIMin = "0.07", UIMax = "0.7"))
	double ReferenceLength = 0.41;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moments",
		meta = (ClampMin = "-20.0", ClampMax = "0.0", UIMin = "-10.0", UIMax = "-0.1"))
	double CmAlpha = -4.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moments",
		meta = (ClampMin = "0.0", ClampMax = "20.0", UIMin = "0.1", UIMax = "10.0"))
	double CnAlphaYaw = 4.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moments",
		meta = (ClampMin = "-100.0", ClampMax = "-0.01", UIMin = "-50.0", UIMax = "-1.0"))
	double CmQ = -15.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moments",
		meta = (ClampMin = "-100.0", ClampMax = "-0.01", UIMin = "-50.0", UIMax = "-1.0"))
	double CnR = -15.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moments",
		meta = (ClampMin = "-50.0", ClampMax = "-0.01", UIMin = "-15.0", UIMax = "-0.1"))
	double ClP = -2.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moments",
		meta = (ClampMin = "-5.0", ClampMax = "5.0", UIMin = "-1.0", UIMax = "1.0"))
	double ClAlphaPitch = 0.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moments",
		meta = (ClampMin = "-5.0", ClampMax = "5.0", UIMin = "-1.0", UIMax = "1.0"))
	double ClAlphaYaw = -0.45;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Control",
		meta = (ClampMin = "0.0", ClampMax = "15.0", UIMin = "0.1", UIMax = "5.0"))
	double ClDelta = 1.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Control",
		meta = (ClampMin = "-20.0", ClampMax = "20.0", UIMin = "-10.0", UIMax = "10.0"))
	double CmDelta = -5.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Control",
		meta = (ClampMin = "-20.0", ClampMax = "20.0", UIMin = "-10.0", UIMax = "10.0"))
	double CnDelta = -5.0;
};

USTRUCT(BlueprintType)
struct FMissilePropulsionParams
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mass",
		meta = (Units = "kg", ClampMin = "1.0", ClampMax = "5000.0", UIMin = "5.0", UIMax = "1500.0"))
	double DryMass = 530.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mass",
		meta = (Units = "kg", ClampMin = "0.0", ClampMax = "5000.0", UIMin = "1.0", UIMax = "1500.0"))
	double PropellantMass = 370.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Motor",
		meta = (Units = "N", ClampMin = "0.0", ClampMax = "1000000.0", UIMin = "1000.0", UIMax = "250000.0"))
	double Thrust = 120000.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Motor",
		meta = (Units = "s", ClampMin = "0.1", ClampMax = "120.0", UIMin = "1.0", UIMax = "30.0"))
	double BurnTime = 11.5;
};

USTRUCT(BlueprintType)
struct FMissileAirframeParams
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inertia",
		meta = (ClampMin = "0.05", ClampMax = "500.0", UIMin = "0.1", UIMax = "100.0"))
	double Ixx = 19.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inertia",
		meta = (ClampMin = "0.5", ClampMax = "25000.0", UIMin = "2.0", UIMax = "8000.0"))
	double Iyy = 2100.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inertia",
		meta = (ClampMin = "0.5", ClampMax = "25000.0", UIMin = "2.0", UIMax = "8000.0"))
	double Izz = 2100.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Limits", DisplayName = "Max G-Force",
		meta = (Units = "Multiplier", ClampMin = "1.0", ClampMax = "100.0", UIMin = "5.0", UIMax = "60.0"))
	double MaxGForce = 20.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Limits", DisplayName = "Structural Failure G-Force",
		meta = (Units = "Multiplier", ClampMin = "2.0", ClampMax = "150.0", UIMin = "10.0", UIMax = "80.0"))
	double StructuralFailureGForce = 25.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Limits",
		meta = (Units = "deg", ClampMin = "1.0", ClampMax = "45.0", UIMin = "5.0", UIMax = "30.0"))
	double MaxSafeAoADeg = 15.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Control",
		meta = (Units = "deg", ClampMin = "1.0", ClampMax = "40.0", UIMin = "5.0", UIMax = "30.0"))
	double MaxFinDeflectionDeg = 20.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Warhead",
		meta = (Units = "m", ClampMin = "0.5", ClampMax = "100.0", UIMin = "1.0", UIMax = "30.0"))
	double ProximityFuzeRadius = 15.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Launch",
		meta = (Units = "m/s", ClampMin = "0.0", ClampMax = "150.0", UIMin = "0.0", UIMax = "60.0"))
	double InitialLaunchSpeed = 30.0;
};

USTRUCT(BlueprintType)
struct FMissileAutopilotParams
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Three-Loop Gains",
		meta = (ClampMin = "1.0", ClampMax = "40.0", UIMin = "3.0", UIMax = "25.0"))
	double OmegaN = 12.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Three-Loop Gains",
		meta = (ClampMin = "0.2", ClampMax = "2.0", UIMin = "0.4", UIMax = "1.5"))
	double Zeta = 0.85;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Three-Loop Gains",
		meta = (ClampMin = "0.1", ClampMax = "20.0", UIMin = "0.5", UIMax = "10.0"))
	double OmegaI = 3.5;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actuator",
		meta = (ClampMin = "5.0", ClampMax = "120.0", UIMin = "10.0", UIMax = "80.0"))
	double ServoBandwidth = 35.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Thresholds",
		meta = (ForceUnits = "Pa", ClampMin = "0.0", ClampMax = "5000.0", UIMin = "50.0", UIMax = "1500.0"))
	double MinControlDynamicPressure = 350.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Thresholds",
		meta = (ForceUnits = "m/s2", ClampMin = "1.0", ClampMax = "100.0", UIMin = "5.0", UIMax = "50.0"))
	double MinAccelLimit = 15.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Roll Channel",
		meta = (ClampMin = "0.5", ClampMax = "25.0", UIMin = "1.0", UIMax = "15.0"))
	double RollOmegaN = 4.5;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Roll Channel",
		meta = (ClampMin = "0.2", ClampMax = "2.0", UIMin = "0.4", UIMax = "1.5"))
	double RollZeta = 0.70;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Roll Channel",
		meta = (ClampMin = "0.0", ClampMax = "2.0", UIMin = "0.0", UIMax = "1.0"))
	double RollPerturbationScale = 1.0;
};

USTRUCT(BlueprintType)
struct FMissileConfig
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Missile")
	FMissileAeroParams Aero;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Missile")
	FMissilePropulsionParams Propulsion;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Missile")
	FMissileAirframeParams Airframe;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Missile")
	FMissileAutopilotParams Autopilot;
};

UCLASS(BlueprintType)
class IMES_API UMissileConfigData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Missile", meta = (ShowOnlyInnerProperties))
	FMissileConfig Settings;
};
