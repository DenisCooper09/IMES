#include "Missile/Missile.h"
#include "Guidance/Laws/GuidanceLaw.h"
#include "Missile/Sim/MissileAerodynamics6DOF.h"
#include "UI/UISubsystem.h"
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
			//UI->RegisterMissile(this);
		}
	}
}

void AMissile::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SaveTelemetryLog();
	Super::EndPlay(EndPlayReason);
}

void AMissile::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	TimeAccumulator += FMath::Min(static_cast<double>(DeltaTime), 0.5);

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

	State.Propulsion.Initialize(
		Config.Propulsion
	);

	State.Control.GuidanceCommand = FGuidanceCommand();
	State.Control.FinDeflections  = FVector::ZeroVector;
	State.Kinematics.Mass         = InitialMass;

	State.Telemetry.Update(State.Kinematics);

	TelemetryCsvBuffer = TEXT(
		"Time,RangeKm,HorizRangeKm,MissileAltKm,TargetAltKm,Airspeed,Mach,ThrustKN,CmdAccelX,CmdAccelY,CmdAccelZ,FinPitch,FinYaw,LateralG,MissileZ,TargetZ\n");
	LastLogTime = -1.0;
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

	if (GEngine)
	{
		const double RangeKm = TargetActor
			                       ? (UnrealToNed(TargetActor->GetActorLocation()) - State.Kinematics.Position).Size() /
			                       1000.0
			                       : 0.0;

		const FString Msg = FString::Printf(
			TEXT("Flight Time: %.1f s\nThrust: %.1f kN\nAirspeed: %.1f m/s (%.2f Mach)\nAlt: %.2f km\nRange: %.2f km"),
			State.Telemetry.FlightTime,
			State.Telemetry.CurrentThrust / 1000.0,
			State.Telemetry.Airspeed,
			State.Telemetry.Airspeed / 343.0,
			State.Telemetry.Altitude / 1000.0,
			RangeKm);

		GEngine->AddOnScreenDebugMessage(1, 0.0f, FColor::Yellow, Msg, true, FVector2D(1.25f, 1.25f));
	}

	State.Propulsion.Step(Config.Propulsion, State, DeltaTime);

	RecordTelemetrySample();

	CheckProximityFuze(State.Kinematics.PreviousPosition);
}

void AMissile::UpdateGuidance(const double DeltaTime)
{
	if (!GuidanceConfig || !TargetActor)
	{
		State.Control.GuidanceCommand = FGuidanceCommand();
		return;
	}

	const FVector TargetPosition = UnrealToNed(TargetActor->GetActorLocation());
	const FVector TargetVelocity = UnrealToNed(TargetActor->GetVelocity());

	State.Control.GuidanceCommand = GuidanceConfig->ComputeGuidance(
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

		SaveTelemetryLog();

		TargetActor->SetActorTickEnabled(false);
	}
}

void AMissile::RecordTelemetrySample()
{
	if (State.Telemetry.FlightTime - LastLogTime < 0.25)
	{
		return;
	}
	LastLogTime = State.Telemetry.FlightTime;

	const FVector TargetNed = TargetActor ? UnrealToNed(TargetActor->GetActorLocation()) : FVector::ZeroVector;
	const double  RangeKm   = TargetActor ? (TargetNed - State.Kinematics.Position).Size() / 1000.0 : 0.0;
	const double  HorizKm   = TargetActor
		                       ? FVector2D(TargetNed.X - State.Kinematics.Position.X,
		                                   TargetNed.Y - State.Kinematics.Position.Y).Size() / 1000.0
		                       : 0.0;

	TelemetryCsvBuffer += FString::Printf(
		TEXT("%.2f,%.2f,%.2f,%.2f,%.2f,%.1f,%.2f,%.1f,%.2f,%.2f,%.2f,%.3f,%.3f,%.1f,%.1f,%.1f\n"),
		State.Telemetry.FlightTime,
		RangeKm,
		HorizKm,
		State.Telemetry.Altitude / 1000.0,
		-TargetNed.Z / 1000.0,
		State.Telemetry.Airspeed,
		State.Telemetry.Airspeed / 343.0,
		State.Telemetry.CurrentThrust / 1000.0,
		State.Control.GuidanceCommand.AccelerationEarth.X,
		State.Control.GuidanceCommand.AccelerationEarth.Y,
		State.Control.GuidanceCommand.AccelerationEarth.Z,
		State.Control.FinDeflections.Y,
		State.Control.FinDeflections.Z,
		State.Telemetry.LateralGForce,
		State.Kinematics.Position.Z,
		TargetNed.Z
	);
}

void AMissile::SaveTelemetryLog() const
{
	if (TelemetryCsvBuffer.IsEmpty())
	{
		return;
	}

	const FString FilePath = FPaths::ProjectSavedDir() / TEXT("Logs/MissileTelemetry.csv");
	FFileHelper::SaveStringToFile(TelemetryCsvBuffer, *FilePath);
}
