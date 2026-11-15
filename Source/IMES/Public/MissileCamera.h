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

protected:
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Camera|Tracking")
	TObjectPtr<AActor> TargetActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Tracking")
	FVector WorldOffset = FVector(-1000.0, 400.0, 300.0);

private:
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> CameraComponent;
};
