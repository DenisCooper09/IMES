#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UISubsystem.generated.h"

class ACameraActor;
class FImGuiContext;
class UCameraViewSubsystem;

/** Draws the application's ImGui interface. UI code only. */
UCLASS()
class IMES_API UUISubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickableWhenPaused() const override { return true; }

	virtual TStatId GetStatId() const override
	{
		RETURN_QUICK_DECLARE_CYCLE_STAT(UUISubsystem, STATGROUP_Tickables);
	}

	/** Shows a bracket around this actor in every camera window */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void TrackActor(AActor* Actor) { if (Actor) { TrackedActors.AddUnique(Actor); } }

	UFUNCTION(BlueprintCallable, Category = "UI")
	void UntrackActor(AActor* Actor) { TrackedActors.Remove(Actor); }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override
	{
		return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
	}

private:
	void FinishFrame(float DeltaTime);
	void RouteKeyboard();

	void        DrawMenuBar(UCameraViewSubsystem& CameraViews) const;
	void        DrawMainPanel(UCameraViewSubsystem& CameraViews);
	void        DrawCameraWindow(UCameraViewSubsystem& CameraViews, ACameraActor& Camera, uint32 DockSpaceId) const;
	static void HandleOrbitInput(ACameraActor& Camera, FVector2f Size);

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> TrackedActors;

	TWeakPtr<FImGuiContext> ImGuiContextPtr;
	bool                    bFrameReady = false;
	bool                    bWasTyping  = true;

	bool  bShowDetails = true;
	float Speed        = 1.f;
	int32 ClickCount   = 0;
};
