#include "UISubsystem.h"
#include "SlateIM.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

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

	Super::Deinitialize();
}

void UUISubsystem::OnSlatePreTick(const float DeltaTime)
{
	const UWorld*        World        = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;

	if (!GameInstance || !GameInstance->GetGameViewportClient())
	{
		return;
	}

	if (SlateIM::BeginViewportRoot(TEXT("SimViewportHUD"), GameInstance->GetGameViewportClient()))
	{
		SlateIM::HAlign(HAlign_Left);
		SlateIM::VAlign(VAlign_Top);
		SlateIM::BeginBorder(TEXT("ToolPanel.GroupBorder"));
		{
			if (SlateIM::Button(bShowHUD ? TEXT("<< Collapse") : TEXT(">> Simulation Settings")))
			{
				bShowHUD = !bShowHUD;
			}

			if (bShowHUD)
			{
				if (SlateIM::Button(TEXT("Launch")))
				{
					if (ATargetAircraft* T = Target.Get())
					{
						T->SetActorTickEnabled(true);
						if (AMissile* M = Missile.Get())
						{
							M->SetActorTickEnabled(true);
						}
					}
				}

				// ---------- Target parameters ----------
				if (ATargetAircraft* T = Target.Get())
				{
					SlateIM::Text(TEXT("Speed (m/s)"));
					SlateIM::SpinBox(T->Speed, 0.0, 1000.0); // ClampMin = 0

					// Enum -> combo box
					const UEnum*    ManeuverEnum = StaticEnum<ETargetManeuver>();
					TArray<FString> Items;
					for (int32 i = 0; i < ManeuverEnum->NumEnums() - 1; ++i) // skip hidden _MAX
					{
						Items.Add(ManeuverEnum->GetDisplayNameTextByIndex(i).ToString());
					}
					int32 Selected = ManeuverEnum->GetIndexByValue(static_cast<int64>(T->ManeuverType));
					SlateIM::Text(TEXT("Maneuver"));
					if (SlateIM::ComboBox(Items, Selected)) // verify signature
					{
						T->ManeuverType = static_cast<ETargetManeuver>(ManeuverEnum->GetValueByIndex(Selected));
					}

					SlateIM::Text(TEXT("Turn Rate (deg/s)"));
					SlateIM::SpinBox(T->TurnRateDegPerSec, -180.0, 180.0);

					SlateIM::Text(TEXT("Weave Frequency (Hz)"));
					SlateIM::SpinBox(T->WeaveFrequency, 0.05, 5.0); // ClampMin = 0.05

					SlateIM::CheckBox(T->bDrawFlightTrail); // verify; label via params
					SlateIM::Text(TEXT("Draw Flight Trail"));
				}
				else
				{
					SlateIM::Text(TEXT("No target"));
				}

				// ---------- Telemetry graph ----------
				constexpr int32 MaxSamples = 100;
				TelemetryHistory.Add(DeltaTime * 1000.0);
				if (TelemetryHistory.Num() > MaxSamples)
				{
					TelemetryHistory.RemoveAt(0, TelemetryHistory.Num() - MaxSamples);
				}

				SlateIM::MinWidth(300.f);
				SlateIM::MinHeight(100.f);
				SlateIM::BeginGraph();
				{
					SlateIM::FGraphLineValuesParams Params;
					Params.ViewRange     = FDoubleRange(0.0, 33.0);
					Params.LineColor     = FLinearColor::Green;
					Params.LineThickness = 2.0f;
					SlateIM::GraphLine(TelemetryHistory, Params);
				}
				SlateIM::EndGraph();
			}
		}
		SlateIM::EndBorder();
	}

	SlateIM::EndRoot();
}
