#include "OrbitCamera.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

AOrbitCamera::AOrbitCamera(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup    = TG_PostPhysics;

	// ACameraActor locks the aspect ratio by default; a plain camera component doesn't
	GetCameraComponent()->bConstrainAspectRatio = false;
}

void AOrbitCamera::BeginPlay()
{
	Super::BeginPlay();

	if (TargetActor)
		AddTickPrerequisiteActor(TargetActor);

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		PC->SetViewTargetWithBlend(this, 0.0f);
		PC->bShowMouseCursor = true;
	}
}

void AOrbitCamera::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	// CalcCamera only runs for the player's view target, so follow the target here too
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

	if (TargetActor)
		RemoveTickPrerequisiteActor(TargetActor);

	TargetActor = NewTarget;

	if (TargetActor)
		AddTickPrerequisiteActor(TargetActor);
}

void AOrbitCamera::AddOrbitInput(const FVector2D MouseDelta)
{
	// Unreal's default mouse axis scale, so MouseSensitivity feels the same as before
	constexpr double PixelScale = 0.07;

	OrbitYaw   += MouseDelta.X * PixelScale * MouseSensitivity;
	OrbitPitch = FMath::Clamp(OrbitPitch - MouseDelta.Y * PixelScale * MouseSensitivity, -85.0, 85.0);

	UpdateCameraTransform(); // Apply this frame instead of next
}

void AOrbitCamera::AddZoomInput(const double WheelSteps)
{
	OrbitDistance = FMath::Clamp(OrbitDistance * (1.0 - WheelSteps * ZoomStepRatio), 200.0, 5'000'000.0);

	UpdateCameraTransform();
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
