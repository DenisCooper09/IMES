#include "Missile.h"

#include "GuidanceLaw.h"
#include "StandardAtmosphere.h"
#include "UISubsystem.h"
#include "PhysicsEngine/PhysicsSettings.h"

FVector FMissileKinematics::BodyToEarth(const FVector& Body) const
{
	return Dcm * Body;
}

FVector FMissileKinematics::EarthToBody(const FVector& Earth) const
{
	return Dcm.GetTransposed() * Earth;
}

AMissile::AMissile()
{
	PrimaryActorTick.bCanEverTick          = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Autopilot = CreateDefaultSubobject<UMissileAutopilot>(TEXT("DefaultAutopilot"));
}

void AMissile::BeginPlay()
{
	Super::BeginPlay();

	const FVector StartLocationMeters = GetActorLocation() / 100.0;
	State.Kinematics.Position         = FVector(StartLocationMeters.X, StartLocationMeters.Y, -StartLocationMeters.Z);
	State.Telemetry.Altitude          = -StartLocationMeters.Z;

	const FRotator StartRotation = GetActorRotation();
	Initialize6DOF(StartRotation.Roll, StartRotation.Pitch, StartRotation.Yaw);

	if (!Autopilot)
	{
		Autopilot = NewObject<UMissileAutopilot>(this);
	}
	Autopilot->Reset();

	if (const UWorld* World = GetWorld())
	{
		if (UUISubsystem* UI = World->GetSubsystem<UUISubsystem>())
		{
			UI->SetMissile(this);
		}
	}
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

	FVector RenderPosition = State.Kinematics.Position + State.Kinematics.Velocity * TimeAccumulator;
	RenderPosition.Z       *= -1;

	SetActorLocationAndRotation(RenderPosition * 100, static_cast<FQuat>(State.Kinematics.Orientation));
}

void AMissile::Initialize6DOF(const double RollDeg, const double PitchDeg, const double YawDeg)
{
	State.Control.Mass         = Config->Propulsion.DryMass + Config->Propulsion.PropellantMass;
	State.Control.bMotorBurned = Config->Propulsion.PropellantMass <= 0.0 || Config->Propulsion.BurnTime <= 0.0;

	const double Roll  = FMath::DegreesToRadians(RollDeg);
	const double Pitch = FMath::DegreesToRadians(PitchDeg);
	const double Yaw   = FMath::DegreesToRadians(YawDeg);

	const double HalfRoll  = Roll * 0.5;
	const double HalfPitch = Pitch * 0.5;
	const double HalfYaw   = Yaw * 0.5;

	const double Cr = FMath::Cos(HalfRoll);
	const double Sr = FMath::Sin(HalfRoll);
	const double Cp = FMath::Cos(HalfPitch);
	const double Sp = FMath::Sin(HalfPitch);
	const double Cy = FMath::Cos(HalfYaw);
	const double Sy = FMath::Sin(HalfYaw);

	State.Kinematics.Orientation = FQuaternion(
		Sr * Cp * Cy - Cr * Sp * Sy,
		Cr * Sp * Cy + Sr * Cp * Sy,
		Cr * Cp * Sy - Sr * Sp * Cy,
		Cr * Cp * Cy + Sr * Sp * Sy
	);

	State.Kinematics.Dcm = State.Kinematics.Orientation.ToDcm();

	State.Telemetry.Airspeed      = Config->Airframe.InitialLaunchSpeed;
	State.Telemetry.AngleOfAttack = 0.0;
	State.Telemetry.SideslipAngle = 0.0;
	State.Telemetry.BodyVelocity  = FVector(Config->Airframe.InitialLaunchSpeed, 0.0, 0.0);

	State.Kinematics.Velocity = State.Kinematics.BodyToEarth(State.Telemetry.BodyVelocity);
}

void AMissile::Step6DOF(const double DeltaTime)
{
	UpdateGuidance(DeltaTime);
	UpdateAutopilot(DeltaTime);

	FVector EarthAcceleration, AngularAcceleration;
	ComputeForcesAndMoments(EarthAcceleration, AngularAcceleration);

	IntegrateAttitude(AngularAcceleration, DeltaTime);
	const FVector PrevPosition = IntegrateTranslation(EarthAcceleration, DeltaTime);

	UpdatePropulsion(DeltaTime);

	CheckProximityFuze(PrevPosition);
}

void AMissile::UpdateGuidance(const double DeltaTime)
{
	if (!GuidanceLaw || !TargetActor)
	{
		State.Control.GuidanceCommand = FGuidanceCommand();
		return;
	}

	const FVector TargetUnrealPos = TargetActor->GetActorLocation() / 100.0;
	const FVector TargetPosition  = FVector(TargetUnrealPos.X, TargetUnrealPos.Y, -TargetUnrealPos.Z);

	const FVector TargetUnrealVel = TargetActor->GetVelocity() / 100.0;
	const FVector TargetVelocity  = FVector(TargetUnrealVel.X, TargetUnrealVel.Y, -TargetUnrealVel.Z);

	State.Control.GuidanceCommand = GuidanceLaw->ComputeGuidance(
		State,
		TargetPosition,
		TargetVelocity,
		DeltaTime
	);
}

void AMissile::UpdateAutopilot(const double DeltaTime)
{
	if (!Autopilot)
	{
		State.Control.FinDeflections = FVector::ZeroVector;
		return;
	}

	State.Control.FinDeflections = Autopilot->ComputeDeflections(
		*Config,
		State,
		State.Control.GuidanceCommand,
		DeltaTime
	);
}

void AMissile::ComputeForcesAndMoments(FVector& OutEarthAcceleration, FVector& OutAngularAcceleration)
{
	const double GravityAcceleration = -UPhysicsSettings::Get()->DefaultGravityZ / 100.0;
	const double AirDensity          = FStandardAtmosphere::GetAirDensity(State.Telemetry.Altitude);
	const double DynamicPressure     = 0.5 * AirDensity * FMath::Square(State.Telemetry.Airspeed);

	const double AlphaPitch = State.Telemetry.AngleOfAttack;
	const double AlphaYaw   = State.Telemetry.SideslipAngle;

	const double EffectiveCl = Config->Aero.LiftCoefficient * AlphaPitch;
	const double EffectiveCy = Config->Aero.SideForceCoefficient * AlphaYaw;

	const double Lift      = EffectiveCl * DynamicPressure * Config->Aero.ReferenceArea;
	const double Drag      = Config->Aero.DragCoefficient * DynamicPressure * Config->Aero.ReferenceArea;
	const double SideForce = EffectiveCy * DynamicPressure * Config->Aero.ReferenceArea;

	const double LiftAcceleration      = Lift / State.Control.Mass;
	const double DragAcceleration      = Drag / State.Control.Mass;
	const double SideForceAcceleration = SideForce / State.Control.Mass;
	const double ThrustAcceleration    = (State.Control.bMotorBurned ? 0.0 : Config->Propulsion.Thrust) / State.Control.
		Mass;

	State.Telemetry.FeltBodyAcceleration = FVector(
		ThrustAcceleration
		+ LiftAcceleration * FMath::Sin(AlphaPitch)
		- DragAcceleration * FMath::Cos(AlphaPitch) * FMath::Cos(AlphaYaw),

		-SideForceAcceleration
		- DragAcceleration * FMath::Sin(AlphaYaw),

		-LiftAcceleration * FMath::Cos(AlphaPitch)
		- DragAcceleration * FMath::Sin(AlphaPitch)
	);

	constexpr double StandardGravity = 9.80665;
	State.Telemetry.LateralGForce    = FMath::Sqrt(
		FMath::Square(State.Telemetry.FeltBodyAcceleration.Y) + FMath::Square(State.Telemetry.FeltBodyAcceleration.Z)
	) / StandardGravity;
	State.Telemetry.TotalGForce = State.Telemetry.FeltBodyAcceleration.Size() / StandardGravity;

	if (State.Telemetry.LateralGForce > PeakLateralGForce)
	{
		PeakLateralGForce = State.Telemetry.LateralGForce;
	}

	if (State.Telemetry.LateralGForce > Config->Airframe.StructuralFailureGForce)
	{
		const FString FailMsg = FString::Printf(
			TEXT("MISSILE DESTROYED: Structural Overload (%.1f G > %.1f G limit)!"),
			State.Telemetry.LateralGForce, Config->Airframe.StructuralFailureGForce
		);
		UE_LOG(LogTemp, Error, TEXT("%s"), *FailMsg);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Red, FailMsg);
		}
		return;
	}

	const FVector EarthGravity(0.0, 0.0, GravityAcceleration);
	const FVector BodyAcceleration = State.Telemetry.FeltBodyAcceleration + State.Kinematics.EarthToBody(EarthGravity);

	OutEarthAcceleration = State.Kinematics.BodyToEarth(BodyAcceleration);

	const double SafeAirspeed = FMath::Max(State.Telemetry.Airspeed, 1.0);
	const double RateScale    = Config->Aero.ReferenceLength / (2.0 * SafeAirspeed);

	// State.Kinematics.AngularVelocity: X = RollRate (p), Y = PitchRate (q), Z = YawRate (r)
	// State.Control.FinDeflections: X = DeltaRoll, Y = DeltaPitch, Z = DeltaYaw
	const double TotalCl =
		Config->Aero.ClAlphaPitch * AlphaPitch
		+ Config->Aero.ClAlphaYaw * AlphaYaw
		+ Config->Aero.ClDelta * State.Control.FinDeflections.X
		+ Config->Aero.ClP * State.Kinematics.AngularVelocity.X * RateScale;

	const double TotalCm =
		Config->Aero.CmAlpha * AlphaPitch
		+ Config->Aero.CmDelta * State.Control.FinDeflections.Y
		+ Config->Aero.CmQ * State.Kinematics.AngularVelocity.Y * RateScale;

	const double TotalCn =
		Config->Aero.CnAlphaYaw * AlphaYaw
		+ Config->Aero.CnDelta * State.Control.FinDeflections.Z
		+ Config->Aero.CnR * State.Kinematics.AngularVelocity.Z * RateScale;

	const double MomentFactor = DynamicPressure * Config->Aero.ReferenceArea * Config->Aero.ReferenceLength;

	OutAngularAcceleration = FVector(
		(MomentFactor / Config->Airframe.Ixx) * TotalCl + State.Kinematics.AngularVelocity.Y * State.Kinematics.
		AngularVelocity.Z * ((Config->Airframe.Iyy
			- Config->Airframe.Izz) / Config->Airframe.Ixx),
		(MomentFactor / Config->Airframe.Iyy) * TotalCm + State.Kinematics.AngularVelocity.X * State.Kinematics.
		AngularVelocity.Z * ((Config->Airframe.Izz
			- Config->Airframe.Ixx) / Config->Airframe.Iyy),
		(MomentFactor / Config->Airframe.Izz) * TotalCn + State.Kinematics.AngularVelocity.X * State.Kinematics.
		AngularVelocity.Y * ((Config->Airframe.Ixx
			- Config->Airframe.Iyy) / Config->Airframe.Izz)
	);
}

void AMissile::IntegrateAttitude(const FVector& AngularAcceleration, const double DeltaTime)
{
	State.Kinematics.AngularVelocity += AngularAcceleration * DeltaTime;

	const FVector DeltaAngle       = State.Kinematics.AngularVelocity * DeltaTime;
	const double  DeltaAngleSquare = DeltaAngle.SizeSquared();

	const double Cn = 1.0 - DeltaAngleSquare / 8.0 + FMath::Square(DeltaAngleSquare) / 384.0;
	const double Sn = 0.5 - DeltaAngleSquare / 48.0;

	const FQuaternion& Q = State.Kinematics.Orientation;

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

	State.Kinematics.Orientation = NextOrientation;
	State.Kinematics.Dcm         = State.Kinematics.Orientation.ToDcm();
}

FVector AMissile::IntegrateTranslation(const FVector& EarthAcceleration, const double DeltaTime)
{
	const FVector PrevPosition = State.Kinematics.Position;

	State.Kinematics.Velocity += EarthAcceleration * DeltaTime;
	State.Kinematics.Position += State.Kinematics.Velocity * DeltaTime;

	State.Telemetry.Altitude     = -State.Kinematics.Position.Z;
	State.Telemetry.BodyVelocity = State.Kinematics.EarthToBody(State.Kinematics.Velocity);
	State.Telemetry.Airspeed     = State.Telemetry.BodyVelocity.Size();

	if (FMath::Abs(State.Telemetry.BodyVelocity.X) > UE_DOUBLE_SMALL_NUMBER)
	{
		State.Telemetry.AngleOfAttack = FMath::Atan2(State.Telemetry.BodyVelocity.Z, State.Telemetry.BodyVelocity.X);
		State.Telemetry.SideslipAngle = FMath::Atan2(State.Telemetry.BodyVelocity.Y, State.Telemetry.BodyVelocity.X);
	}
	else
	{
		State.Telemetry.AngleOfAttack = 0.0;
		State.Telemetry.SideslipAngle = 0.0;
	}

	return PrevPosition;
}

void AMissile::UpdatePropulsion(const double DeltaTime)
{
	if (!State.Control.bMotorBurned && State.Control.Mass > Config->Propulsion.DryMass)
	{
		const double MassFlowRate = Config->Propulsion.BurnTime > UE_DOUBLE_SMALL_NUMBER
			                            ? Config->Propulsion.PropellantMass / Config->Propulsion.BurnTime
			                            : 0.0;
		State.Control.Mass -= MassFlowRate * DeltaTime;

		if (State.Control.Mass <= Config->Propulsion.DryMass)
		{
			State.Control.Mass         = Config->Propulsion.DryMass;
			State.Control.bMotorBurned = true;
		}
	}
}

void AMissile::CheckProximityFuze(const FVector& PrevPosition)
{
	if (!TargetActor)
	{
		return;
	}

	const FVector TargetUnrealPos = TargetActor->GetActorLocation() / 100.0;
	const FVector TargetPosition  = FVector(TargetUnrealPos.X, TargetUnrealPos.Y, -TargetUnrealPos.Z);

	const double SegmentMissDistance = FMath::PointDistToSegment(TargetPosition, PrevPosition,
	                                                             State.Kinematics.Position);
	if (MinimumMissDistance < 0.0 || SegmentMissDistance < MinimumMissDistance)
	{
		MinimumMissDistance = SegmentMissDistance;
	}

	if (SegmentMissDistance <= Config->Airframe.ProximityFuzeRadius)
	{
		const FString HitMsg = FString::Printf(
			TEXT("TARGET INTERCEPTED! Miss Distance: %.2f m | Peak Lateral G: %.1f G"),
			MinimumMissDistance, PeakLateralGForce
		);

		UE_LOG(LogTemp, Warning, TEXT("%s"), *HitMsg);

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Green, HitMsg);
		}

		SetActorTickEnabled(false);
		TargetActor->SetActorTickEnabled(false);
	}
}
