#include "OrbitCamera.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

AOrbitCamera::AOrbitCamera(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup    = TG_PostUpdateWork;

	// ACameraActor locks the aspect ratio by default; a plain camera component doesn't
	GetCameraComponent()->bConstrainAspectRatio = false;
}

void AOrbitCamera::BeginPlay()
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

void AOrbitCamera::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	const APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (TargetActor && PC)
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

	UpdateCameraTransform();
}

void AOrbitCamera::CalcCamera(const float DeltaTime, FMinimalViewInfo& OutResult)
{
	UpdateCameraTransform();

	Super::CalcCamera(DeltaTime, OutResult);

	OutResult.Location = GetActorLocation();
	OutResult.Rotation = GetActorRotation();
}

void AOrbitCamera::SetTargetActor(AActor* NewTarget, const bool bRememberPrevious)
{
	if (bRememberPrevious && TargetActor && TargetActor != NewTarget)
		FallbackTarget = TargetActor;

	TargetActor = NewTarget;
}

void AOrbitCamera::UpdateCameraTransform()
{
	if (!IsValid(TargetActor) && IsValid(FallbackTarget))
	{
		TargetActor   = FallbackTarget;
		OrbitDistance = 1200.0;
	}

	if (!IsValid(TargetActor))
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
