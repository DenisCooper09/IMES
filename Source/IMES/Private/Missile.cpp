#include "Missile.h"

#include "GuidanceLaw.h"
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
	State.Position                    = FVector(StartLocationMeters.X, StartLocationMeters.Y, StartLocationMeters.Z);
	State.Altitude                    = -State.Position.Z;

	const FRotator StartRotation = GetActorRotation();
	Initialize6DOF(StartRotation.Roll, StartRotation.Pitch, StartRotation.Yaw);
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

void AMissile::Initialize6DOF(const double RollDeg, const double PitchDeg, const double YawDeg)
{
	State.Mass    = DryMass + PropellantMass;
	State.bBurned = PropellantMass <= 0.0 || BurnTime <= 0.0;

	State.Roll  = FMath::DegreesToRadians(RollDeg);
	State.Pitch = FMath::DegreesToRadians(PitchDeg);
	State.Yaw   = FMath::DegreesToRadians(YawDeg);

	const double HalfRoll  = State.Roll * 0.5;
	const double HalfPitch = State.Pitch * 0.5;
	const double HalfYaw   = State.Yaw * 0.5;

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

	State.Airspeed      = InitialLaunchSpeed;
	State.AngleOfAttack = 0.0;
	State.BodyVelocity  = FVector(InitialLaunchSpeed, 0.0, 0.0);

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
	if (GuidanceLaw && TargetActor)
	{
		const FVector TargetUnrealPos = TargetActor->GetActorLocation() / 100.0;
		const FVector TargetPosition  = FVector(TargetUnrealPos.X, TargetUnrealPos.Y, -TargetUnrealPos.Z);

		const double DistanceToTarget = FVector::Dist(State.Position, TargetPosition);
		if (MinimumMissDistance < 0.0 || DistanceToTarget < MinimumMissDistance)
		{
			MinimumMissDistance = DistanceToTarget;
		}

		if (DistanceToTarget <= ProximityFuzeRadius)
		{
			const FString HitMsg = FString::Printf(
				TEXT("TARGET INTERCEPTED! Miss Distance: %.2f m | Peak Lateral G: %.1f G"),
				MinimumMissDistance, State.LateralGForce
			);

			UE_LOG(LogTemp, Warning, TEXT("%s"), *HitMsg);

			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Green, HitMsg);
			}

			return;
		}

		const FVector TargetUnrealVel = TargetActor->GetVelocity() / 100.0;
		const FVector TargetVelocity  = FVector(TargetUnrealVel.X, TargetUnrealVel.Y, -TargetUnrealVel.Z);

		const double MaxDeflectionRad = FMath::DegreesToRadians(MaxFinDeflectionDeg);

		const auto [DeltaRoll, DeltaPitch, DeltaYaw] = GuidanceLaw->ComputeGuidance(
			State,
			TargetPosition,
			TargetVelocity,
			MaxDeflectionRad,
			SimulationTime
		);

		State.DeltaRoll  = DeltaRoll;
		State.DeltaPitch = DeltaPitch;
		State.DeltaYaw   = DeltaYaw;
	}
	else
	{
		State.DeltaRoll  = 0.0;
		State.DeltaPitch = 0.0;
		State.DeltaYaw   = 0.0;
	}

	const double GravityAcceleration = -UPhysicsSettings::Get()->DefaultGravityZ / 100.0;

	const double DynamicPressure = 0.5 * FStandardAtmosphere::GetAirDensity(State.Altitude) * FMath::Square(
		State.Airspeed);

	double AlphaPitch = 0.0;
	double AlphaYaw   = 0.0;
	if (FMath::Abs(State.BodyVelocity.X) > UE_DOUBLE_SMALL_NUMBER)
	{
		AlphaPitch = FMath::Atan2(State.BodyVelocity.Z, State.BodyVelocity.X);
		AlphaYaw   = FMath::Atan2(State.BodyVelocity.Y, State.BodyVelocity.X);
	}

	const double EffectiveCl = LiftCoefficient * AlphaPitch;
	const double EffectiveCy = SideForceCoefficient * AlphaYaw;

	const double Lift      = EffectiveCl * DynamicPressure * ReferenceArea;
	const double Drag      = DragCoefficient * DynamicPressure * ReferenceArea;
	const double SideForce = EffectiveCy * DynamicPressure * ReferenceArea;

	const double LiftAcceleration      = Lift / State.Mass;
	const double DragAcceleration      = Drag / State.Mass;
	const double SideForceAcceleration = SideForce / State.Mass;
	const double ThrustAcceleration    = (State.bBurned ? 0.0 : Thrust) / State.Mass;

	const FVector FeltBodyAccel(
		ThrustAcceleration
		+ LiftAcceleration * FMath::Sin(AlphaPitch)
		- DragAcceleration * FMath::Cos(AlphaPitch) * FMath::Cos(AlphaYaw),

		-SideForceAcceleration
		- DragAcceleration * FMath::Sin(AlphaYaw),

		-LiftAcceleration * FMath::Cos(AlphaPitch)
		- DragAcceleration * FMath::Sin(AlphaPitch)
	);

	constexpr double StandardGravity = 9.80665;
	State.LateralGForce              = FMath::Sqrt(FMath::Square(FeltBodyAccel.Y) + FMath::Square(FeltBodyAccel.Z)) /
		StandardGravity;
	State.TotalGForce = FeltBodyAccel.Size() / StandardGravity;

	if (State.LateralGForce > MaxGForce && State.LateralGForce > UE_DOUBLE_SMALL_NUMBER)
	{
		const double LimitScale = MaxGForce / State.LateralGForce;
		State.DeltaPitch        *= LimitScale;
		State.DeltaYaw          *= LimitScale;
	}

	const FVector BodyAcceleration = FeltBodyAccel + FVector(
		State.Dcm[2][0] * GravityAcceleration,
		State.Dcm[2][1] * GravityAcceleration,
		State.Dcm[2][2] * GravityAcceleration
	);

	const FVector EarthAcceleration = FVector(
		State.Dcm[0][0] * BodyAcceleration.X + State.Dcm[0][1] * BodyAcceleration.Y + State.Dcm[0][2] * BodyAcceleration
		.Z,
		State.Dcm[1][0] * BodyAcceleration.X + State.Dcm[1][1] * BodyAcceleration.Y + State.Dcm[1][2] * BodyAcceleration
		.Z,
		State.Dcm[2][0] * BodyAcceleration.X + State.Dcm[2][1] * BodyAcceleration.Y + State.Dcm[2][2] * BodyAcceleration
		.Z
	);

	const double SafeAirspeed = FMath::Max(State.Airspeed, 1.0);
	const double RateScale    = ReferenceLength / (2.0 * SafeAirspeed);

	const double TotalCl = (ClAlphaPitch * AlphaPitch) + (ClAlphaYaw * AlphaYaw) + (ClDelta * State.DeltaRoll) + (ClP *
		State.RollRate * RateScale);
	const double TotalCm = (CmAlpha * AlphaPitch) + (CmDelta * State.DeltaPitch) + (CmQ * State.PitchRate * RateScale);
	const double TotalCn = (CnAlphaYaw * AlphaYaw) + (CnDelta * State.DeltaYaw) + (CnR * State.YawRate * RateScale);

	const double MomentFactor = DynamicPressure * ReferenceArea * ReferenceLength;

	const double RollAcceleration = (MomentFactor / Ixx) * TotalCl + State.PitchRate * State.YawRate * ((Iyy - Izz) /
		Ixx);
	const double PitchAcceleration = (MomentFactor / Iyy) * TotalCm + State.RollRate * State.YawRate * ((Izz - Ixx) /
		Iyy);
	const double YawAcceleration = (MomentFactor / Izz) * TotalCn + State.RollRate * State.PitchRate * ((Ixx - Iyy) /
		Izz);

	State.RollRate  += RollAcceleration * SimulationTime;
	State.PitchRate += PitchAcceleration * SimulationTime;
	State.YawRate   += YawAcceleration * SimulationTime;

	const double PitchDelta = State.PitchRate * SimulationTime;
	const double RollDelta  = State.RollRate * SimulationTime;
	const double YawDelta   = State.YawRate * SimulationTime;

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

	State.Airspeed      = State.BodyVelocity.Size();
	State.AngleOfAttack = State.Airspeed > UE_DOUBLE_SMALL_NUMBER
		                      ? FMath::Atan2(State.BodyVelocity.Z, State.BodyVelocity.X)
		                      : 0.0;

	State.Roll  = FMath::Atan2(State.Dcm[2][1], State.Dcm[2][2]);
	State.Pitch = FMath::Asin(-FMath::Clamp(State.Dcm[2][0], -1.0, 1.0));
	State.Yaw   = FMath::Atan2(State.Dcm[1][0], State.Dcm[0][0]);

	if (State.Mass > DryMass) // Burn
	{
		State.Mass -= PropellantMass / BurnTime * SimulationTime;
		if (State.Mass < DryMass)
		{
			State.Mass    = DryMass;
			State.bBurned = true;
		}
	}
}
