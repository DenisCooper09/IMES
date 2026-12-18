#include "Missile.h"

#include "GuidanceLaw.h"
#include "StandardAtmosphere.h"
#include "UISubsystem.h"
#include "PhysicsEngine/PhysicsSettings.h"

AMissile::AMissile()
{
	PrimaryActorTick.bCanEverTick          = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Autopilot = CreateDefaultSubobject<UMissileAutopilot>(TEXT("DefaultAutopilot"));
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

	if (!Autopilot)
	{
		Autopilot = NewObject<UMissileAutopilot>(this);
	}
	Autopilot->Reset();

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
	State.Control.Mass            = InitialMass;
	State.Control.bMotorBurned    = Config.Propulsion.PropellantMass <= 0.0 || Config.Propulsion.BurnTime <= 0.0;

	UpdateTelemetry();
}

void AMissile::StepSimulation(const double DeltaTime)
{
	State.Telemetry.FlightTime += DeltaTime;

	UpdateGuidance(DeltaTime);
	UpdateAutopilot(DeltaTime);

	FVector NetBodyForce  = FVector::ZeroVector;
	FVector NetBodyMoment = FVector::ZeroVector;
	ComputeForcesAndMoments(NetBodyForce, NetBodyMoment);

	State.Kinematics.Step(NetBodyForce, NetBodyMoment, -UPhysicsSettings::Get()->DefaultGravityZ / 100.0, DeltaTime);
	UpdateTelemetry();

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
		Config,
		State,
		State.Control.GuidanceCommand,
		DeltaTime
	);
}

void AMissile::ComputeForcesAndMoments(FVector& OutNetBodyForce, FVector& OutNetBodyMoment) const
{
	const double AirDensity      = FStandardAtmosphere::GetAirDensity(State.Telemetry.Altitude);
	const double DynamicPressure = 0.5 * AirDensity * FMath::Square(State.Telemetry.Airspeed);

	const double AlphaPitch = State.Telemetry.AngleOfAttack;
	const double AlphaYaw   = State.Telemetry.SideslipAngle;

	const double EffectiveCl = Config.Aero.LiftCoefficient * AlphaPitch;
	const double EffectiveCy = Config.Aero.SideForceCoefficient * AlphaYaw;

	const double TotalLiftSq = FMath::Square(EffectiveCl) + FMath::Square(EffectiveCy);
	const double InducedDrag = 0.08 * TotalLiftSq;
	const double TotalCd     = Config.Aero.DragCoefficient + InducedDrag;

	const double Lift      = EffectiveCl * DynamicPressure * Config.Aero.ReferenceArea;
	const double Drag      = TotalCd * DynamicPressure * Config.Aero.ReferenceArea;
	const double SideForce = EffectiveCy * DynamicPressure * Config.Aero.ReferenceArea;
	const double Thrust    = State.Control.bMotorBurned ? 0.0 : Config.Propulsion.Thrust;

	OutNetBodyForce = FVector(
		Thrust + Lift * FMath::Sin(AlphaPitch) - Drag * FMath::Cos(AlphaPitch) * FMath::Cos(AlphaYaw),
		-SideForce - Drag * FMath::Sin(AlphaYaw),
		-Lift * FMath::Cos(AlphaPitch) - Drag * FMath::Sin(AlphaPitch)
	);

	const double SafeAirspeed = FMath::Max(State.Telemetry.Airspeed, 1.0);
	const double RateScale    = Config.Aero.ReferenceLength / (2.0 * SafeAirspeed);

	const double TotalCl =
		Config.Aero.ClAlphaPitch * AlphaPitch
		+ Config.Aero.ClAlphaYaw * AlphaYaw
		+ Config.Aero.ClDelta * State.Control.FinDeflections.X
		+ Config.Aero.ClP * State.Kinematics.AngularVelocity.X * RateScale;

	const double TotalCm =
		Config.Aero.CmAlpha * AlphaPitch
		+ Config.Aero.CmDelta * State.Control.FinDeflections.Y
		+ Config.Aero.CmQ * State.Kinematics.AngularVelocity.Y * RateScale;

	const double TotalCn =
		Config.Aero.CnAlphaYaw * AlphaYaw
		+ Config.Aero.CnDelta * State.Control.FinDeflections.Z
		+ Config.Aero.CnR * State.Kinematics.AngularVelocity.Z * RateScale;

	const double MomentFactor = DynamicPressure * Config.Aero.ReferenceArea * Config.Aero.ReferenceLength;

	OutNetBodyMoment = FVector(TotalCl, TotalCm, TotalCn) * MomentFactor;
}


void AMissile::UpdateTelemetry()
{
	FMissileTelemetry& Tel = State.Telemetry;

	Tel.Altitude             = -State.Kinematics.Position.Z;
	Tel.BodyVelocity         = State.Kinematics.EarthToBody(State.Kinematics.Velocity);
	Tel.Airspeed             = Tel.BodyVelocity.Size();
	Tel.FeltBodyAcceleration = State.Kinematics.SpecificBodyForce;

	if (FMath::Abs(Tel.BodyVelocity.X) > UE_DOUBLE_SMALL_NUMBER)
	{
		Tel.AngleOfAttack = FMath::Atan2(Tel.BodyVelocity.Z, Tel.BodyVelocity.X);
		Tel.SideslipAngle = FMath::Atan2(Tel.BodyVelocity.Y, Tel.BodyVelocity.X);
	}
	else
	{
		Tel.AngleOfAttack = 0.0;
		Tel.SideslipAngle = 0.0;
	}

	constexpr double StandardGravity = 9.80665;
	Tel.LateralGForce                = FMath::Sqrt(
		FMath::Square(Tel.FeltBodyAcceleration.Y) + FMath::Square(Tel.FeltBodyAcceleration.Z)
	) / StandardGravity;
	Tel.TotalGForce = Tel.FeltBodyAcceleration.Size() / StandardGravity;
}

void AMissile::UpdatePropulsion(const double DeltaTime)
{
	if (!State.Control.bMotorBurned && State.Control.Mass > Config.Propulsion.DryMass)
	{
		const double MassFlowRate = Config.Propulsion.BurnTime > UE_DOUBLE_SMALL_NUMBER
			                            ? Config.Propulsion.PropellantMass / Config.Propulsion.BurnTime
			                            : 0.0;
		State.Control.Mass -= MassFlowRate * DeltaTime;

		if (State.Control.Mass <= Config.Propulsion.DryMass)
		{
			State.Control.Mass         = Config.Propulsion.DryMass;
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
