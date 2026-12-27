#include "Physics/RigidBody6DOF.h"

void FRigidBody6DOF::Initialize(
	const FVector& InitialPosition,
	const FVector& InitialVelocity,
	const double   RollDeg,
	const double   PitchDeg,
	const double   YawDeg,
	const double   InitialMass,
	const FVector& MomentsOfInertia)
{
	Mass              = FMath::Max(InitialMass, UE_DOUBLE_SMALL_NUMBER);
	Inertia           = MomentsOfInertia;
	PreviousPosition  = InitialPosition;
	SpecificBodyForce = FVector::ZeroVector;

	Position        = InitialPosition;
	AngularVelocity = FVector::ZeroVector;

	const double HalfRoll  = FMath::DegreesToRadians(RollDeg) * 0.5;
	const double HalfPitch = FMath::DegreesToRadians(PitchDeg) * 0.5;
	const double HalfYaw   = FMath::DegreesToRadians(YawDeg) * 0.5;

	const double Cr = FMath::Cos(HalfRoll);
	const double Sr = FMath::Sin(HalfRoll);
	const double Cp = FMath::Cos(HalfPitch);
	const double Sp = FMath::Sin(HalfPitch);
	const double Cy = FMath::Cos(HalfYaw);
	const double Sy = FMath::Sin(HalfYaw);

	Orientation = FQuaternion(
		Sr * Cp * Cy - Cr * Sp * Sy,
		Cr * Sp * Cy + Sr * Cp * Sy,
		Cr * Cp * Sy - Sr * Sp * Cy,
		Cr * Cp * Cy + Sr * Sp * Sy
	);

	Dcm      = Orientation.ToDcm();
	Velocity = BodyToEarth(InitialVelocity);
}

void FRigidBody6DOF::Step(
	const FVector& NetBodyForce,
	const FVector& NetBodyMoment,
	const double   GravityAcceleration,
	const double   DeltaTime)
{
	SpecificBodyForce = NetBodyForce / Mass;

	const FVector EarthGravity(0.0, 0.0, GravityAcceleration);
	const FVector BodyAcceleration  = SpecificBodyForce + EarthToBody(EarthGravity);
	const FVector EarthAcceleration = BodyToEarth(BodyAcceleration);

	const FVector& W = AngularVelocity;

	const FVector AngularAcceleration(
		NetBodyMoment.X / Inertia.X + W.Y * W.Z * ((Inertia.Y - Inertia.Z) / Inertia.X),
		NetBodyMoment.Y / Inertia.Y + W.X * W.Z * ((Inertia.Z - Inertia.X) / Inertia.Y),
		NetBodyMoment.Z / Inertia.Z + W.X * W.Y * ((Inertia.X - Inertia.Y) / Inertia.Z)
	);

	IntegrateAttitude(AngularAcceleration, DeltaTime);
	IntegrateTranslation(EarthAcceleration, DeltaTime);
}

void FRigidBody6DOF::IntegrateAttitude(const FVector& AngularAcceleration, const double DeltaTime)
{
	AngularVelocity += AngularAcceleration * DeltaTime;

	const FVector DeltaAngle       = AngularVelocity * DeltaTime;
	const double  DeltaAngleSquare = DeltaAngle.SizeSquared();

	const double Cn = 1.0 - DeltaAngleSquare / 8.0 + FMath::Square(DeltaAngleSquare) / 384.0;
	const double Sn = 0.5 - DeltaAngleSquare / 48.0;

	const FQuaternion& Q = Orientation;

	FQuaternion NextOrientation(
		Q.X * Cn
		+ Q.Y * Sn * DeltaAngle.Z
		- Q.Z * Sn * DeltaAngle.Y
		+ Q.W * Sn * DeltaAngle.X,

		-Q.X * Sn * DeltaAngle.Z
		+ Q.Y * Cn
		+ Q.Z * Sn * DeltaAngle.X
		+ Q.W * Sn * DeltaAngle.Y,

		Q.X * Sn * DeltaAngle.Y
		- Q.Y * Sn * DeltaAngle.X
		+ Q.Z * Cn
		+ Q.W * Sn * DeltaAngle.Z,

		-Q.X * Sn * DeltaAngle.X
		- Q.Y * Sn * DeltaAngle.Y
		- Q.Z * Sn * DeltaAngle.Z
		+ Q.W * Cn
	);

	NextOrientation.Normalize();

	Orientation = NextOrientation;
	Dcm         = Orientation.ToDcm();
}

void FRigidBody6DOF::IntegrateTranslation(const FVector& EarthAcceleration, const double DeltaTime)
{
	PreviousPosition = Position;

	Velocity += EarthAcceleration * DeltaTime;
	Position += Velocity * DeltaTime;
}
