#pragma once

#include "CoreMinimal.h"
#include "Math.h"
#include "RigidBody6DOF.generated.h"

USTRUCT(BlueprintType)
struct FRigidBody6DOF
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

	FVector PreviousPosition  = FVector::ZeroVector;
	FVector SpecificBodyForce = FVector::ZeroVector;

	double  Mass    = 1.0;
	FVector Inertia = FVector(1.0, 1.0, 1.0);

	void Initialize(
		const FVector& InitialPosition,
		const FVector& InitialVelocity,
		double         RollDeg,
		double         PitchDeg,
		double         YawDeg,
		double         InitialMass,
		const FVector& MomentsOfInertia);

	void Step(
		const FVector& NetBodyForce,
		const FVector& NetBodyMoment,
		double         GravityAcceleration,
		double         DeltaTime);

	FVector BodyToEarth(const FVector& Body) const { return Dcm * Body; }
	FVector EarthToBody(const FVector& Earth) const { return Dcm.GetTransposed() * Earth; }

private:
	void IntegrateAttitude(const FVector& AngularAcceleration, double DeltaTime);
	void IntegrateTranslation(const FVector& EarthAcceleration, double DeltaTime);
};
