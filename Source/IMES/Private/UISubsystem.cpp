#include "UISubsystem.h"
#include "SimDetailsPanel.h"

#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Actor.h"
#include "UnrealClient.h"
#include "SceneView.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SButton.h"

namespace
{
	constexpr float PanelWidth      = 440.f;
	constexpr float ScrollBottomGap = 120.f;

	/**
	 * Full-viewport SLeafWidget that projects and paints the tactical target reticle + telemetry
	 * directly inside OnPaint so it matches the exact rendered camera matrix with zero 1-frame lag.
	 */
	class STargetCalloutOverlay : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(STargetCalloutOverlay)
			{
			}

		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			SetVisibility(EVisibility::HitTestInvisible);
			SetClipping(EWidgetClipping::ClipToBounds);
			ForceVolatile(true); // Repaint every frame even when Slate invalidation caching is active
		}

		void SetActors(const AMissile* InMissile, const AActor* InTarget)
		{
			Missile = InMissile;
			Target  = InTarget;
		}

		virtual FVector2D ComputeDesiredSize(float) const override
		{
			return FVector2D::ZeroVector;
		}

		virtual int32 OnPaint(
			const FPaintArgs&        Args,
			const FGeometry&         AllottedGeometry,
			const FSlateRect&        MyCullingRect,
			FSlateWindowElementList& OutDrawElements,
			int32                    LayerId,
			const FWidgetStyle&      InWidgetStyle,
			bool                     bParentEnabled) const override
		{
			const AMissile* M = Missile.Get();
			const AActor*   T = Target.Get();
			if (!M || !T)
			{
				return LayerId;
			}

			const UWorld*       World  = T->GetWorld();
			const ULocalPlayer* Player = World ? World->GetFirstLocalPlayerFromController() : nullptr;
			if (!Player || !Player->ViewportClient || !Player->ViewportClient->Viewport)
			{
				return LayerId;
			}

			FViewport*      Viewport     = Player->ViewportClient->Viewport;
			const FIntPoint ViewportSize = Viewport->GetSizeXY();
			if (ViewportSize.X <= 0 || ViewportSize.Y <= 0)
			{
				return LayerId;
			}

			FSceneViewProjectionData ProjectionData;
			if (!Player->GetProjectionData(Viewport, ProjectionData))
			{
				return LayerId;
			}

			const FVector TargetWorldPos = T->GetActorLocation();
			FVector2D     Pixel;
			if (!FSceneView::ProjectWorldToScreen(
				TargetWorldPos,
				ProjectionData.GetConstrainedViewRect(),
				ProjectionData.ComputeViewProjectionMatrix(),
				Pixel))
			{
				return LayerId; // Behind camera
			}

			// Normalize viewport pixels -> [0..1] -> Slate local geometry space (immune to DPI & PIE window offset)
			const FVector2D LocalSize = AllottedGeometry.GetLocalSize();
			const FVector2D C(
				(Pixel.X / static_cast<double>(ViewportSize.X)) * LocalSize.X,
				(Pixel.Y / static_cast<double>(ViewportSize.Y)) * LocalSize.Y
			);

			// Compute tactical telemetry
			const FVector RelPosUe   = TargetWorldPos - M->GetActorLocation();
			const double  DistKm     = (RelPosUe.Size() / 100.0) / 1000.0;
			const double  AltKm      = TargetWorldPos.Z / 100000.0;
			const double  SpeedMps   = T->GetVelocity().Size() / 100.0;
			const FVector RelVelMps  = (T->GetVelocity() - M->GetVelocity()) / 100.0;
			const double  ClosingMps = -FVector::DotProduct(RelPosUe.GetSafeNormal(), RelVelMps);

			const bool bTerminal = (DistKm <= 15.0);

			const FLinearColor PrimaryColor = bTerminal
				                                  ? FLinearColor(1.0f, 0.18f, 0.14f, 0.96f)
				                                  : FLinearColor(1.0f, 0.72f, 0.15f, 0.95f);

			const FLinearColor AccentColor = bTerminal
				                                 ? FLinearColor(1.0f, 0.45f, 0.35f, 0.85f)
				                                 : FLinearColor(1.0f, 0.88f, 0.55f, 0.80f);

			const FLinearColor TextColor = bTerminal
				                               ? FLinearColor(1.0f, 0.35f, 0.30f, 0.98f)
				                               : FLinearColor(1.0f, 0.92f, 0.68f, 0.96f);

			const FLinearColor ShadowColor(0.0f, 0.0f, 0.0f, 0.82f);
			const FVector2D    ShadowOffset(1.25f, 1.25f);

			auto DrawShadowedPolyline = [&](const TArray<FVector2D>& Pts, const FLinearColor& Color, float Thickness,
			                                int32                    Layer)
			{
				TArray<FVector2D> ShadowPts;
				ShadowPts.Reserve(Pts.Num());
				for (const FVector2D& P : Pts)
				{
					ShadowPts.Add(P + ShadowOffset);
				}

				FSlateDrawElement::MakeLines(
					OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(),
					ShadowPts, ESlateDrawEffect::None, ShadowColor, true, Thickness + 0.75f);

				FSlateDrawElement::MakeLines(
					OutDrawElements, Layer + 1, AllottedGeometry.ToPaintGeometry(),
					Pts, ESlateDrawEffect::None, Color, true, Thickness);
			};

			// 1. Corner brackets centered at C
			constexpr float B = 13.0f;
			constexpr float L = 5.0f;

			DrawShadowedPolyline({C + FVector2D(-B, -B + L), C + FVector2D(-B, -B), C + FVector2D(-B + L, -B)},
			                     PrimaryColor, 1.5f, LayerId);
			DrawShadowedPolyline({C + FVector2D(B - L, -B), C + FVector2D(B, -B), C + FVector2D(B, -B + L)},
			                     PrimaryColor, 1.5f, LayerId);
			DrawShadowedPolyline({C + FVector2D(B, B - L), C + FVector2D(B, B), C + FVector2D(B - L, B)}, PrimaryColor,
			                     1.5f, LayerId);
			DrawShadowedPolyline({C + FVector2D(-B + L, B), C + FVector2D(-B, B), C + FVector2D(-B, B - L)},
			                     PrimaryColor, 1.5f, LayerId);

			// 2. Inner target diamond
			constexpr float D = 4.5f;
			DrawShadowedPolyline({
				                     C + FVector2D(0.f, -D),
				                     C + FVector2D(D, 0.f),
				                     C + FVector2D(0.f, D),
				                     C + FVector2D(-D, 0.f),
				                     C + FVector2D(0.f, -D)
			                     }, AccentColor, 1.25f, LayerId + 2);

			// 3. Center pip
			DrawShadowedPolyline({
				                     C + FVector2D(-0.8f, 0.f),
				                     C + FVector2D(0.8f, 0.f)
			                     }, PrimaryColor, 2.0f, LayerId + 2);

			// 4. 45-degree chamfered callout leader + horizontal shelf + vertical end-cap tick
			const TArray<FVector2D> LeaderLine = {
				C + FVector2D(B, -B),
				C + FVector2D(32.f, -32.f),
				C + FVector2D(190.f, -32.f),
				C + FVector2D(190.f, -38.f)
			};
			DrawShadowedPolyline(LeaderLine, PrimaryColor, 1.4f, LayerId + 2);

			// 5. Crisp telemetry lines seated cleanly above the -32px horizontal shelf
			const TCHAR* StatusTag = !T->IsActorTickEnabled()
				                         ? TEXT("TRK-01 // SPLASH")
				                         : (bTerminal ? TEXT("TRK-01 // PITBULL") : TEXT("TRK-01 // LOCK"));

			const FString Lines[4] = {
				StatusTag,
				FString::Printf(TEXT("RNG  %.2f km"), DistKm),
				FString::Printf(TEXT("ALT  %.2f km"), AltKm),
				FString::Printf(TEXT("SPD  %.0f m/s | Vc %.0f"), SpeedMps, ClosingMps)
			};

			const FSlateFontInfo Font        = FCoreStyle::GetDefaultFontStyle("Mono", 8);
			constexpr float      LineHeight  = 13.5f;
			const FVector2D      BaseTextPos = C + FVector2D(36.f, -32.f - (LineHeight * 4.0f) - 3.f);

			for (int32 i = 0; i < 4; ++i)
			{
				const FVector2D LinePos = BaseTextPos + FVector2D(0.f, i * LineHeight);

				FSlateDrawElement::MakeText(
					OutDrawElements,
					LayerId + 3,
					AllottedGeometry.ToPaintGeometry(FVector2f(220.f, 20.f),
					                                 FSlateLayoutTransform(FVector2f(LinePos + ShadowOffset))),
					Lines[i],
					Font,
					ESlateDrawEffect::None,
					ShadowColor
				);

				FSlateDrawElement::MakeText(
					OutDrawElements,
					LayerId + 4,
					AllottedGeometry.ToPaintGeometry(FVector2f(220.f, 20.f), FSlateLayoutTransform(FVector2f(LinePos))),
					Lines[i],
					Font,
					ESlateDrawEffect::None,
					TextColor
				);
			}

			return LayerId + 5;
		}

	private:
		TWeakObjectPtr<const AMissile> Missile;
		TWeakObjectPtr<const AActor>   Target;
	};
}

void UUISubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().OnPreTick().AddUObject(this, &ThisClass::OnSlatePreTick);
	}
}

void UUISubsystem::Deinitialize()
{
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().OnPreTick().RemoveAll(this);
	}
	RemoveHUD();

	Super::Deinitialize();
}

void UUISubsystem::OnSlatePreTick(const float DeltaTime)
{
	const UWorld*        World = GetWorld();
	const UGameInstance* GI    = World ? World->GetGameInstance() : nullptr;
	UGameViewportClient* VC    = GI ? GI->GetGameViewportClient() : nullptr;
	AMissile*            M     = Missile.Get();

	if (!VC || !M)
	{
		RemoveHUD();
		return;
	}

	if (HUDWidget.IsValid() && BuiltForMissile.Get() == M && HUDViewport.Get() == VC)
	{
		UpdateTargetMarker(World, M);
		return;
	}

	RemoveHUD();
	BuildHUD(VC, M);
	UpdateTargetMarker(World, M);
}

void UUISubsystem::RemoveHUD()
{
	UGameViewportClient* VC = HUDViewport.Get();

	if (HUDWidget.IsValid())
	{
		if (VC)
		{
			VC->RemoveViewportWidgetContent(HUDWidget.ToSharedRef());
		}
		HUDWidget.Reset();
	}

	if (TargetMarkerOverlay.IsValid())
	{
		if (VC)
		{
			VC->RemoveViewportWidgetContent(TargetMarkerOverlay.ToSharedRef());
		}
		TargetMarkerOverlay.Reset();
		TargetMarkerBox.Reset();
		TargetRangeTextBlock.Reset();
	}

	HUDViewport.Reset();
	BuiltForMissile.Reset();
}

void UUISubsystem::BuildHUD(UGameViewportClient* Viewport, AMissile* M)
{
	TWeakObjectPtr<UUISubsystem>        WeakThis(this);
	TWeakObjectPtr<UGameViewportClient> WeakVC(Viewport);

	TSharedRef<SWidget> MissilePanel = SimUI::BuildStructPanel(
		M, FMissileConfig::StaticStruct(), &M->GetMutableConfig(), FSimConfigChanged());

	// 1. Simulation Settings panel (ZOrder 10)
	HUDWidget =
		SNew(SBox)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(8.f)
		.Visibility(EVisibility::SelfHitTestInvisible)
		[
			SNew(SBox).WidthOverride(PanelWidth)
			[
				SNew(SBorder).BorderImage(SimUI::PanelBrush()).Padding(0.f)
				[
					SNew(SExpandableArea)
					.AreaTitle(INVTEXT("Simulation Settings"))
					.AreaTitleFont(FCoreStyle::GetDefaultFontStyle("Bold", 10))
					.InitiallyCollapsed(false)
					.AllowAnimatedTransition(false)
					.BorderImage(SimUI::HeaderBrush())
					.BodyBorderImage(SimUI::PanelBrush())
					.HeaderPadding(FMargin(8.f, 6.f))
					.Padding(0.f)
					.BodyContent()
					[
						SNew(SVerticalBox)

						+ SVerticalBox::Slot().AutoHeight().Padding(6.f)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(FMargin(0.f, 0.f, 3.f, 0.f))
							[
								SNew(SButton)
								.HAlign(HAlign_Center)
								.Text(INVTEXT("Launch"))
								.OnClicked_Lambda([WeakThis]()
								{
									if (UUISubsystem* S = WeakThis.Get())
									{
										if (AMissile* Mis = S->Missile.Get())
										{
											Mis->ResetAndReinitialize();
											Mis->SetActorTickEnabled(true);
										}
										if (ATargetAircraft* T = S->Target.Get())
										{
											T->SetActorTickEnabled(true);
										}
									}
									return FReply::Handled();
								})
							]
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(FMargin(3.f, 0.f, 0.f, 0.f))
							[
								SNew(SButton)
								.HAlign(HAlign_Center)
								.Text(INVTEXT("Reset Config"))
								.OnClicked_Lambda([WeakThis]()
								{
									if (UUISubsystem* S = WeakThis.Get())
									{
										AMissile* Mis = S->Missile.Get();
										if (Mis && Mis->InitialConfig)
										{
											Mis->GetMutableConfig() = Mis->InitialConfig->Settings;
											Mis->ResetAndReinitialize();
										}
									}
									return FReply::Handled();
								})
							]
						]

						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SBox)
							.MaxDesiredHeight_Lambda([WeakVC]() -> FOptionalSize
							{
								const UGameViewportClient* V = WeakVC.Get();
								if (V && V->Viewport)
								{
									return FOptionalSize(FMath::Max(200.f,
									                                static_cast<float>(V->Viewport->GetSizeXY().Y) -
									                                ScrollBottomGap));
								}
								return FOptionalSize(700.f);
							})
							[
								SNew(SScrollBox)
								+ SScrollBox::Slot()
								[
									MissilePanel
								]
							]
						]
					]
				]
			]
		];

	// 2. Full-viewport Tactical Target Callout Overlay (added directly so AllottedGeometry matches the full viewport)
	TargetMarkerOverlay = SNew(STargetCalloutOverlay);

	Viewport->AddViewportWidgetContent(HUDWidget.ToSharedRef(), /*ZOrder*/ 10);
	Viewport->AddViewportWidgetContent(TargetMarkerOverlay.ToSharedRef(), /*ZOrder*/ 5);

	HUDViewport     = Viewport;
	BuiltForMissile = M;
}

void UUISubsystem::UpdateTargetMarker(const UWorld* World, const AMissile* M)
{
	if (!TargetMarkerOverlay.IsValid())
	{
		return;
	}

	const AActor* T = Target.IsValid() ? Target.Get() : (M ? M->TargetActor.Get() : nullptr);
	StaticCastSharedPtr<STargetCalloutOverlay>(TargetMarkerOverlay)->SetActors(M, T);
}
