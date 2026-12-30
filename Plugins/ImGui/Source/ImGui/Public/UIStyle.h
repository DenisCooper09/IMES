#pragma once
// Unreal Engine 5 style theme for every Dear ImGui (1.89.9+) and ImPlot (1.0+) window.
// The style is stored in the ImGui / ImPlot context, so apply it once per context.
// Reapplying with another Scale is fine: sizes are set, not multiplied.
// For the blue gradients, call UIStyle::ApplyGradients() every frame, right after ImGui::Render()
// and before the backend draws. Without that call the same fills are flat blue.
#include <cfloat>
#include "imgui.h"
#include "implot.h"

namespace UIStyle
{
	// Change these to re-skin everything
	const ImVec4 Base(0.082f, 0.082f, 0.082f, 1.0f);       // #151515 title bars, tab strips, plot area
	const ImVec4 Window(0.141f, 0.141f, 0.141f, 1.0f);     // #242424 panels
	const ImVec4 Surface(0.184f, 0.184f, 0.184f, 1.0f);    // #2F2F2F menu bars, table headers, categories
	const ImVec4 Recessed(0.059f, 0.059f, 0.059f, 1.0f);   // #0F0F0F inputs, scrollbar track
	const ImVec4 Raised(0.220f, 0.220f, 0.220f, 1.0f);     // #383838 buttons, selected tab
	const ImVec4 RaisedHot(0.341f, 0.341f, 0.341f, 1.0f);  // #575757 hovered
	const ImVec4 RaisedDown(0.165f, 0.165f, 0.165f, 1.0f); // #2A2A2A pressed
	const ImVec4 Edge(0.298f, 0.298f, 0.298f, 1.0f);       // #4C4C4C outlines of windows, inputs and checkboxes
	const ImVec4 Outline(1.0f, 1.0f, 1.0f, 0.09f);
	const ImVec4 Grid(1.0f, 1.0f, 1.0f, 0.12f);
	const ImVec4 TextMain(0.816f, 0.816f, 0.816f, 1.0f);  // #D0D0D0
	const ImVec4 TextMuted(0.604f, 0.604f, 0.604f, 1.0f); // #9A9A9A
	const ImVec4 Accent(0.149f, 0.733f, 1.000f, 1.0f);    // #26BBFF links, focus, thin lines
	const ImVec4 AccentHot(0.435f, 0.827f, 1.000f, 1.0f); // #6FD3FF
	const ImVec4 Good(0.122f, 0.894f, 0.294f, 1.0f);      // #1FE44B
	const ImVec4 Warning(1.000f, 0.722f, 0.000f, 1.0f);   // #FFB800
	const ImVec4 Danger(1.000f, 0.314f, 0.314f, 1.0f);    // #FF5050
	const ImVec4 Clear(0.0f, 0.0f, 0.0f, 0.0f);

	const ImVec4 Grab(0.125f, 0.408f, 0.722f, 1.0f);    // #2068B8 slider grab: flat, it is too small for a gradient
	const ImVec4 GrabHot(0.165f, 0.471f, 0.800f, 1.0f); // #2A78CC

	// Blue fills. ApplyGradients() finds these exact colours, so keep each one unique.
	const ImVec4 Primary(0.000f, 0.439f, 0.878f, 1.0f);       // #0070E0 main button, ticked checkbox
	const ImVec4 PrimaryHot(0.055f, 0.490f, 0.941f, 1.0f);    // #0E7DF0
	const ImVec4 PrimaryDown(0.000f, 0.314f, 0.627f, 1.0f);   // #0050A0
	const ImVec4 AccentFill(0.055f, 0.329f, 0.639f, 1.0f);    // #0E54A3 progress bar, histograms
	const ImVec4 AccentFillHot(0.071f, 0.376f, 0.722f, 1.0f); // #1260B8
	const ImVec4 Select(0.086f, 0.290f, 0.502f, 1.0f);        // #164A80 selected rows, open menus
	const ImVec4 TitleActive(0.090f, 0.196f, 0.310f, 1.0f);   // #17324F focused title bar

	// Colours ImPlot gives to plot items that do not set their own.
	// Lightness varies as well as hue, so lines stay apart for colour-blind users,
	// and none of them matches Good, Warning or Danger.
	const ImVec4 Series[] = {
		ImVec4(0.17f, 0.73f, 0.98f, 1.0f), // blue
		ImVec4(0.30f, 0.58f, 0.41f, 1.0f), // green
		ImVec4(0.98f, 0.88f, 0.56f, 1.0f), // amber
		ImVec4(0.58f, 0.47f, 0.92f, 1.0f), // violet
		ImVec4(0.99f, 0.61f, 0.46f, 1.0f), // coral
		ImVec4(0.96f, 0.41f, 0.61f, 1.0f), // pink
		ImVec4(0.37f, 0.93f, 0.97f, 1.0f), // cyan
		ImVec4(0.72f, 0.73f, 0.79f, 1.0f), // grey
	};

	inline ImVec4 WithAlpha(const ImVec4& C, const float A) { return ImVec4(C.x, C.y, C.z, A); }

	// Whole pixels only: fractional sizes blur frame edges at scales like 1.25
	inline float  Px(const float V) { return (float)(int)(V + 0.5f); }
	inline ImVec2 Px(const float X, const float Y) { return ImVec2(Px(X), Px(Y)); }
	inline float  Hairline(const float Scale) { return Scale < 2.f ? 1.f : (float)(int)Scale; }

	struct Gradient
	{
		ImVec4 Flat, From, To;
		bool   Horizontal;
	};

	// Shades every filled shape drawn in one of the blue fills above. Call after ImGui::Render().
	inline void ApplyGradients()
	{
		const Gradient Table[] = {
			{Primary, ImVec4(0.00f, 0.44f, 0.88f, 1.f), ImVec4(0.00f, 0.27f, 0.58f, 1.f), false},
			{PrimaryHot, ImVec4(0.05f, 0.49f, 0.95f, 1.f), ImVec4(0.00f, 0.34f, 0.72f, 1.f), false},
			{PrimaryDown, ImVec4(0.00f, 0.24f, 0.50f, 1.f), ImVec4(0.00f, 0.33f, 0.67f, 1.f), false},
			{AccentFill, ImVec4(0.02f, 0.21f, 0.45f, 1.f), ImVec4(0.06f, 0.36f, 0.70f, 1.f), true},
			{AccentFillHot, ImVec4(0.04f, 0.28f, 0.56f, 1.f), ImVec4(0.08f, 0.40f, 0.77f, 1.f), true},
			{Select, ImVec4(0.07f, 0.33f, 0.60f, 1.f), ImVec4(0.09f, 0.22f, 0.36f, 1.f), true},
			{TitleActive, ImVec4(0.03f, 0.31f, 0.60f, 1.f), Base, true},
		};
		const int   Count = IM_ARRAYSIZE(Table);
		const ImU32 Rgb   = ~(ImU32)IM_COL32_A_MASK; // alpha is kept, so fades and disabled items still work
		ImU32       Flat[IM_ARRAYSIZE(Table)];
		for (int i = 0; i < Count; i++) { Flat[i] = ImGui::ColorConvertFloat4ToU32(Table[i].Flat) & Rgb; }

		const auto Shade = [&](ImDrawData* Data)
		{
			if (Data == nullptr) { return; }
			for (int n = 0; n < Data->CmdLists.Size; n++)
			{
				ImVector<ImDrawVert>& V = Data->CmdLists[n]->VtxBuffer;
				for (int i = 0; i < V.Size;)
				{
					const ImU32 Key = V[i].col & Rgb;
					int         g   = 0;
					while (g < Count && Flat[g] != Key) { g++; }
					if (g == Count)
					{
						i++;
						continue;
					}

					// One run of the same colour is one shape
					const bool Across = Table[g].Horizontal;
					int        End    = i;
					float      Lo     = FLT_MAX, Hi = -FLT_MAX;
					for (; End < V.Size && (V[End].col & Rgb) == Key; End++)
					{
						const float P = Across ? V[End].pos.x : V[End].pos.y;
						if (P < Lo) { Lo = P; }
						if (P > Hi) { Hi = P; }
					}
					const ImVec4& A = Table[g].From;
					const ImVec4& B = Table[g].To;
					for (; i < End; i++)
					{
						const float  P = Across ? V[i].pos.x : V[i].pos.y;
						const float  T = Hi > Lo ? (P - Lo) / (Hi - Lo) : 0.f;
						const ImVec4 Mix(A.x + (B.x - A.x) * T, A.y + (B.y - A.y) * T, A.z + (B.z - A.z) * T, 0.f);
						V[i].col = (V[i].col & IM_COL32_A_MASK) | ImGui::ColorConvertFloat4ToU32(Mix);
					}
				}
			}
		};
#ifdef IMGUI_HAS_VIEWPORT
		ImGuiPlatformIO& IO = ImGui::GetPlatformIO(); // includes the main viewport
		for (int i = 0; i < IO.Viewports.Size; i++) { Shade(IO.Viewports[i]->DrawData); }
#else
		Shade(ImGui::GetDrawData());
#endif
	}

	// Blue button for the one main action in a window
	inline bool PrimaryButton(const char* Label, const ImVec2& Size = ImVec2(0.f, 0.f))
	{
		ImGui::PushStyleColor(ImGuiCol_Button, Primary);
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, PrimaryHot);
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, PrimaryDown);
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 1.f, 1.f, 1.f));
		const bool Pressed = ImGui::Button(Label, Size);
		ImGui::PopStyleColor(4);
		return Pressed;
	}

	// Grey Details-panel category. A plain CollapsingHeader shares its colour with selected rows, so it is blue.
	inline bool Category(const char* Label, const ImGuiTreeNodeFlags Flags = ImGuiTreeNodeFlags_DefaultOpen)
	{
		ImGui::PushStyleColor(ImGuiCol_Header, Surface);
		ImGui::PushStyleColor(ImGuiCol_HeaderHovered, Raised);
		ImGui::PushStyleColor(ImGuiCol_HeaderActive, RaisedDown);
		const bool Open = ImGui::CollapsingHeader(Label, Flags);
		ImGui::PopStyleColor(3);
		return Open;
	}

	inline void ApplyImGui(const float Scale = 1.0f)
	{
		ImGuiStyle& S = ImGui::GetStyle();
		ImGui::StyleColorsDark(&S); // sane values for any colour a newer ImGui adds

		// Sizes
		S.WindowPadding        = Px(12.f * Scale, 12.f * Scale);
		S.FramePadding         = Px(9.f * Scale, 5.f * Scale);
		S.ItemSpacing          = Px(8.f * Scale, 7.f * Scale);
		S.ItemInnerSpacing     = Px(6.f * Scale, 5.f * Scale);
		S.CellPadding          = Px(8.f * Scale, 4.f * Scale);
		S.SeparatorTextPadding = Px(12.f * Scale, 4.f * Scale);
		S.IndentSpacing        = Px(18.f * Scale);
		S.ScrollbarSize        = Px(11.f * Scale);
		S.GrabMinSize          = Px(10.f * Scale);

		// Shape
		S.WindowRounding    = Px(4.f * Scale);
		S.ChildRounding     = Px(3.f * Scale);
		S.PopupRounding     = Px(4.f * Scale);
		S.FrameRounding     = Px(4.f * Scale);
		S.GrabRounding      = Px(2.f * Scale);
		S.TabRounding       = Px(4.f * Scale);
		S.ScrollbarRounding = Px(4.f * Scale);

		// Borders and alignment
		S.WindowBorderSize        = Hairline(Scale);
		S.ChildBorderSize         = Hairline(Scale);
		S.PopupBorderSize         = Hairline(Scale);
		S.FrameBorderSize         = Hairline(Scale); // also outlines each ImPlot frame, like an editor panel
		S.TabBorderSize           = 0.f;
		S.SeparatorTextBorderSize = Hairline(Scale);
		S.WindowTitleAlign        = ImVec2(0.f, 0.5f);
		S.SeparatorTextAlign      = ImVec2(0.f, 0.5f);
		S.DisabledAlpha           = 0.45f;

		// Colours
		ImVec4* C                  = S.Colors;
		C[ImGuiCol_Text]           = TextMain;
		C[ImGuiCol_TextDisabled]   = TextMuted;
		C[ImGuiCol_TextSelectedBg] = WithAlpha(Accent, 0.35f);
		C[ImGuiCol_WindowBg]       = Window;
		C[ImGuiCol_ChildBg]        = Clear;
		C[ImGuiCol_PopupBg]        = WithAlpha(Window, 0.99f);
		C[ImGuiCol_Border]         = Edge;
		C[ImGuiCol_BorderShadow]   = Clear;

		C[ImGuiCol_TitleBg]          = Base;
		C[ImGuiCol_TitleBgActive]    = TitleActive;
		C[ImGuiCol_TitleBgCollapsed] = WithAlpha(Base, 0.85f);
		C[ImGuiCol_MenuBarBg]        = Surface;

		C[ImGuiCol_FrameBg]          = Recessed;
		C[ImGuiCol_FrameBgHovered]   = ImVec4(0.09f, 0.09f, 0.09f, 1.f);
		C[ImGuiCol_FrameBgActive]    = ImVec4(0.03f, 0.03f, 0.03f, 1.f);
		C[ImGuiCol_CheckMark]        = ImVec4(1.f, 1.f, 1.f, 1.f);
		C[ImGuiCol_SliderGrab]       = Grab;
		C[ImGuiCol_SliderGrabActive] = GrabHot;

		C[ImGuiCol_Button]        = Raised;
		C[ImGuiCol_ButtonHovered] = RaisedHot;
		C[ImGuiCol_ButtonActive]  = RaisedDown;

		// Selected rows, tree nodes, menu items, plain collapsing headers
		C[ImGuiCol_Header]        = Select;
		C[ImGuiCol_HeaderHovered] = WithAlpha(Accent, 0.22f);
		C[ImGuiCol_HeaderActive]  = PrimaryDown;

		C[ImGuiCol_Separator]         = Outline;
		C[ImGuiCol_SeparatorHovered]  = WithAlpha(Accent, 0.60f);
		C[ImGuiCol_SeparatorActive]   = Accent;
		C[ImGuiCol_ResizeGrip]        = WithAlpha(TextMuted, 0.20f);
		C[ImGuiCol_ResizeGripHovered] = WithAlpha(Accent, 0.60f);
		C[ImGuiCol_ResizeGripActive]  = Accent;

		C[ImGuiCol_ScrollbarBg]          = WithAlpha(Recessed, 0.6f);
		C[ImGuiCol_ScrollbarGrab]        = WithAlpha(TextMuted, 0.50f);
		C[ImGuiCol_ScrollbarGrabHovered] = WithAlpha(TextMuted, 0.75f);
		C[ImGuiCol_ScrollbarGrabActive]  = TextMuted;

		C[ImGuiCol_Tab]        = Clear;
		C[ImGuiCol_TabHovered] = RaisedHot;
#if IMGUI_VERSION_NUM >= 19090
		C[ImGuiCol_TabSelected]               = Raised;
		C[ImGuiCol_TabSelectedOverline]       = Accent;
		C[ImGuiCol_TabDimmed]                 = Clear;
		C[ImGuiCol_TabDimmedSelected]         = Surface;
		C[ImGuiCol_TabDimmedSelectedOverline] = Clear;
#else
		C[ImGuiCol_TabActive]          = Raised;
		C[ImGuiCol_TabUnfocused]       = Clear;
		C[ImGuiCol_TabUnfocusedActive] = Surface;
#endif
#ifdef IMGUI_HAS_DOCK
		C[ImGuiCol_DockingPreview] = WithAlpha(Accent, 0.40f);
		C[ImGuiCol_DockingEmptyBg] = Base;
#endif

		C[ImGuiCol_PlotLines]            = Accent;
		C[ImGuiCol_PlotLinesHovered]     = AccentHot;
		C[ImGuiCol_PlotHistogram]        = AccentFill; // also ProgressBar
		C[ImGuiCol_PlotHistogramHovered] = AccentFillHot;

		C[ImGuiCol_TableHeaderBg]     = Surface;
		C[ImGuiCol_TableBorderStrong] = Base;
		C[ImGuiCol_TableBorderLight]  = Base;
		C[ImGuiCol_TableRowBg]        = Window;
		C[ImGuiCol_TableRowBgAlt]     = ImVec4(1.f, 1.f, 1.f, 0.025f);

		C[ImGuiCol_DragDropTarget] = Accent;
#if IMGUI_VERSION_NUM >= 19100
		C[ImGuiCol_TextLink] = Accent;
#endif
#if IMGUI_VERSION_NUM >= 19200
		C[ImGuiCol_InputTextCursor] = TextMain;
		C[ImGuiCol_TreeLines]       = Outline;
#endif
#if IMGUI_VERSION_NUM >= 19240
		C[ImGuiCol_UnsavedMarker] = Warning;
#endif
#if IMGUI_VERSION_NUM >= 19250
		C[ImGuiCol_DragDropTargetBg] = WithAlpha(Accent, 0.12f);
#endif
#if IMGUI_VERSION_NUM >= 19280
		C[ImGuiCol_CheckboxSelectedBg] = Primary;
#endif
#if IMGUI_VERSION_NUM >= 19140
		C[ImGuiCol_NavCursor] = Accent;
#else
		C[ImGuiCol_NavHighlight] = Accent;
#endif
		C[ImGuiCol_NavWindowingHighlight] = WithAlpha(TextMain, 0.70f);
		C[ImGuiCol_NavWindowingDimBg]     = ImVec4(0.f, 0.f, 0.f, 0.45f);
		C[ImGuiCol_ModalWindowDimBg]      = ImVec4(0.f, 0.f, 0.f, 0.55f);
	}

	inline void ApplyImPlot(const float Scale = 1.0f)
	{
		ImPlotStyle& S = ImPlot::GetStyle();

		S.PlotBorderSize     = Hairline(Scale);
		S.MinorAlpha         = 0.55f; // most labelled ticks are minor ones, so 0 would hide their grid lines
		S.MajorTickLen       = ImVec2(0.f, 0.f);
		S.MinorTickLen       = ImVec2(0.f, 0.f);
		S.MajorGridSize      = ImVec2(Hairline(Scale), Hairline(Scale));
		S.MinorGridSize      = ImVec2(Hairline(Scale), Hairline(Scale));
		S.PlotPadding        = Px(8.f * Scale, 6.f * Scale);
		S.LabelPadding       = Px(6.f * Scale, 4.f * Scale);
		S.LegendPadding      = Px(8.f * Scale, 8.f * Scale);
		S.LegendInnerPadding = Px(8.f * Scale, 6.f * Scale);
		S.LegendSpacing      = Px(8.f * Scale, 3.f * Scale);
		S.MousePosPadding    = Px(8.f * Scale, 6.f * Scale);
		S.AnnotationPadding  = Px(5.f * Scale, 3.f * Scale);
		S.FitPadding         = ImVec2(0.f, 0.12f); // headroom above and below the data

		ImVec4* C                  = S.Colors;
		C[ImPlotCol_FrameBg]       = ImVec4(0.10f, 0.10f, 0.10f, 1.f);
		C[ImPlotCol_PlotBg]        = Base;
		C[ImPlotCol_PlotBorder]    = Outline;
		C[ImPlotCol_LegendBg]      = WithAlpha(Window, 0.94f);
		C[ImPlotCol_LegendBorder]  = Outline;
		C[ImPlotCol_LegendText]    = TextMain;
		C[ImPlotCol_TitleText]     = TextMain;
		C[ImPlotCol_InlayText]     = TextMuted;
		C[ImPlotCol_AxisText]      = TextMuted;
		C[ImPlotCol_AxisGrid]      = Grid;
		C[ImPlotCol_AxisTick]      = Grid;
		C[ImPlotCol_AxisBg]        = Clear;
		C[ImPlotCol_AxisBgHovered] = WithAlpha(Accent, 0.12f);
		C[ImPlotCol_AxisBgActive]  = WithAlpha(Accent, 0.22f);
		C[ImPlotCol_Selection]     = TextMain; // Accent is almost the first series colour
		C[ImPlotCol_Crosshairs]    = WithAlpha(TextMain, 0.45f);

		ImPlotColormap Map = ImPlot::GetColormapIndex("UIStyle");
		if (Map == -1) { Map = ImPlot::AddColormap("UIStyle", Series, IM_ARRAYSIZE(Series)); }
		S.Colormap = Map;
	}

	inline void Apply(const float Scale = 1.0f)
	{
		ApplyImGui(Scale);
		ApplyImPlot(Scale);
	}
}
