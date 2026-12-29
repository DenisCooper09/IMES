#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "OrbitCamera.generated.h"

UCLASS()
class IMES_API AOrbitCamera : public ACameraActor
{
	GENERATED_BODY()

public:
	explicit AOrbitCamera(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;

	UFUNCTION(BlueprintCallable, Category = "Camera|Tracking")
	void SetTargetActor(AActor* NewTarget, bool bRememberPrevious = true);

	/** Mouse movement in pixels, Y pointing down the screen */
	void AddOrbitInput(FVector2D MouseDelta);

	/** Wheel steps: positive zooms in, negative zooms out */
	void AddZoomInput(double WheelSteps);

private:
	void UpdateCameraTransform();

protected:
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Camera|Tracking")
	TObjectPtr<AActor> TargetActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Orbit", meta = (Units = "cm", ClampMin = "200.0"))
	double OrbitDistance = 1200.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Orbit", meta = (Units = "deg"))
	double OrbitYaw = 150.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Orbit", meta = (Units = "deg"))
	double OrbitPitch = -15.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Orbit", meta = (ClampMin = "0.1"))
	double MouseSensitivity = 2.5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Orbit", meta = (ClampMin = "0.01"))
	double ZoomStepRatio = 0.15;

private:
	UPROPERTY(Transient)
	TObjectPtr<AActor> FallbackTarget;
};
