#pragma once

#include "CoreMinimal.h"
#include "MissileConfigData.generated.h"

USTRUCT(BlueprintType)
struct FMissileAeroParams
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Force Coefficients")
	double LiftCoefficient = 4.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Force Coefficients")
	double DragCoefficient = 0.35;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Force Coefficients")
	double SideForceCoefficient = 4.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Geometry", meta = (DisplayName = "Reference Area (m²)"))
	double ReferenceArea = 0.132;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Geometry", meta = (Units = "m", ClampMin = "0.01"))
	double ReferenceLength = 0.41;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moments")
	double CmAlpha = -2.5;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moments")
	double CnAlphaYaw = 2.5;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moments")
	double CmQ = -15.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moments")
	double CnR = -15.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moments")
	double ClP = -2.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moments")
	double ClAlphaPitch = 0.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moments")
	double ClAlphaYaw = 0.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Control")
	double ClDelta = 1.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Control")
	double CmDelta = -3.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Control")
	double CnDelta = -3.0;
};

USTRUCT(BlueprintType)
struct FMissilePropulsionParams
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mass", meta = (Units = "kg", ClampMin = "1.0"))
	double DryMass = 530.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mass", meta = (Units = "kg", ClampMin = "0.0"))
	double PropellantMass = 370.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Motor", meta = (Units = "N"))
	double Thrust = 120000.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Motor", meta = (Units = "s", ClampMin = "0.0"))
	double BurnTime = 11.5;
};

USTRUCT(BlueprintType)
struct FMissileAirframeParams
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inertia", meta = (ClampMin = "0.1"))
	double Ixx = 19.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inertia", meta = (ClampMin = "0.1"))
	double Iyy = 2100.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inertia", meta = (ClampMin = "0.1"))
	double Izz = 2100.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Limits", meta = (Units = "g", ClampMin = "1.0"))
	double MaxGForce = 20.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Limits", meta = (Units = "g", ClampMin = "1.0"))
	double StructuralFailureGForce = 25.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Control", meta = (Units = "deg", ClampMin = "1.0"))
	double MaxFinDeflectionDeg = 20.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Warhead", meta = (Units = "m", ClampMin = "0.5"))
	double ProximityFuzeRadius = 15.0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Launch", meta = (Units = "m/s"))
	double InitialLaunchSpeed = 30.0;
};

UCLASS(BlueprintType)
class IMES_API UMissileConfigData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Missile")
	FMissileAeroParams Aero;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Missile")
	FMissilePropulsionParams Propulsion;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Missile")
	FMissileAirframeParams Airframe;
};
