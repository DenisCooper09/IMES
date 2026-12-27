#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Missile/Missile.h"
#include "SamSystem.generated.h"

UCLASS()
class IMES_API ASamSystem : public AActor
{
	GENERATED_BODY()

public:
	ASamSystem();

	UFUNCTION(BlueprintCallable)
	bool Fire(AActor* TargetActor);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<AMissile> MissileClass;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite)
	TObjectPtr<class AOrbitCamera> OrbitCamera;

public:
	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> LauncherMesh;

	uint8 NextTubeIndex = 0;

	static const inline FName TubeNames[4] = {
		FName("tube_0"), FName("tube_1"), FName("tube_2"), FName("tube_3")
	};

	void CallBlueprintFloatEvent(const FName EventName, double Value)
	{
		if (UFunction* Func = FindFunction(EventName))
			ProcessEvent(Func, &Value);
	}

	void SetHolders(const double Value) { CallBlueprintFloatEvent(FName("SetHolders"), Value); }
	void SetLauncherElevation(const double Value) { CallBlueprintFloatEvent(FName("SetLauncherElevation"), Value); }
};
