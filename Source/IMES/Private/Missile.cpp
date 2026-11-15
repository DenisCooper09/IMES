#include "Missile.h"

#include "StandardAtmosphere.h"
#include "PhysicsEngine/PhysicsSettings.h"

AMissile::AMissile()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AMissile::BeginPlay()
{
	Super::BeginPlay();

	const FVector StartLocationMeters = GetActorLocation() / 100.0;
	State.Position = FVector(StartLocationMeters.X, StartLocationMeters.Y, StartLocationMeters.Z);
	State.Altitude = -State.Position.Z;

	const FRotator StartRotation = GetActorRotation();
	Initialize6DOF(InitialLaunchSpeed, StartRotation.Roll, StartRotation.Pitch, StartRotation.Yaw);
}

void AMissile::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	TimeAccumulator += FMath::Min(static_cast<double>(DeltaTime), 0.1);

	while (TimeAccumulator >= FixedTimeStep)
	{
		Step6DOF(FixedTimeStep);
		TimeAccumulator -= FixedTimeStep;
	}

	const FVector UnrealLocation(
		State.Position.X * 100.0,
		State.Position.Y * 100.0,
		-State.Position.Z * 100.0
	);

	const FRotator UnrealRotation(
		FMath::RadiansToDegrees(State.Pitch),
		FMath::RadiansToDegrees(State.Yaw),
		FMath::RadiansToDegrees(State.Roll)
	);

	SetActorLocationAndRotation(UnrealLocation, UnrealRotation);
}

void AMissile::Initialize6DOF(const double InitialSpeed, const double RollDeg, const double PitchDeg,
                              const double YawDeg)
{
	State.Roll = FMath::DegreesToRadians(RollDeg);
	State.Pitch = FMath::DegreesToRadians(PitchDeg);
	State.Yaw = FMath::DegreesToRadians(YawDeg);

	const double HalfRoll = State.Roll * 0.5;
	const double HalfPitch = State.Pitch * 0.5;
	const double HalfYaw = State.Yaw * 0.5;

	const double Cr = FMath::Cos(HalfRoll);
	const double Sr = FMath::Sin(HalfRoll);
	const double Cp = FMath::Cos(HalfPitch);
	const double Sp = FMath::Sin(HalfPitch);
	const double Cy = FMath::Cos(HalfYaw);
	const double Sy = FMath::Sin(HalfYaw);

	State.QuatA = Sr * Cp * Cy - Cr * Sp * Sy;
	State.QuatB = Cr * Sp * Cy + Sr * Cp * Sy;
	State.QuatC = Cr * Cp * Sy - Sr * Sp * Cy;
	State.QuatD = Cr * Cp * Cy + Sr * Sp * Sy;

	const double Aa = State.QuatA * State.QuatA, Bb = State.QuatB * State.QuatB;
	const double Cc = State.QuatC * State.QuatC, Dd = State.QuatD * State.QuatD;
	const double Ab = State.QuatA * State.QuatB, Ac = State.QuatA * State.QuatC, Ad = State.QuatA * State.QuatD;
	const double Bc = State.QuatB * State.QuatC, Bd = State.QuatB * State.QuatD, Cd = State.QuatC * State.QuatD;

	State.Dcm[0][0] = Aa - Bb - Cc + Dd;
	State.Dcm[0][1] = 2.0 * (Ab - Cd);
	State.Dcm[0][2] = 2.0 * (Ac + Bd);

	State.Dcm[1][0] = 2.0 * (Ab + Cd);
	State.Dcm[1][1] = -Aa + Bb - Cc + Dd;
	State.Dcm[1][2] = 2.0 * (Bc - Ad);

	State.Dcm[2][0] = 2.0 * (Ac - Bd);
	State.Dcm[2][1] = 2.0 * (Bc + Ad);
	State.Dcm[2][2] = -Aa - Bb + Cc + Dd;

	State.Airspeed = InitialSpeed;
	State.AngleOfAttack = 0.0;
	State.BodyVelocity = FVector(InitialSpeed, 0.0, 0.0);

	State.Velocity = FVector(
		State.Dcm[0][0] * State.BodyVelocity.X + State.Dcm[0][1] * State.BodyVelocity.Y + State.Dcm[0][2] * State.
		BodyVelocity.Z,
		State.Dcm[1][0] * State.BodyVelocity.X + State.Dcm[1][1] * State.BodyVelocity.Y + State.Dcm[1][2] * State.
		BodyVelocity.Z,
		State.Dcm[2][0] * State.BodyVelocity.X + State.Dcm[2][1] * State.BodyVelocity.Y + State.Dcm[2][2] * State.
		BodyVelocity.Z
	);
}

void AMissile::Step6DOF(const double SimulationTime)
{
	const double GravityAcceleration = -UPhysicsSettings::Get()->DefaultGravityZ / 100.0;

	const double DynamicPressure = 0.5 * FStandardAtmosphere::GetAirDensity(State.Altitude) * FMath::Square(
		State.Airspeed);

	const double Lift = LiftCoefficient * DynamicPressure * WingArea;
	const double Drag = DragCoefficient * DynamicPressure * WingArea;

	const double LiftAcceleration = Lift / Mass;
	const double DragAcceleration = Drag / Mass;
	const double ThrustAcceleration = Thrust / Mass;

	const FVector BodyAcceleration = FVector(
		ThrustAcceleration
		+ LiftAcceleration * FMath::Sin(State.AngleOfAttack)
		- DragAcceleration * FMath::Cos(State.AngleOfAttack)
		+ State.Dcm[2][0] * GravityAcceleration,

		State.Dcm[2][1] * GravityAcceleration,

		-LiftAcceleration * FMath::Cos(State.AngleOfAttack)
		- DragAcceleration * FMath::Sin(State.AngleOfAttack)
		+ State.Dcm[2][2] * GravityAcceleration
	);

	const FVector EarthAcceleration = FVector(
		State.Dcm[0][0] * BodyAcceleration.X + State.Dcm[0][1] * BodyAcceleration.Y + State.Dcm[0][2] * BodyAcceleration
		.Z,
		State.Dcm[1][0] * BodyAcceleration.X + State.Dcm[1][1] * BodyAcceleration.Y + State.Dcm[1][2] * BodyAcceleration
		.Z,
		State.Dcm[2][0] * BodyAcceleration.X + State.Dcm[2][1] * BodyAcceleration.Y + State.Dcm[2][2] * BodyAcceleration
		.Z
	);

	const double PitchDelta = State.PitchRate * SimulationTime;
	const double RollDelta = State.RollRate * SimulationTime;
	const double YawDelta = State.YawRate * SimulationTime;

	const double DeltaAngleSquare = FMath::Square(PitchDelta) + FMath::Square(RollDelta) + FMath::Square(YawDelta);

	const double Cn = 1.0 - DeltaAngleSquare / 8.0 + FMath::Square(DeltaAngleSquare) / 384.0;
	const double Sn = 0.5 - DeltaAngleSquare / 48.0;

	const double QuatA =
		State.QuatA * Cn
		+ State.QuatB * Sn * YawDelta
		- State.QuatC * Sn * PitchDelta
		+ State.QuatD * Sn * RollDelta;

	const double QuatB =
		-State.QuatA * Sn * YawDelta
		+ State.QuatB * Cn
		+ State.QuatC * Sn * RollDelta
		+ State.QuatD * Sn * PitchDelta;

	const double QuatC =
		State.QuatA * Sn * PitchDelta
		- State.QuatB * Sn * RollDelta
		+ State.QuatC * Cn
		+ State.QuatD * Sn * YawDelta;

	const double QuatD =
		-State.QuatA * Sn * RollDelta
		- State.QuatB * Sn * PitchDelta
		- State.QuatC * Sn * YawDelta
		+ State.QuatD * Cn;

	const double QuatNorm = FMath::Sqrt(
		FMath::Square(QuatA) + FMath::Square(QuatB) + FMath::Square(QuatC) + FMath::Square(QuatD));

	if (QuatNorm > UE_DOUBLE_SMALL_NUMBER)
	{
		State.QuatA = QuatA / QuatNorm;
		State.QuatB = QuatB / QuatNorm;
		State.QuatC = QuatC / QuatNorm;
		State.QuatD = QuatD / QuatNorm;
	}

	const double Aa = State.QuatA * State.QuatA, Bb = State.QuatB * State.QuatB;
	const double Cc = State.QuatC * State.QuatC, Dd = State.QuatD * State.QuatD;
	const double Ab = State.QuatA * State.QuatB, Ac = State.QuatA * State.QuatC, Ad = State.QuatA * State.QuatD;
	const double Bc = State.QuatB * State.QuatC, Bd = State.QuatB * State.QuatD, Cd = State.QuatC * State.QuatD;

	State.Dcm[0][0] = Aa - Bb - Cc + Dd;
	State.Dcm[0][1] = 2.0 * (Ab - Cd);
	State.Dcm[0][2] = 2.0 * (Ac + Bd);

	State.Dcm[1][0] = 2.0 * (Ab + Cd);
	State.Dcm[1][1] = -Aa + Bb - Cc + Dd;
	State.Dcm[1][2] = 2.0 * (Bc - Ad);

	State.Dcm[2][0] = 2.0 * (Ac - Bd);
	State.Dcm[2][1] = 2.0 * (Bc + Ad);
	State.Dcm[2][2] = -Aa - Bb + Cc + Dd;

	State.Velocity += EarthAcceleration * SimulationTime;
	State.Position += State.Velocity * SimulationTime;
	State.Altitude = -State.Position.Z;

	State.BodyVelocity = FVector(
		State.Dcm[0][0] * State.Velocity.X + State.Dcm[1][0] * State.Velocity.Y + State.Dcm[2][0] * State.Velocity.Z,
		State.Dcm[0][1] * State.Velocity.X + State.Dcm[1][1] * State.Velocity.Y + State.Dcm[2][1] * State.Velocity.Z,
		State.Dcm[0][2] * State.Velocity.X + State.Dcm[1][2] * State.Velocity.Y + State.Dcm[2][2] * State.Velocity.Z
	);

	State.Airspeed = State.BodyVelocity.Size();
	State.AngleOfAttack = State.Airspeed > UE_DOUBLE_SMALL_NUMBER
		                      ? FMath::Atan2(State.BodyVelocity.Z, State.BodyVelocity.X)
		                      : 0.0;

	State.Roll = FMath::Atan2(State.Dcm[2][1], State.Dcm[2][2]);
	State.Pitch = FMath::Asin(-FMath::Clamp(State.Dcm[2][0], -1.0, 1.0));
	State.Yaw = FMath::Atan2(State.Dcm[1][0], State.Dcm[0][0]);
}
