#include "UI/CameraViewSubsystem.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CanvasTypes.h"
#include "Containers/Ticker.h"
#include "ContentStreaming.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineModule.h"
#include "LegacyScreenPercentageDriver.h"
#include "RendererInterface.h"
#include "SceneInterface.h"
#include "SceneManagement.h"
#include "SceneView.h"
#include "TextureResource.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	// The UI may still paint a texture for a frame or two after its view closes,
	// so keep released targets alive a little longer.
	void ReleaseAfterPaint(UTextureRenderTarget2D* Target)
	{
		if (!Target) { return; }

		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
			[Keep = TStrongObjectPtr(Target), Frames = 3](float) mutable
			{
				return --Frames > 0;
			}));
	}

	// Used for both rendering and ProjectToView, so the two can't disagree
	void SetupProjection(FMinimalViewInfo& Info, const FIntRect& ViewRect, FSceneViewProjectionData& Out)
	{
		Out.ViewOrigin = Info.Location;

		// Unreal axes (X forward) to view axes (Z forward)
		Out.ViewRotationMatrix = FInverseRotationMatrix(Info.Rotation) * FMatrix(
			FPlane(0, 0, 1, 0),
			FPlane(1, 0, 0, 0),
			FPlane(0, 1, 0, 0),
			FPlane(0, 0, 0, 1));

		Out.SetViewRectangle(ViewRect);
		FMinimalViewInfo::CalculateProjectionMatrixGivenViewRectangle(Info, AspectRatio_MaintainXFOV, ViewRect, Out);
	}
}

void UCameraViewSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (UGameViewportClient* Viewport = InWorld.GetGameViewport())
	{
		// The player's view is never visible, so don't render it
		Viewport->bDisableWorldRendering = true;

		// Render our views where the engine would normally draw the player's
		Viewport->OnBeginDraw().AddUObject(this, &UCameraViewSubsystem::RenderViews);
	}
}

void UCameraViewSubsystem::Deinitialize()
{
	const UWorld* World = GetWorld();
	if (UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr)
	{
		Viewport->OnBeginDraw().RemoveAll(this);
		Viewport->bDisableWorldRendering = false;
	}

	for (int32 Index = Views.Num() - 1; Index >= 0; --Index)
	{
		CloseAt(Index);
	}

	Super::Deinitialize();
}

void UCameraViewSubsystem::AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector)
{
	Super::AddReferencedObjects(InThis, Collector);

	// View states hold post-process materials the GC can't otherwise see
	for (const FCameraRenderView& View : CastChecked<UCameraViewSubsystem>(InThis)->Views)
	{
		if (FSceneViewStateInterface* State = View.ViewState ? View.ViewState->GetReference() : nullptr)
		{
			State->AddReferencedObjects(Collector);
		}
	}
}

void UCameraViewSubsystem::Open(ACameraActor& Camera)
{
	if (IsOpen(Camera))
		return;

	if (!Camera.GetCameraComponent())
	{
		UE_LOG(
			LogTemp, Error,
			TEXT("%s has no camera component. Delete it and place it again."),
			*Camera.GetActorNameOrLabel()
		);
		return;
	}

	FCameraRenderView& View = Views.AddDefaulted_GetRef();
	View.Camera             = &Camera;
	View.ViewState          = MakeShared<FSceneViewStateReference>();
	View.ViewState->Allocate(GetWorld()->GetFeatureLevel());
}

void UCameraViewSubsystem::Close(const ACameraActor& Camera)
{
	const int32 Index = FindView(Camera);
	if (Index != INDEX_NONE)
	{
		CloseAt(Index);
	}
}

void UCameraViewSubsystem::CloseAt(const int32 Index)
{
	ReleaseAfterPaint(Views[Index].Target);
	Views.RemoveAt(Index);
}

bool UCameraViewSubsystem::IsOpen(const ACameraActor& Camera) const
{
	return FindView(Camera) != INDEX_NONE;
}

int32 UCameraViewSubsystem::FindView(const ACameraActor& Camera) const
{
	return Views.IndexOfByPredicate(
		[&Camera](const FCameraRenderView& View) { return View.Camera.Get() == &Camera; });
}

TArray<ACameraActor*> UCameraViewSubsystem::GetOpenCameras() const
{
	TArray<ACameraActor*> Cameras;
	for (const FCameraRenderView& View : Views)
	{
		if (ACameraActor* Camera = View.Camera.Get())
		{
			Cameras.Add(Camera);
		}
	}
	return Cameras;
}

FVector2f UCameraViewSubsystem::FitToCamera(const ACameraActor& Camera, const FVector2f Available)
{
	const UCameraComponent* Component = Camera.GetCameraComponent();
	if (!Component->bConstrainAspectRatio || Component->AspectRatio <= 0.f)
	{
		return Available;
	}

	const float Width = FMath::Min(Available.X, Available.Y * Component->AspectRatio);
	return FVector2f(Width, Width / Component->AspectRatio);
}

UTexture* UCameraViewSubsystem::RequestFrame(const ACameraActor& Camera, FIntPoint Size, const bool bAllowResize)
{
	const int32 Index = FindView(Camera);
	if (Index == INDEX_NONE) { return nullptr; }

	FCameraRenderView& View = Views[Index];

	// Already requested this frame: keep the same snapshot
	if (View.bRenderThisFrame) { return View.Target; }

	Size.X = FMath::Clamp(Size.X, 8, 8192);
	Size.Y = FMath::Clamp(Size.Y, 8, 8192);

	if (!View.Target)
	{
		// Linear float with no alpha: correct gamma in Slate and never transparent
		View.Target             = NewObject<UTextureRenderTarget2D>(GetTransientPackage(), NAME_None, RF_Transient);
		View.Target->ClearColor = FLinearColor::Black;
		View.Target->InitCustomFormat(Size.X, Size.Y, PF_FloatRGB, /*bInForceLinearGamma*/ true);
	}
	else if (bAllowResize && (View.Target->SizeX != Size.X || View.Target->SizeY != Size.Y))
	{
		View.Target->ResizeTarget(Size.X, Size.Y);
	}

	// The one and only camera sample for this frame
	View.Info = FMinimalViewInfo();
	Camera.GetCameraComponent()->GetCameraView(GetWorld()->GetDeltaSeconds(), View.Info);
	View.Info.bConstrainAspectRatio = false; // FitToCamera already handles this

	FSceneViewProjectionData Projection;
	SetupProjection(View.Info, FIntRect(0, 0, View.Target->SizeX, View.Target->SizeY), Projection);
	View.ViewProjection = Projection.ComputeViewProjectionMatrix();

	View.bRenderThisFrame = true;
	return View.Target;
}

bool UCameraViewSubsystem::ProjectToView(
	const ACameraActor& Camera,
	const FVector&      WorldPosition,
	FVector2f&          OutUV) const
{
	const int32 Index = FindView(Camera);
	if (Index == INDEX_NONE || !Views[Index].Target) { return false; }

	const FCameraRenderView& View = Views[Index];
	const FIntRect           ViewRect(0, 0, View.Target->SizeX, View.Target->SizeY);

	FVector2D Pixel;
	if (!FSceneView::ProjectWorldToScreen(WorldPosition, ViewRect, View.ViewProjection, Pixel))
		return false;

	OutUV = FVector2f(Pixel.X / ViewRect.Width(), Pixel.Y / ViewRect.Height());
	return true;
}

void UCameraViewSubsystem::RenderViews()
{
	for (int32 Index = Views.Num() - 1; Index >= 0; --Index)
	{
		FCameraRenderView& View = Views[Index];
		if (!View.Camera.IsValid())
		{
			CloseAt(Index); // The camera was destroyed
			continue;
		}

		if (View.bRenderThisFrame && View.Target)
		{
			RenderView(View);
		}
		View.bRenderThisFrame = false;
	}
}

void UCameraViewSubsystem::RenderView(FCameraRenderView& View) const
{
	UWorld*                       World    = GetWorld();
	FTextureRenderTargetResource* Resource = View.Target->GameThread_GetRenderTargetResource();
	if (!World || !World->Scene || !Resource)
		return;

	const FIntPoint Size(View.Target->SizeX, View.Target->SizeY);
	const FIntRect  ViewRect(FIntPoint::ZeroValue, Size);

	// Don't sample the camera again: the UI has already projected against this snapshot
	FMinimalViewInfo& Info = View.Info;

	FSceneViewFamilyContext Family(
		FSceneViewFamily::ConstructionValues(Resource, World->Scene, FEngineShowFlags(ESFIM_Game))
		.SetTime(World->GetTime())
		.SetRealtimeUpdate(true));

	Family.SceneCaptureSource = SCS_FinalToneCurveHDR; // Linear output, for Slate
	Family.EngineShowFlags.SetMotionBlur(false);
	Family.EngineShowFlags.SetScreenPercentage(true);
	Family.SetScreenPercentageInterface(new FLegacyScreenPercentageDriver(Family, ResolutionScale));

	FSceneViewInitOptions Options;
	Options.ViewFamily              = &Family;
	Options.SceneViewStateInterface = View.ViewState->GetReference();
	Options.BackgroundColor         = FLinearColor::Black;
	Options.ViewLocation            = Info.Location;
	Options.ViewRotation            = Info.Rotation;
	Options.FOV                     = Info.FOV;
	Options.DesiredFOV              = Info.FOV;
	SetupProjection(Info, ViewRect, Options);

	FSceneView* SceneView = new FSceneView(Options); // Freed by Family
	Family.Views.Add(SceneView);

	SceneView->StartFinalPostprocessSettings(Info.Location);
	SceneView->OverridePostProcessSettings(Info.PostProcessSettings, Info.PostProcessBlendWeight);
	SceneView->EndFinalPostprocessSettings(Options);

	// Stream textures for this camera
	const float HalfFOV = FMath::DegreesToRadians(FMath::Clamp(Info.FOV, 1.f, 170.f) * 0.5f);
	IStreamingManager::Get().AddViewInformation(Info.Location, Size.X, Size.X / FMath::Tan(HalfFOV));

	FCanvas Canvas(Resource, nullptr, World, World->GetFeatureLevel());
	GetRendererModule().BeginRenderingViewFamily(&Canvas, &Family);
}
