#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MissileCamera.generated.h"

class UCameraComponent;

UCLASS()
class IMES_API AMissileCamera : public AActor
{
	GENERATED_BODY()

public:
	AMissileCamera();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;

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
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> CameraComponent;
};
