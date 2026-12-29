#include "UI/UISubsystem.h"

#include "Camera/CameraActor.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "OrbitCamera.h"
#include "UI/CameraViewSubsystem.h"

#include <imgui.h>

void UUISubsystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	UCameraViewSubsystem* CameraViews = GetWorld()->GetSubsystem<UCameraViewSubsystem>();
	if (!CameraViews) return;

	const ImGui::FScopedContext ScopedContext;
	if (!ScopedContext) return;

	// Draw docking guides only on the window being docked into
	ImGui::GetIO().ConfigDockingTransparentPayload = true;

	DrawMenuBar(*CameraViews); // Before the DockSpace, so the DockSpace sits below it

	const ImGuiID DockSpaceId = ImGui::DockSpaceOverViewport();

	DrawMainPanel(*CameraViews);

	for (ACameraActor* Camera : CameraViews->GetOpenCameras())
	{
		DrawCameraWindow(*CameraViews, *Camera, DockSpaceId);
	}
}

void UUISubsystem::DrawMenuBar(UCameraViewSubsystem& CameraViews) const
{
	if (!ImGui::BeginMainMenuBar()) { return; }

	if (ImGui::BeginMenu("Cameras"))
	{
		// Only iterates actors while the menu is open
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

	ImGui::EndMainMenuBar();
}

void UUISubsystem::DrawMainPanel(UCameraViewSubsystem& CameraViews)
{
	if (ImGui::Begin("Main Panel"))
	{
		if (ImGui::Button("Test Button"))
		{
			if (OnMyUIEvent.IsBound())
				OnMyUIEvent.Broadcast();
		}

		float ResolutionScale = CameraViews.GetResolutionScale();
		if (ImGui::SliderFloat("Camera resolution", &ResolutionScale, 0.25f, 1.f, "%.2f"))
		{
			CameraViews.SetResolutionScale(ResolutionScale);
		}

		ImGui::SliderFloat("Speed", &Speed, 0.f, 10.f);
		ImGui::Checkbox("Show details", &bShowDetails);

		if (ImGui::Button("Click me"))
		{
			++ClickCount;
		}

		if (bShowDetails)
		{
			ImGui::Separator();
			ImGui::Text("Speed: %.2f", Speed);
			ImGui::Text("Clicks: %d", ClickCount);
		}
	}
	ImGui::End();
}

void UUISubsystem::DrawCameraWindow(UCameraViewSubsystem& CameraViews, ACameraActor& Camera, const uint32 DockSpaceId)
{
	// Visible label + stable ID, so ImGui remembers the docking position
	const FString Title = FString::Printf(TEXT("%s###CameraView_%s"),
	                                      *Camera.GetActorNameOrLabel(), *Camera.GetName());

	ImGui::SetNextWindowDockID(DockSpaceId, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(640.f, 360.f), ImGuiCond_FirstUseEver);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));

	bool       bOpen    = true;
	// Begin returns false for collapsed windows and background tabs
	const bool bVisible = ImGui::Begin(TCHAR_TO_UTF8(*Title), &bOpen,
	                                   ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
	ImGui::PopStyleVar();

	if (bVisible && bOpen)
	{
		const ImVec2    Available = ImGui::GetContentRegionAvail();
		const FVector2f Size      = UCameraViewSubsystem::FitToCamera(Camera, FVector2f(Available.x, Available.y));

		if (Size.X >= 8.f && Size.Y >= 8.f)
		{
			const FIntPoint PixelSize(FMath::RoundToInt32(Size.X), FMath::RoundToInt32(Size.Y));

			// Wait for a drag to finish instead of reallocating every frame
			const bool bAllowResize = !ImGui::IsMouseDown(ImGuiMouseButton_Left);

			if (UTexture* Texture = CameraViews.RequestFrame(Camera, PixelSize, bAllowResize))
			{
				const ImVec2 Cursor = ImGui::GetCursorPos();
				const ImVec2 ImagePos(
					Cursor.x + (Available.x - Size.X) * 0.5f,
					Cursor.y + (Available.y - Size.Y) * 0.5f);

				ImGui::SetCursorPos(ImagePos);
				ImGui::Image(Texture, ImVec2(Size.X, Size.Y));

				ImGui::SetCursorPos(ImagePos);
				HandleOrbitInput(Camera, Size);
			}
		}
	}
	ImGui::End();

	if (!bOpen) { CameraViews.Close(Camera); }
}

void UUISubsystem::HandleOrbitInput(ACameraActor& Camera, const FVector2f Size)
{
	AOrbitCamera* OrbitCamera = Cast<AOrbitCamera>(&Camera);
	if (!OrbitCamera)
		return;

	// Covers the image, so dragging orbits instead of moving the window
	ImGui::InvisibleButton("OrbitInput", ImVec2(Size.X, Size.Y));

	const ImGuiIO& IO = ImGui::GetIO();

	// Stays active until the button is released, even outside the window
	if (ImGui::IsItemActive() && (IO.MouseDelta.x != 0.f || IO.MouseDelta.y != 0.f))
	{
		OrbitCamera->AddOrbitInput(FVector2D(IO.MouseDelta.x, IO.MouseDelta.y));
	}

	if (ImGui::IsItemHovered() && IO.MouseWheel != 0.f)
	{
		OrbitCamera->AddZoomInput(IO.MouseWheel);
	}
}
