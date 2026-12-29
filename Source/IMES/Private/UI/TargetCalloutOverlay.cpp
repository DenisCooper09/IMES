#include "UI/TargetCalloutOverlay.h"

#include "Camera/CameraActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Missile/Missile.h"
#include "UI/CameraViewSubsystem.h"

#include <imgui.h>

namespace
{
	ImU32 ToImCol(const FLinearColor& C)
	{
		return ImGui::ColorConvertFloat4ToU32(ImVec4(C.R, C.G, C.B, C.A));
	}

	void DrawShadowedPolyline(
		ImDrawList*           DrawList,
		const TArray<ImVec2>& Pts,
		const ImU32           Color,
		const ImU32           ShadowColor,
		const float           Thickness)
	{
		if (Pts.Num() < 2) { return; }

		TArray<ImVec2> ShadowPts;
		ShadowPts.Reserve(Pts.Num());
		for (const ImVec2& P : Pts)
		{
			ShadowPts.Add(ImVec2(P.x + 1.25f, P.y + 1.25f));
		}

		DrawList->AddPolyline(ShadowPts.GetData(), ShadowPts.Num(), ShadowColor, Thickness + 0.75f);
		DrawList->AddPolyline(Pts.GetData(), Pts.Num(), Color, Thickness);
	}
}

void FTargetCalloutOverlay::Draw(
	const UCameraViewSubsystem& CameraViews,
	const ACameraActor&         Camera,
	const FVector2f             Min,
	const FVector2f             Max)
{
	UWorld* World = Camera.GetWorld();
	if (!World) { return; }

	// Group active missiles by unique TargetActor so multiple missiles on one target don't stack overlapping text
	TMap<const AActor*, const AMissile*> ClosestMissilePerTarget;
	TArray<const AActor*>                OrderedTargets;

	for (TActorIterator<AMissile> It(World); It; ++It)
	{
		const AMissile* M = *It;
		const AActor*   T = IsValid(M) ? M->TargetActor.Get() : nullptr;
		if (!IsValid(T)) { continue; }

		if (const AMissile** Existing = ClosestMissilePerTarget.Find(T))
		{
			const double NewDistSq = FVector::DistSquared(M->GetActorLocation(), T->GetActorLocation());
			const double OldDistSq = FVector::DistSquared((*Existing)->GetActorLocation(), T->GetActorLocation());
			if (NewDistSq < OldDistSq)
			{
				*Existing = M;
			}
		}
		else
		{
			ClosestMissilePerTarget.Add(T, M);
			OrderedTargets.Add(T);
		}
	}

	if (OrderedTargets.IsEmpty()) { return; }

	ImDrawList* DrawList = ImGui::GetWindowDrawList();
	DrawList->PushClipRect(ImVec2(Min.X, Min.Y), ImVec2(Max.X, Max.Y), true);

	constexpr float B          = 13.0f;
	constexpr float L          = 5.0f;
	constexpr float D          = 4.5f;
	constexpr float LineHeight = 13.5f;
	const ImU32     ShadowCol  = ToImCol(FLinearColor(0.0f, 0.0f, 0.0f, 0.82f));

	for (int32 TrackIdx = 0; TrackIdx < OrderedTargets.Num(); ++TrackIdx)
	{
		const AActor*   T = OrderedTargets[TrackIdx];
		const AMissile* M = ClosestMissilePerTarget[T];

		const FVector TargetWorldPos = T->GetActorLocation();
		FVector2f     UV;
		if (!CameraViews.ProjectToView(Camera, TargetWorldPos, UV))
		{
			continue;
		}

		const FVector2f C = Min + UV * (Max - Min);

		const FVector RelPosUe   = TargetWorldPos - M->GetActorLocation();
		const double  DistKm     = (RelPosUe.Size() / 100.0) / 1000.0;
		const double  AltKm      = TargetWorldPos.Z / 100000.0;
		const double  SpeedMps   = T->GetVelocity().Size() / 100.0;
		const FVector RelVelMps  = (T->GetVelocity() - M->GetVelocity()) / 100.0;
		const double  ClosingMps = -FVector::DotProduct(RelPosUe.GetSafeNormal(), RelVelMps);

		const bool  bTerminal  = (DistKm <= 15.0);
		const ImU32 PrimaryCol = ToImCol(bTerminal
			                                 ? FLinearColor(1.0f, 0.18f, 0.14f, 0.96f)
			                                 : FLinearColor(1.0f, 0.72f, 0.15f, 0.95f));
		const ImU32 AccentCol = ToImCol(bTerminal
			                                ? FLinearColor(1.0f, 0.45f, 0.35f, 0.85f)
			                                : FLinearColor(1.0f, 0.88f, 0.55f, 0.80f));
		const ImU32 TextCol = ToImCol(bTerminal
			                              ? FLinearColor(1.0f, 0.35f, 0.30f, 0.98f)
			                              : FLinearColor(1.0f, 0.92f, 0.68f, 0.96f));

		// Corner brackets
		DrawShadowedPolyline(DrawList, {
			                     ImVec2(C.X - B, C.Y - B + L), ImVec2(C.X - B, C.Y - B), ImVec2(C.X - B + L, C.Y - B)
		                     }, PrimaryCol, ShadowCol, 1.5f);
		DrawShadowedPolyline(DrawList, {
			                     ImVec2(C.X + B - L, C.Y - B), ImVec2(C.X + B, C.Y - B), ImVec2(C.X + B, C.Y - B + L)
		                     }, PrimaryCol, ShadowCol, 1.5f);
		DrawShadowedPolyline(DrawList, {
			                     ImVec2(C.X + B, C.Y + B - L), ImVec2(C.X + B, C.Y + B), ImVec2(C.X + B - L, C.Y + B)
		                     }, PrimaryCol, ShadowCol, 1.5f);
		DrawShadowedPolyline(DrawList, {
			                     ImVec2(C.X - B + L, C.Y + B), ImVec2(C.X - B, C.Y + B), ImVec2(C.X - B, C.Y + B - L)
		                     }, PrimaryCol, ShadowCol, 1.5f);

		// Center diamond & pip
		DrawShadowedPolyline(DrawList, {
			                     ImVec2(C.X, C.Y - D), ImVec2(C.X + D, C.Y), ImVec2(C.X, C.Y + D), ImVec2(C.X - D, C.Y),
			                     ImVec2(C.X, C.Y - D)
		                     }, AccentCol, ShadowCol, 1.25f);
		DrawShadowedPolyline(DrawList, {ImVec2(C.X - 0.8f, C.Y), ImVec2(C.X + 0.8f, C.Y)}, PrimaryCol, ShadowCol, 2.0f);

		// Leader line
		DrawShadowedPolyline(DrawList, {
			                     ImVec2(C.X + B, C.Y - B),
			                     ImVec2(C.X + 32.f, C.Y - 32.f),
			                     ImVec2(C.X + 190.f, C.Y - 32.f),
			                     ImVec2(C.X + 190.f, C.Y - 38.f)
		                     }, PrimaryCol, ShadowCol, 1.4f);

		// Telemetry text block
		const TCHAR* StateName = !T->IsActorTickEnabled()
			                         ? TEXT("SPLASH")
			                         : (bTerminal ? TEXT("PITBULL") : TEXT("LOCK"));

		const FString Lines[4] = {
			FString::Printf(TEXT("TRK-%02d // %s"), TrackIdx + 1, StateName),
			FString::Printf(TEXT("RNG %.2f km"), DistKm),
			FString::Printf(TEXT("ALT %.2f km"), AltKm),
			FString::Printf(TEXT("SPD %.0f m/s | Vc %.0f"), SpeedMps, ClosingMps)
		};

		const ImVec2 BaseTextPos(C.X + 36.f, C.Y - 32.f - (LineHeight * 4.0f) - 3.f);

		for (int32 i = 0; i < 4; ++i)
		{
			const ImVec2 Pos(BaseTextPos.x, BaseTextPos.y + i * LineHeight);
			const auto   Utf8    = StringCast<UTF8CHAR>(*Lines[i]);
			const char*  TextPtr = reinterpret_cast<const char*>(Utf8.Get());

			DrawList->AddText(ImVec2(Pos.x + 1.25f, Pos.y + 1.25f), ShadowCol, TextPtr);
			DrawList->AddText(Pos, TextCol, TextPtr);
		}
	}

	DrawList->PopClipRect();
}
