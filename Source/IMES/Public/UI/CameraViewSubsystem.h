#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CameraViewSubsystem.generated.h"

class ACameraActor;
class FSceneViewStateReference;
class UTexture;
class UTextureRenderTarget2D;

USTRUCT()
struct FCameraRenderView
{
	GENERATED_BODY()

	UPROPERTY()
	TWeakObjectPtr<ACameraActor> Camera;

	UPROPERTY()
	TObjectPtr<UTextureRenderTarget2D> Target;

	// Lumen, TSR and exposure history. Lives as long as the view is open.
	TSharedPtr<FSceneViewStateReference> ViewState;

	bool bRenderThisFrame = false;
};

/** Renders cameras to textures, replacing the player's own view. Knows nothing about the UI. */
UCLASS()
class IMES_API UCameraViewSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	static void  AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector);

	void                  Open(ACameraActor& Camera);
	void                  Close(const ACameraActor& Camera);
	bool                  IsOpen(const ACameraActor& Camera) const;
	TArray<ACameraActor*> GetOpenCameras() const;

	/**
	 * Renders an open camera this frame and returns its texture.
	 * Call every frame the view is visible; views that aren't requested cost nothing.
	 */
	UTexture* RequestFrame(const ACameraActor& Camera, FIntPoint Size, bool bAllowResize);

	/** Largest size within Available that respects the camera's aspect ratio constraint */
	static FVector2f FitToCamera(const ACameraActor& Camera, FVector2f Available);

	float GetResolutionScale() const { return ResolutionScale; }
	void  SetResolutionScale(const float Scale) { ResolutionScale = FMath::Clamp(Scale, 0.25f, 1.f); }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override
	{
		return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
	}

private:
	int32 FindView(const ACameraActor& Camera) const;
	void  CloseAt(int32 Index);
	void  RenderViews();
	void  RenderView(const FCameraRenderView& View) const;

	UPROPERTY(Transient)
	TArray<FCameraRenderView> Views;

	float ResolutionScale = 1.f;
};
