#include "TargetAircraft.h"

#include "UI/UISubsystem.h"

ATargetAircraft::ATargetAircraft()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);
}

void ATargetAircraft::BeginPlay()
{
	Super::BeginPlay();

	InitialYawDeg = GetActorRotation().Yaw;
	ElapsedTime   = 0.0;

	Velocity = GetActorForwardVector() * (Speed * 100.0);

	if (const UWorld* World = GetWorld())
	{
		if (UUISubsystem* UI = World->GetSubsystem<UUISubsystem>())
		{
			UI->TrackActor(this);
		}
	}
}

void ATargetAircraft::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const UWorld* World = GetWorld())
	{
		if (UUISubsystem* UI = World->GetSubsystem<UUISubsystem>())
		{
			UI->UntrackActor(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void ATargetAircraft::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	ElapsedTime += DeltaTime;

	FRotator CurrentRotation = GetActorRotation();

	switch (ManeuverType)
	{
	case ETargetManeuver::StraightAndLevel:
		break;

	case ETargetManeuver::ConstantTurn:
		CurrentRotation.Yaw += TurnRateDegPerSec * DeltaTime;
		break;

	case ETargetManeuver::SinusoidalWeave:
		{
			const double AngularFrequency = 2.0 * PI * WeaveFrequency;
			const double CurrentYawRate   = TurnRateDegPerSec * FMath::Cos(AngularFrequency * ElapsedTime);
			CurrentRotation.Yaw           += CurrentYawRate * DeltaTime;
			CurrentRotation.Roll          = FMath::Clamp(CurrentYawRate * 3.0, -60.0, 60.0);
			break;
		}
	}

	Velocity = CurrentRotation.Vector() * (Speed * 100.0);

	const FVector PrevPosition = GetActorLocation();
	const FVector Position     = PrevPosition + Velocity * DeltaTime;

	SetActorLocationAndRotation(Position, CurrentRotation);

	if (bDrawFlightTrail && GetWorld())
	{
		DrawDebugLine(GetWorld(), PrevPosition, Position, FColor::Orange, true, -1.0f, 0, 15.0f);
	}
}
