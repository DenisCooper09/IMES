#include "Missile.h"
#include "GuidanceLaw.h"
#include "MissileAerodynamics6DOF.h"
#include "UISubsystem.h"
#include "PhysicsEngine/PhysicsSettings.h"

void FMissileTelemetry::Update(const FRigidBody6DOF& Kinematics)
{
	Altitude             = -Kinematics.Position.Z;
	BodyVelocity         = Kinematics.EarthToBody(Kinematics.Velocity);
	Airspeed             = BodyVelocity.Size();
	FeltBodyAcceleration = Kinematics.SpecificBodyForce;

	if (FMath::Abs(BodyVelocity.X) > UE_DOUBLE_SMALL_NUMBER)
	{
		AngleOfAttack = FMath::Atan2(BodyVelocity.Z, BodyVelocity.X);
		SideslipAngle = FMath::Atan2(BodyVelocity.Y, BodyVelocity.X);
	}
	else
	{
		AngleOfAttack = 0.0;
		SideslipAngle = 0.0;
	}

	constexpr double StandardGravity = 9.80665;

	LateralGForce =
		FMath::Sqrt(FMath::Square(FeltBodyAcceleration.Y) + FMath::Square(FeltBodyAcceleration.Z)) /
		StandardGravity;

	TotalGForce = FeltBodyAcceleration.Size() / StandardGravity;
}

AMissile::AMissile()
{
	PrimaryActorTick.bCanEverTick          = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
}

void AMissile::BeginPlay()
{
	Super::BeginPlay();

	if (!ensureMsgf(InitialConfig != nullptr, TEXT("%s has no MissileConfigData assigned!"), *GetName()))
	{
		SetActorTickEnabled(false);
		return;
	}

	InitialTransform = GetActorTransform();
	Config           = InitialConfig->Settings;

	ResetAndReinitialize();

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
		StepSimulation(FixedTimeStep);
		TimeAccumulator -= FixedTimeStep;
	}

	FVector RenderPosition = State.Kinematics.Position + State.Kinematics.Velocity * TimeAccumulator;
	RenderPosition.Z       *= -1.0;

	const FQuat RenderRotation(
		-State.Kinematics.Orientation.X,
		-State.Kinematics.Orientation.Y,
		State.Kinematics.Orientation.Z,
		State.Kinematics.Orientation.W
	);

	SetActorLocationAndRotation(RenderPosition * 100.0, RenderRotation);
}

void AMissile::ResetAndReinitialize()
{
	SetActorTransform(InitialTransform);
	SetActorTickEnabled(false);

	State.Telemetry.FlightTime = 0.0;

	TimeAccumulator     = 0.0;
	MinimumMissDistance = -1.0;
	PeakLateralGForce   = 0.0;

	Autopilot.Reset();

	const FVector  StartLocationMeters = InitialTransform.GetLocation() / 100.0;
	const FVector  StartPositionNed(StartLocationMeters.X, StartLocationMeters.Y, -StartLocationMeters.Z);
	const FRotator StartRotation = InitialTransform.Rotator();

	const double  InitialMass = Config.Propulsion.DryMass + Config.Propulsion.PropellantMass;
	const FVector Inertia(Config.Airframe.Ixx, Config.Airframe.Iyy, Config.Airframe.Izz);

	State.Kinematics.Initialize(
		StartPositionNed,
		FVector(Config.Airframe.InitialLaunchSpeed, 0.0, 0.0),
		StartRotation.Roll,
		StartRotation.Pitch,
		StartRotation.Yaw,
		InitialMass,
		Inertia
	);

	State.Control.GuidanceCommand = FGuidanceCommand();
	State.Control.FinDeflections  = FVector::ZeroVector;
	State.Kinematics.Mass         = InitialMass;
	State.Control.bMotorBurned    = Config.Propulsion.PropellantMass <= 0.0 || Config.Propulsion.BurnTime <= 0.0;

	State.Telemetry.Update(State.Kinematics);
}

void AMissile::StepSimulation(const double DeltaTime)
{
	State.Telemetry.FlightTime += DeltaTime;

	UpdateGuidance(DeltaTime);
	UpdateAutopilot(DeltaTime);

	FVector NetBodyForce  = FVector::ZeroVector;
	FVector NetBodyMoment = FVector::ZeroVector;
	FMissileAerodynamics6DOF::ComputeForcesAndMoments(Config, State, NetBodyForce, NetBodyMoment);

	State.Kinematics.Step(NetBodyForce, NetBodyMoment, -UPhysicsSettings::Get()->DefaultGravityZ / 100.0, DeltaTime);
	State.Telemetry.Update(State.Kinematics);

	if (State.Telemetry.LateralGForce > PeakLateralGForce)
	{
		PeakLateralGForce = State.Telemetry.LateralGForce;
	}

	if (State.Telemetry.LateralGForce > Config.Airframe.StructuralFailureGForce)
	{
		const FString FailMsg = FString::Printf(
			TEXT("MISSILE DESTROYED: Structural Overload (%.1f G > %.1f G limit)!"),
			State.Telemetry.LateralGForce, Config.Airframe.StructuralFailureGForce
		);
		UE_LOG(LogTemp, Error, TEXT("%s"), *FailMsg);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Red, FailMsg);
		}
		SetActorTickEnabled(false);
		return;
	}

	UpdatePropulsion(DeltaTime);

	CheckProximityFuze(State.Kinematics.PreviousPosition);
}

void AMissile::UpdateGuidance(const double DeltaTime)
{
	if (!GuidanceLaw || !TargetActor)
	{
		State.Control.GuidanceCommand = FGuidanceCommand();
		return;
	}

	const FVector TargetPosition = UnrealToNed(TargetActor->GetActorLocation());
	const FVector TargetVelocity = UnrealToNed(TargetActor->GetVelocity());

	State.Control.GuidanceCommand = GuidanceLaw->ComputeGuidance(
		State,
		TargetPosition,
		TargetVelocity,
		DeltaTime
	);
}

void AMissile::UpdateAutopilot(const double DeltaTime)
{
	State.Control.FinDeflections = Autopilot.ComputeDeflections(
		Config,
		State,
		State.Control.GuidanceCommand,
		DeltaTime
	);
}

void AMissile::UpdatePropulsion(const double DeltaTime)
{
	if (!State.Control.bMotorBurned && State.Kinematics.Mass > Config.Propulsion.DryMass)
	{
		const double MassFlowRate = Config.Propulsion.BurnTime > UE_DOUBLE_SMALL_NUMBER
			                            ? Config.Propulsion.PropellantMass / Config.Propulsion.BurnTime
			                            : 0.0;
		State.Kinematics.Mass -= MassFlowRate * DeltaTime;

		if (State.Kinematics.Mass <= Config.Propulsion.DryMass)
		{
			State.Kinematics.Mass      = Config.Propulsion.DryMass;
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

	const FVector TargetPosition = UnrealToNed(TargetActor->GetActorLocation());

	const double SegmentMissDistance = FMath::PointDistToSegment(TargetPosition, PrevPosition,
	                                                             State.Kinematics.Position);
	if (MinimumMissDistance < 0.0 || SegmentMissDistance < MinimumMissDistance)
	{
		MinimumMissDistance = SegmentMissDistance;
	}

	if (SegmentMissDistance <= Config.Airframe.ProximityFuzeRadius)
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
