#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TargetAircraft.generated.h"

UENUM(BlueprintType)
enum class ETargetManeuver : uint8
{
	StraightAndLevel UMETA(DisplayName = "Straight and Level"),
	ConstantTurn UMETA(DisplayName = "Constant Horizontal Turn"),
	SinusoidalWeave UMETA(DisplayName = "Sinusoidal Evasive Weave"),
};

UCLASS()
class IMES_API ATargetAircraft : public AActor
{
	GENERATED_BODY()

public:
	ATargetAircraft();

	virtual FVector GetVelocity() const override { return Velocity; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	virtual void Tick(float DeltaTime) override;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target|Flight", meta = (Units = "m/s", ClampMin = "0.0"))
	double Speed = 250.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target|Flight")
	ETargetManeuver ManeuverType = ETargetManeuver::StraightAndLevel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target|Flight", meta = (Units = "deg/s"))
	double TurnRateDegPerSec = 6.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target|Flight", meta = (Units = "Hz", ClampMin = "0.05"))
	double WeaveFrequency = 0.2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target|Visuals")
	bool bDrawFlightTrail = true;

private:
	UPROPERTY(VisibleAnywhere, Category = "Target|Components")
	TObjectPtr<USceneComponent> RootScene;

	FVector Velocity      = FVector::ZeroVector;
	double  ElapsedTime   = 0.0;
	double  InitialYawDeg = 0.0;
};
