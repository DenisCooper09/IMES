#include "UI/UISubsystem.h"

#include <imgui.h>

void UUISubsystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	const ImGui::FScopedContext ScopedContext;
	if (!ScopedContext) { return; }

	ImGui::DockSpaceOverViewport(0, nullptr, ImGuiDockNodeFlags_PassthruCentralNode);

	DrawMainPanel();
}

void UUISubsystem::DrawMainPanel()
{
	if (ImGui::Begin("Main Panel"))
	{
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
