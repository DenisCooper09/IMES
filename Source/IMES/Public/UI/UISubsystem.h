#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UISubsystem.generated.h"

class ACameraActor;
class UCameraViewSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMyUIEventSignature);

/** Draws the application's ImGui interface. UI code only. */
UCLASS()
class IMES_API UUISubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickableWhenPaused() const override { return true; }

	virtual TStatId GetStatId() const override
	{
		RETURN_QUICK_DECLARE_CYCLE_STAT(UUISubsystem, STATGROUP_Tickables);
	}

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override
	{
		return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
	}

private:
	void        DrawMenuBar(UCameraViewSubsystem& CameraViews) const;
	void        DrawMainPanel(UCameraViewSubsystem& CameraViews);
	static void DrawCameraWindow(UCameraViewSubsystem& CameraViews, ACameraActor& Camera, uint32 DockSpaceId);
	static void HandleOrbitInput(ACameraActor& Camera, FVector2f Size);

	UPROPERTY(BlueprintAssignable, Category = "UI Events")
	FOnMyUIEventSignature OnMyUIEvent;

	bool  bShowDetails = true;
	float Speed        = 1.f;
	int32 ClickCount   = 0;
};
