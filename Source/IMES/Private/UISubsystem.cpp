#include "UISubsystem.h"
#include "SimDetailsPanel.h"

#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SButton.h"

namespace
{
	constexpr float PanelWidth      = 440.f;
	constexpr float ScrollBottomGap = 120.f;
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

// Only (re)builds when the missile or viewport changes. Nothing is rebuilt per frame.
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
		return;
	}

	RemoveHUD();
	BuildHUD(VC, M);
}

void UUISubsystem::RemoveHUD()
{
	if (HUDWidget.IsValid())
	{
		if (UGameViewportClient* VC = HUDViewport.Get())
		{
			VC->RemoveViewportWidgetContent(HUDWidget.ToSharedRef());
		}
		HUDWidget.Reset();
	}
	HUDViewport.Reset();
	BuiltForMissile.Reset();
}

void UUISubsystem::BuildHUD(UGameViewportClient* Viewport, AMissile* M)
{
	TWeakObjectPtr<UUISubsystem>        WeakThis(this);
	TWeakObjectPtr<UGameViewportClient> WeakVC(Viewport);

	// Config edits are read live by the sim. Hook a callback here if it caches derived values,
	// e.g. FSimConfigChanged::CreateWeakLambda(M, [M]() { M->ResetAndReinitialize(); })
	TSharedRef<SWidget> MissilePanel = SimUI::BuildStructPanel(
		M, FMissileConfig::StaticStruct(), &M->GetMutableConfig(), FSimConfigChanged());

	// Target config / telemetry: add more SimUI::BuildStructPanel(...) calls in the scroll box below.

	HUDWidget =
		SNew(SBox)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(8.f)
		.Visibility(EVisibility::SelfHitTestInvisible) // clicks outside the panel pass through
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

						// ---- action bar ----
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

						// ---- scrollable details (height follows the viewport) ----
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

	Viewport->AddViewportWidgetContent(HUDWidget.ToSharedRef(), /*ZOrder*/ 10);

	HUDViewport     = Viewport;
	BuiltForMissile = M;
}
