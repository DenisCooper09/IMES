#include "UI/UISubsystem.h"

#include "Camera/CameraActor.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Missile/Missile.h"
#include "OrbitCamera.h"
#include "SimDetailsPanel.h"
#include "UI/CameraViewSubsystem.h"
#include "UI/TargetCalloutOverlay.h"

#include <imgui.h>
#include <implot.h>
#include <ImGuiContext.h>
#include <ImGuiModule.h>

void UUISubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().OnPreTick().AddUObject(this, &UUISubsystem::FinishFrame);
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

void UUISubsystem::FinishFrame(float)
{
	if (!bFrameReady) { return; }
	bFrameReady = false;

	if (const TSharedPtr<FImGuiContext> Context = ImGuiContextPtr.Pin())
	{
		Context->EndFrame();
	}
}

void UUISubsystem::RouteKeyboard()
{
	ImGuiIO& IO = ImGui::GetIO();

	IO.ConfigFlags &= ~(ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad);

	const bool bTyping = IO.WantTextInput;
	ImGui::SetNextFrameWantCaptureKeyboard(bTyping);

	const bool bClickedUI = IO.WantCaptureMouse
		&& (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsMouseClicked(ImGuiMouseButton_Right));

	if (!bTyping && (bWasTyping || bClickedUI) && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
	bWasTyping = bTyping;
}

void UUISubsystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	UCameraViewSubsystem* CameraViews = GetWorld()->GetSubsystem<UCameraViewSubsystem>();
	if (!CameraViews) { return; }

	const ImGui::FScopedContext ScopedContext;
	if (!ScopedContext) { return; }

	ImGuiContextPtr                                = FImGuiModule::Get().FindOrCreateSessionContext();
	ImGui::GetIO().ConfigDockingTransparentPayload = true;

	RouteKeyboard();
	DrawMenuBar(*CameraViews);

	const ImGuiID DockspaceId = ImGui::DockSpaceOverViewport();

	DrawMainPanel(*CameraViews);
	if (bShowTelemetry) { DrawTelemetryPanel(); }

	for (ACameraActor* Camera : CameraViews->GetOpenCameras())
	{
		DrawCameraWindow(*CameraViews, *Camera, DockspaceId);
	}

	bFrameReady = true;
}

void UUISubsystem::DrawMenuBar(UCameraViewSubsystem& CameraViews)
{
	if (!ImGui::BeginMainMenuBar()) { return; }

	if (ImGui::BeginMenu("Cameras"))
	{
		for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
		{
			ACameraActor& Camera = **It;
			const bool    bOpen  = CameraViews.IsOpen(Camera);

			ImGui::PushID(&Camera);
			if (ImGui::MenuItem(TCHAR_TO_UTF8(*Camera.GetActorNameOrLabel()), nullptr, bOpen))
			{
				if (bOpen) { CameraViews.Close(Camera); }
				else { CameraViews.Open(Camera); }
			}
			ImGui::PopID();
		}
		ImGui::EndMenu();
	}

	if (ImGui::BeginMenu("Windows"))
	{
		ImGui::MenuItem("Telemetry", nullptr, &bShowTelemetry);
		ImGui::EndMenu();
	}

	ImGui::EndMainMenuBar();
}

void UUISubsystem::DrawMainPanel(UCameraViewSubsystem& CameraViews)
{
	if (ImGui::Begin("Main Panel"))
	{
		float ResolutionScale = CameraViews.GetResolutionScale();
		if (ImGui::SliderFloat("Camera resolution", &ResolutionScale, 0.25f, 1.f, "%.2f"))
		{
			CameraViews.SetResolutionScale(ResolutionScale);
		}

		ImGui::Separator();

		static FMissileConfig TestConfig;
		SimUI::DrawStructPanel(FMissileConfig::StaticStruct(), &TestConfig);
	}
	ImGui::End();
}

void UUISubsystem::DrawTelemetryPanel()
{
	if (!ImGui::Begin("Telemetry", &bShowTelemetry))
	{
		ImGui::End();
		return;
	}

	UWorld*           World = GetWorld();
	TArray<AMissile*> ActiveMissiles;
	if (World)
	{
		for (TActorIterator<AMissile> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				ActiveMissiles.Add(*It);
			}
		}
	}

	if (ActiveMissiles.IsEmpty())
	{
		ImGui::TextDisabled("No active missiles in flight.");
		ImGui::End();
		return;
	}

	AMissile* M = SelectedTelemetryMissile.Get();
	if (!IsValid(M))
	{
		M                        = ActiveMissiles.Last();
		SelectedTelemetryMissile = M;
	}
	if (!IsValid(M))
	{
		ImGui::End();
		return;
	}

	// Active missile selector
	if (ImGui::BeginCombo("Active Track", TCHAR_TO_UTF8(*M->GetActorNameOrLabel())))
	{
		for (AMissile* Candidate : ActiveMissiles)
		{
			ImGui::PushID(Candidate);
			const bool bSelected = (M == Candidate);
			if (ImGui::Selectable(TCHAR_TO_UTF8(*Candidate->GetActorNameOrLabel()), bSelected))
			{
				M                        = Candidate;
				SelectedTelemetryMissile = Candidate;
			}
			if (bSelected) { ImGui::SetItemDefaultFocus(); }
			ImGui::PopID();
		}
		ImGui::EndCombo();
	}

	const FMissileState&  State  = M->GetState();
	const FMissileConfig& Config = M->GetConfig();
	const auto&           Telem  = State.Telemetry;
	const auto&           Ctrl   = State.Control;
	const AActor*         Target = M->TargetActor.Get();

	const double SpeedMps = Telem.Airspeed;
	const double Mach     = SpeedMps / 343.0;
	const double AltKm    = Telem.Altitude / 1000.0;
	const double ThrustKn = Telem.CurrentThrust / 1000.0;
	const double AoADeg   = FMath::RadiansToDegrees(Telem.AngleOfAttack);
	const double BetaDeg  = FMath::RadiansToDegrees(Telem.SideslipAngle);

	ImGui::Separator();

	// Compact 2-column numeric telemetry table
	if (ImGui::BeginTable("MissileTelemetry", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV))
	{
		auto Row = [](const char* Label, const FString& Value)
		{
			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);
			ImGui::TextDisabled("%s", Label);
			ImGui::TableSetColumnIndex(1);
			ImGui::TextUnformatted(TCHAR_TO_UTF8(*Value));
		};

		Row("Flight Time", FString::Printf(TEXT("%.2f s"), Telem.FlightTime));
		Row("Airspeed", FString::Printf(TEXT("%.1f m/s (Mach %.2f)"), SpeedMps, Mach));
		Row("Altitude", FString::Printf(TEXT("%.2f km (%.0f m)"), AltKm, Telem.Altitude));
		Row("Thrust", FString::Printf(TEXT("%.1f kN%s"), ThrustKn, Ctrl.bMotorBurned ? TEXT(" [BURNOUT]") : TEXT("")));
		Row("Lateral G", FString::Printf(TEXT("%.1f G (Peak %.1f / %.0f G)"),
		                                 Telem.LateralGForce, M->PeakLateralGForce,
		                                 Config.Airframe.StructuralFailureGForce));
		Row("AoA / Slip", FString::Printf(TEXT("a %.1f deg | b %.1f deg"), AoADeg, BetaDeg));

		if (IsValid(Target))
		{
			const FVector RelPos    = Target->GetActorLocation() - M->GetActorLocation();
			const FVector RelVelMps = (Target->GetVelocity() - M->GetVelocity()) / 100.0;
			const double  RangeKm   = (RelPos.Size() / 100.0) / 1000.0;
			const double  Closing   = -FVector::DotProduct(RelPos.GetSafeNormal(), RelVelMps);

			Row("Slant Range", FString::Printf(TEXT("%.2f km (Vc %.0f m/s)"), RangeKm, Closing));
		}

		if (M->MinimumMissDistance >= 0.0)
		{
			Row("Min Miss Dist", FString::Printf(TEXT("%.2f m"), M->MinimumMissDistance));
		}

		ImGui::EndTable();
	}

	// Full-flight history buffers
	struct FTelemetryHistory
	{
		TWeakObjectPtr<AMissile> Missile;
		double                   LastSampleTime = -1.0;
		bool                     bAutoFit       = true;

		TArray<float> TimeSec;
		TArray<float> SpeedMps;
		TArray<float> AltKm;
		TArray<float> LatG;
		TArray<float> ThrustKn;

		void Reset(AMissile* NewMissile)
		{
			Missile        = NewMissile;
			LastSampleTime = -1.0;
			bAutoFit       = true;
			TimeSec.Reset();
			SpeedMps.Reset();
			AltKm.Reset();
			LatG.Reset();
			ThrustKn.Reset();
		}
	};

	static FTelemetryHistory Hist;
	if (Hist.Missile.Get() != M)
	{
		Hist.Reset(M);
	}

	// Sample at 20 Hz while missile is actively flying
	if (M->IsActorTickEnabled() && (Hist.LastSampleTime < 0.0 || Telem.FlightTime - Hist.LastSampleTime >= 0.05))
	{
		Hist.LastSampleTime = Telem.FlightTime;
		Hist.TimeSec.Add(static_cast<float>(Telem.FlightTime));
		Hist.SpeedMps.Add(static_cast<float>(SpeedMps));
		Hist.AltKm.Add(static_cast<float>(AltKm));
		Hist.LatG.Add(static_cast<float>(Telem.LateralGForce));
		Hist.ThrustKn.Add(static_cast<float>(ThrustKn));
	}

	if (Hist.TimeSec.IsEmpty())
	{
		ImGui::End();
		return;
	}

	ImGui::Separator();
	ImGui::Checkbox("Auto-Fit", &Hist.bAutoFit);
	ImGui::SameLine();
	if (ImGui::SmallButton("Reset Zoom"))
	{
		Hist.bAutoFit = true;
	}
	ImGui::SameLine();
	ImGui::TextDisabled("Shift+Wheel: Zoom | Drag: Pan | Right-Drag: Box");

	const int32           Count     = Hist.TimeSec.Num();
	const ImPlotAxisFlags AxisFlags = Hist.bAutoFit ? ImPlotAxisFlags_AutoFit : ImPlotAxisFlags_None;

	ImPlotInputMap&      InputMap      = ImPlot::GetInputMap();
	const ImPlotInputMap SavedInputMap = InputMap;
	InputMap.Fit                       = ImGuiMouseButton_Middle;
	InputMap.ZoomMod                   = ImGuiMod_Shift;

	// Tighten plot padding so the 4 stacked charts feel crisp and cohesive
	ImPlot::PushStyleVar(ImPlotStyleVar_PlotPadding, ImVec2(6.f, 4.f));
	ImPlot::PushStyleVar(ImPlotStyleVar_LabelPadding, ImVec2(4.f, 2.f));

	constexpr ImPlotSubplotFlags SubplotFlags =
		ImPlotSubplotFlags_LinkAllX | ImPlotSubplotFlags_NoTitle | ImPlotSubplotFlags_NoLegend;

	if (ImPlot::BeginSubplots("##TelemetrySubplots", 4, 1, ImVec2(-1.f, 400.f), SubplotFlags))
	{
		auto DrawRow = [&](
			const char*          PlotId,
			const char*          YLabel,
			const TArray<float>& YData,
			const ImVec4&        Color,
			const bool           bShowXAxis,
			const float*         LimitY = nullptr)
		{
			constexpr ImPlotFlags PlotFlags = ImPlotFlags_NoTitle | ImPlotFlags_NoLegend | ImPlotFlags_NoMenus;
			if (ImPlot::BeginPlot(PlotId, ImVec2(), PlotFlags))
			{
				const ImPlotAxisFlags XFlags = AxisFlags | (bShowXAxis
					                                            ? ImPlotAxisFlags_None
					                                            : ImPlotAxisFlags_NoTickLabels);
				ImPlot::SetupAxes(bShowXAxis ? "Time (s)" : nullptr, YLabel, XFlags, AxisFlags);

				const bool bZoomed = ImGui::GetIO().MouseWheel != 0.f && ImGui::IsKeyDown(ImGuiMod_Shift);
				if (ImPlot::IsPlotHovered() && (bZoomed || ImGui::IsMouseDragging(ImGuiMouseButton_Left)))
				{
					Hist.bAutoFit = false;
				}

				// Subtle translucent fill under the curve
				ImPlotSpec FillSpec;
				FillSpec.FillColor = ImVec4(Color.x, Color.y, Color.z, 0.14f);
				ImPlot::PlotShaded(PlotId, Hist.TimeSec.GetData(), YData.GetData(), Count, 0.0, FillSpec);

				// Crisp main curve
				ImPlotSpec LineSpec;
				LineSpec.LineColor  = Color;
				LineSpec.LineWeight = 2.0f;
				ImPlot::PlotLine(PlotId, Hist.TimeSec.GetData(), YData.GetData(), Count, LineSpec);

				// Optional structural limit reference line
				if (LimitY && Count >= 2)
				{
					const float LimitX[2]   = {Hist.TimeSec[0], Hist.TimeSec.Last()};
					const float LimitVal[2] = {*LimitY, *LimitY};

					ImPlotSpec LimitSpec;
					LimitSpec.LineColor  = ImVec4(1.0f, 0.25f, 0.25f, 0.85f);
					LimitSpec.LineWeight = 1.25f;
					ImPlot::PlotLine("Limit", LimitX, LimitVal, 2, LimitSpec);
				}

				ImPlot::EndPlot();
			}
		};

		DrawRow("##Speed", "Speed (m/s)", Hist.SpeedMps, ImVec4(0.25f, 0.78f, 1.0f, 1.0f), false);
		DrawRow("##Alt", "Alt (km)", Hist.AltKm, ImVec4(0.35f, 0.92f, 0.55f, 1.0f), false);

		const float MaxG = static_cast<float>(Config.Airframe.StructuralFailureGForce);
		DrawRow("##LatG", "Load (G)", Hist.LatG, ImVec4(1.0f, 0.72f, 0.18f, 1.0f), false, &MaxG);

		DrawRow("##Thrust", "Thrust (kN)", Hist.ThrustKn, ImVec4(1.0f, 0.42f, 0.32f, 1.0f), true);

		ImPlot::EndSubplots();
	}

	ImPlot::PopStyleVar(2);
	InputMap = SavedInputMap;

	ImGui::End();
}

void UUISubsystem::DrawCameraWindow(
	UCameraViewSubsystem& CameraViews,
	ACameraActor&         Camera,
	const uint32          DockSpaceId)
{
	const FString Title = FString::Printf(TEXT("%s###CameraView_%s"),
	                                      *Camera.GetActorNameOrLabel(), *Camera.GetName());

	ImGui::SetNextWindowDockID(DockSpaceId, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(640.f, 360.f), ImGuiCond_FirstUseEver);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));

	bool       bOpen    = true;
	const bool bVisible = ImGui::Begin(TCHAR_TO_UTF8(*Title), &bOpen,
	                                   ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
	ImGui::PopStyleVar();

	if (bVisible && bOpen)
	{
		const ImVec2    Available = ImGui::GetContentRegionAvail();
		const FVector2f Size      = UCameraViewSubsystem::FitToCamera(Camera, FVector2f(Available.x, Available.y));

		if (Size.X >= 8.f && Size.Y >= 8.f)
		{
			const ImVec2 Cursor = ImGui::GetCursorPos();
			const ImVec2 ImagePos(
				Cursor.x + (Available.x - Size.X) * 0.5f,
				Cursor.y + (Available.y - Size.Y) * 0.5f);

			ImGui::SetCursorPos(ImagePos);
			HandleOrbitInput(Camera, Size);

			const FIntPoint PixelSize(FMath::RoundToInt32(Size.X), FMath::RoundToInt32(Size.Y));

			if (UTexture* Texture = CameraViews.RequestFrame(Camera, PixelSize))
			{
				ImGui::SetCursorPos(ImagePos);
				ImGui::Image(Texture, ImVec2(Size.X, Size.Y));

				const ImVec2 Min = ImGui::GetItemRectMin();
				const ImVec2 Max = ImGui::GetItemRectMax();
				FTargetCalloutOverlay::Draw(CameraViews, Camera, FVector2f(Min.x, Min.y), FVector2f(Max.x, Max.y));
			}
		}
	}
	ImGui::End();

	if (!bOpen) { CameraViews.Close(Camera); }
}

void UUISubsystem::HandleOrbitInput(ACameraActor& Camera, const FVector2f Size)
{
	AOrbitCamera* OrbitCamera = Cast<AOrbitCamera>(&Camera);
	if (!OrbitCamera) { return; }

	ImGui::InvisibleButton("OrbitInput", ImVec2(Size.X, Size.Y));

	const ImGuiIO& IO = ImGui::GetIO();

	if (ImGui::IsItemActive() && (IO.MouseDelta.x != 0.f || IO.MouseDelta.y != 0.f))
	{
		OrbitCamera->AddOrbitInput(FVector2D(IO.MouseDelta.x, IO.MouseDelta.y));
	}

	if (ImGui::IsItemHovered() && IO.MouseWheel != 0.f)
	{
		OrbitCamera->AddZoomInput(IO.MouseWheel);
	}
}
