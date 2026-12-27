#include "Missile/MissileCamera.h"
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
		PC->bShowMouseCursor = true;
	}
}

void AMissileCamera::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!TargetActor)
	{
		return;
	}

	if (const APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		if (PC->IsInputKeyDown(EKeys::LeftMouseButton))
		{
			float MouseDeltaX = 0.0;
			float MouseDeltaY = 0.0;
			PC->GetInputMouseDelta(MouseDeltaX, MouseDeltaY);

			OrbitYaw   += MouseDeltaX * MouseSensitivity;
			OrbitPitch = FMath::Clamp(OrbitPitch + MouseDeltaY * MouseSensitivity, -85, 85);
		}

		if (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp))
			OrbitDistance = FMath::Max(200.0, OrbitDistance * (1.0 - ZoomStepRatio));
		if (PC->WasInputKeyJustReleased(EKeys::MouseScrollDown))
			OrbitDistance = FMath::Min(50'000'00.0, OrbitDistance * (1.0 + ZoomStepRatio));
	}
}

void AMissileCamera::CalcCamera(const float DeltaTime, FMinimalViewInfo& OutResult)
{
	UpdateCameraTransform();

	Super::CalcCamera(DeltaTime, OutResult);

	OutResult.Location = GetActorLocation();
	OutResult.Rotation = GetActorRotation();
}

void AMissileCamera::UpdateCameraTransform()
{
	if (!TargetActor)
	{
		return;
	}

	const FVector FocusPoint = TargetActor->GetActorLocation();

	const FRotator OrbitRotation   = FRotator(OrbitPitch, OrbitYaw, 0.0);
	const FVector  CameraDirection = OrbitRotation.Vector();

	const FVector DesiredLocation = FocusPoint - CameraDirection * OrbitDistance;

	SetActorLocation(DesiredLocation);
	SetActorRotation((FocusPoint - DesiredLocation).Rotation());
}
