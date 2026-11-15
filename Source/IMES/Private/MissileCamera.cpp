#include "MissileCamera.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"

AMissileCamera::AMissileCamera()
{
	PrimaryActorTick.bCanEverTick = true;

	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	SetRootComponent(CameraComponent);
}

void AMissileCamera::BeginPlay()
{
	Super::BeginPlay();

	if (TargetActor)
	{
		AddTickPrerequisiteActor(TargetActor);
	}

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		PC->SetViewTargetWithBlend(this, 0.0f);
	}
}

void AMissileCamera::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (TargetActor)
	{
		const FVector TargetLocation = TargetActor->GetActorLocation();
		const FVector DesiredLocation = TargetLocation + WorldOffset;

		SetActorLocation(DesiredLocation);

		const FRotator LookAtRotation = (TargetLocation - DesiredLocation).Rotation();
		SetActorRotation(LookAtRotation);
	}
}
