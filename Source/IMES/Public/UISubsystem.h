#pragma once

#include "CoreMinimal.h"
#include "Missile.h"
#include "TargetAircraft.h"
#include "Subsystems/WorldSubsystem.h"
#include "UISubsystem.generated.h"

class SBox;
class STextBlock;
class SWidget;
class UGameViewportClient;

UCLASS()
class IMES_API UUISubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	void SetMissile(AMissile* InMissile) { Missile = InMissile; };
	void SetTarget(ATargetAircraft* InTarget) { Target = InTarget; }

private:
	void OnSlatePreTick(float DeltaTime);

	void BuildHUD(UGameViewportClient* Viewport, AMissile* M);
	void RemoveHUD();
	void UpdateTargetMarker(const UWorld* World, const AMissile* M);

	TSharedPtr<SWidget>                 HUDWidget;
	TWeakObjectPtr<UGameViewportClient> HUDViewport;
	TWeakObjectPtr<AMissile>            BuiltForMissile;

	bool bShowHUD           = true;
	bool bShowMissileConfig = false;

	TArray<double>                  TelemetryHistory;
	TWeakObjectPtr<AMissile>        Missile;
	TWeakObjectPtr<ATargetAircraft> Target;

	TSet<FName> CollapsedSections;

	TSharedPtr<SWidget>    TargetMarkerOverlay;
	TSharedPtr<SBox>       TargetMarkerBox;
	TSharedPtr<STextBlock> TargetRangeTextBlock;
};
