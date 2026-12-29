#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraTypes.h"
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

	// Camera snapshot shared by the render and ProjectToView
	UPROPERTY()
	FMinimalViewInfo Info;

	// Built from Info and the target's size
	FMatrix ViewProjection = FMatrix::Identity;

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
	 * Snapshots an open camera, renders it this frame and returns its texture.
	 * Move the camera before calling this; later changes show up next frame.
	 * Call every frame the view is visible; views that aren't requested cost nothing.
	 */
	UTexture* RequestFrame(const ACameraActor& Camera, FIntPoint Size, bool bAllowResize);

	/** Largest size within Available that respects the camera's aspect ratio constraint */
	static FVector2f FitToCamera(const ACameraActor& Camera, FVector2f Available);

	/**
	 * Projects a world position into the frame last returned by RequestFrame.
	 * (0,0) is top left, (1,1) bottom right. False if behind the camera.
	 */
	bool ProjectToView(const ACameraActor& Camera, const FVector& WorldPosition, FVector2f& OutUV) const;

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
	void  RenderView(FCameraRenderView& View) const;

	UPROPERTY(Transient)
	TArray<FCameraRenderView> Views;

	float ResolutionScale = 1.f;
};
