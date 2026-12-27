#pragma once

#include "CoreMinimal.h"
#include "Missile/Missile.h"
#include "TargetAircraft.h"
#include "Subsystems/WorldSubsystem.h"
#include "UISubsystem.generated.h"

class SWidget;
class UGameViewportClient;

UCLASS()
class IMES_API UUISubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	void RegisterMissile(AMissile* InMissile);
	void UnregisterMissile(AMissile* InMissile);
	void SetTarget(ATargetAircraft* InTarget) { Target = InTarget; }

private:
	void OnSlatePreTick(float DeltaTime);

	void BuildHUD(UGameViewportClient* Viewport, AMissile* PrimaryMissile);
	void RemoveHUD();
	void UpdateTargetMarker();

	TSharedPtr<SWidget>                 HUDWidget;
	TSharedPtr<SWidget>                 TargetMarkerOverlay;
	TWeakObjectPtr<UGameViewportClient> HUDViewport;
	TWeakObjectPtr<AMissile>            BuiltForPrimaryMissile;

	bool bShowHUD           = true;
	bool bShowMissileConfig = false;

	TArray<double>                   TelemetryHistory;
	TArray<TWeakObjectPtr<AMissile>> Missiles;
	TWeakObjectPtr<ATargetAircraft>  Target;

	TSet<FName> CollapsedSections;
};
