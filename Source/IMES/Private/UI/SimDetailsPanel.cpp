#include "SimDetailsPanel.h"

#include "Curves/CurveFloat.h"
#include "Curves/RichCurve.h"
#include "Math/UnitConversion.h"
#include "UObject/EnumProperty.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectGlobals.h"

#include <imgui.h>
#include <implot.h>

#include <type_traits>

namespace
{
	constexpr float IndentPerLevel = 12.f;
	constexpr float LabelFill      = 0.42f;
	constexpr float ValueFill      = 0.58f;

	constexpr ImU32 RowColor           = IM_COL32(0x26, 0x26, 0x26, 0xFF);
	constexpr ImU32 RowAltColor        = IM_COL32(0x1E, 0x1E, 0x1E, 0xFF);
	constexpr ImU32 HeaderColor        = IM_COL32(0x33, 0x33, 0x33, 0xFF);
	constexpr ImU32 SubHeaderColor     = IM_COL32(0x2B, 0x2B, 0x2B, 0xFF);
	constexpr ImU32 HeaderHoveredColor = IM_COL32(0x3D, 0x3D, 0x3D, 0xFF);
	constexpr ImU32 HeaderActiveColor  = IM_COL32(0x47, 0x47, 0x47, 0xFF);
	constexpr ImU32 LabelColor         = IM_COL32(0xC8, 0xC8, 0xC8, 0xFF);

	// Null-terminated UTF-8, ready to hand to ImGui
	using FUtf8Text = TArray<char>;

	FUtf8Text ToUtf8(const FString& Text)
	{
		const FTCHARToUTF8 Converted(*Text);
		FUtf8Text          Result;
		Result.Append(Converted.Get(), Converted.Length());
		Result.Add('\0');
		return Result;
	}

	struct FEnumEntry
	{
		FUtf8Text Label;
		int64     Value = 0;
	};

	struct FPropUI
	{
		FUtf8Text          Label;
		FUtf8Text          ToolTip; // Empty if there is none
		TOptional<double>  ClampMin,  ClampMax;
		TOptional<double>  SliderMin, SliderMax;
		TArray<FEnumEntry> EnumEntries;
	};

	// -----------------------------------------------------------------------
	// Runtime limits, compiled into every build including Shipping
	// -----------------------------------------------------------------------

	struct FPropInfo
	{
		TOptional<double> Min,       Max;
		TOptional<double> SliderMin, SliderMax;
		const TCHAR*      Unit    = nullptr;
		const TCHAR*      ToolTip = nullptr;
	};

	/** Keys are "Property", or "Struct.Property" when two structs share a property name */
	void FillLimits(TMap<FName, FPropInfo>& T)
	{
		const auto Info = [](
			const TOptional<double>& Min,
			const TOptional<double>& Max,
			const TOptional<double>& SliderMin,
			const TOptional<double>& SliderMax,
			const TCHAR*             Unit    = nullptr,
			const TCHAR*             ToolTip = nullptr)
		{
			FPropInfo I;
			I.Min       = Min;
			I.Max       = Max;
			I.SliderMin = SliderMin;
			I.SliderMax = SliderMax;
			I.Unit      = Unit;
			I.ToolTip   = ToolTip;
			return I;
		};

#include "SimClampTable.inl"
	}

	FString QualifiedName(const FProperty* Prop)
	{
		const UStruct* Owner = Prop->GetOwnerStruct();
		return Owner ? Owner->GetName() + TEXT(".") + Prop->GetName() : Prop->GetName();
	}

	FPropInfo FindLimits(const FProperty* Prop)
	{
		static const TMap<FName, FPropInfo> Limits = []
		{
			TMap<FName, FPropInfo> Table;
			FillLimits(Table);
			return Table;
		}();

		if (const FPropInfo* Found = Limits.Find(FName(*QualifiedName(Prop)))) { return *Found; }
		if (const FPropInfo* Found = Limits.Find(Prop->GetFName())) { return *Found; }
		return FPropInfo();
	}

	// -----------------------------------------------------------------------
	// Property info, built once per property
	// -----------------------------------------------------------------------

#if WITH_EDITOR
	TOptional<double> ReadNumber(const FProperty* Prop, const TCHAR* Key)
	{
		double Value = 0.0;
		if (Prop->HasMetaData(Key) && LexTryParseString(Value, *Prop->GetMetaData(Key)))
		{
			return Value;
		}
		return {};
	}

	FString ReadUnit(const FProperty* Prop)
	{
		// Free text, for units Unreal's own "Units" doesn't know
		if (Prop->HasMetaData(TEXT("DisplayUnit")))
		{
			return Prop->GetMetaData(TEXT("DisplayUnit"));
		}

		for (const TCHAR* Key : {TEXT("Units"), TEXT("ForceUnits")})
		{
			if (Prop->HasMetaData(Key))
			{
				return Prop->GetMetaData(Key);
			}
		}
		return FString();
	}
#endif

	// "Meters" -> "m". Units Unreal doesn't know are shown as written.
	FString DisplayUnit(const FString& Name)
	{
		const TOptional<EUnit> Unit = FUnitConversion::UnitFromString(*Name);
		return Unit.IsSet() ? FString(FUnitConversion::GetUnitDisplayString(Unit.GetValue())) : Name;
	}

	const UEnum* GetPropertyEnum(const FProperty* Prop)
	{
		if (const FEnumProperty* EnumProp = CastField<FEnumProperty>(Prop)) { return EnumProp->GetEnum(); }
		if (const FByteProperty* ByteProp = CastField<FByteProperty>(Prop)) { return ByteProp->GetIntPropertyEnum(); }
		return nullptr;
	}

	TUniquePtr<FPropUI> BuildPropInfo(const FProperty* Prop)
	{
		TUniquePtr<FPropUI> Info = MakeUnique<FPropUI>();

		// The table wins in every build, so the editor behaves exactly like Shipping
		const FPropInfo   Limits  = FindLimits(Prop);
		TOptional<double> UIMin   = Limits.SliderMin;
		TOptional<double> UIMax   = Limits.SliderMax;
		FString           Unit    = Limits.Unit ? FString(Limits.Unit) : FString();
		FString           ToolTip = Limits.ToolTip ? FString(Limits.ToolTip) : FString();
		Info->ClampMin            = Limits.Min;
		Info->ClampMax            = Limits.Max;

#if WITH_EDITOR
		// Metadata only fills gaps. It doesn't exist in packaged builds, so report each gap.
		bool       bEditorOnly = false;
		const auto FillNumber  = [&](TOptional<double>& Value, const TCHAR* Key)
		{
			if (Value.IsSet()) { return; }
			Value       = ReadNumber(Prop, Key);
			bEditorOnly |= Value.IsSet();
		};
		FillNumber(Info->ClampMin, TEXT("ClampMin"));
		FillNumber(Info->ClampMax, TEXT("ClampMax"));
		FillNumber(UIMin, TEXT("UIMin"));
		FillNumber(UIMax, TEXT("UIMax"));

		if (Unit.IsEmpty())
		{
			Unit        = ReadUnit(Prop);
			bEditorOnly |= !Unit.IsEmpty();
		}

		// Without the HasMetaData check, GetToolTipText falls back to the property's name
		if (ToolTip.IsEmpty() && Prop->HasMetaData(TEXT("ToolTip")))
		{
			ToolTip     = Prop->GetToolTipText().ToString();
			bEditorOnly |= !ToolTip.IsEmpty();
		}

		if (bEditorOnly)
		{
			UE_LOG(LogTemp, Warning,
			       TEXT("%s is missing from SimClampTable.inl, so packaged builds lose its limits, unit or tooltip. ")
			       TEXT("Pass its header to gen_clamp_table.py."),
			       *QualifiedName(Prop));
		}
#endif

		Info->SliderMin = UIMin.IsSet() ? UIMin : Info->ClampMin;
		Info->SliderMax = UIMax.IsSet() ? UIMax : Info->ClampMax;

		FString Label = FName::NameToDisplayString(Prop->GetName(), Prop->IsA<FBoolProperty>());
		if (!Unit.IsEmpty()) { Label += FString::Printf(TEXT(" (%s)"), *DisplayUnit(Unit)); }
		if (!ToolTip.IsEmpty()) { Info->ToolTip = ToUtf8(ToolTip); }
		Info->Label = ToUtf8(Label);

		if (const UEnum* Enum = GetPropertyEnum(Prop))
		{
			for (int32 Index = 0; Index < Enum->NumEnums(); ++Index)
			{
				const FString Name = Enum->GetNameStringByIndex(Index);
				if (Name == TEXT("MAX") || Name.EndsWith(TEXT("_MAX"), ESearchCase::CaseSensitive)) { continue; }

				FEnumEntry& Entry = Info->EnumEntries.AddDefaulted_GetRef();
				Entry.Label       = ToUtf8(FName::NameToDisplayString(Name, false));
				Entry.Value       = Enum->GetValueByIndex(Index);
			}
		}
		return Info;
	}

	const FPropUI& GetPropInfo(const FProperty* Prop)
	{
		// Heap-allocated values: references stay valid when nested structs grow the map
		static TMap<const FProperty*, TUniquePtr<FPropUI>> Cache;

#if WITH_EDITOR
		// Live Coding can replace properties, leaving stale pointers behind
		static const FDelegateHandle ReloadHandle = FCoreUObjectDelegates::ReloadCompleteDelegate.AddLambda(
			[](EReloadCompleteReason) { Cache.Empty(); });
#endif

		TUniquePtr<FPropUI>& Info = Cache.FindOrAdd(Prop);
		if (!Info) { Info = BuildPropInfo(Prop); }
		return *Info;
	}

	// -----------------------------------------------------------------------
	// Value widgets. Each returns true if the value changed.
	// bCommitted is set once an edit is finished.
	// -----------------------------------------------------------------------

	template <typename T>
	bool DrawNumber(const ImGuiDataType Type, T& Value, const FPropUI& Info, bool& bCommitted)
	{
		const char* Format = std::is_integral_v<T> ? "%d" : "%.4f";

		// Without this, dragging would round stored values to the displayed precision
		constexpr ImGuiSliderFlags Flags = ImGuiSliderFlags_NoRoundToFormat;

		// ImGui sliders only support half of the type's range
		const double Limit   = static_cast<double>(TNumericLimits<T>::Max()) * 0.5;
		const bool   bSlider = Info.SliderMin.IsSet() && Info.SliderMax.IsSet()
			&& *Info.SliderMin < *Info.SliderMax
			&& *Info.SliderMin >= -Limit && *Info.SliderMax <= Limit;

		const T ClampMin = Info.ClampMin.IsSet() ? static_cast<T>(*Info.ClampMin) : TNumericLimits<T>::Lowest();
		const T ClampMax = Info.ClampMax.IsSet() ? static_cast<T>(*Info.ClampMax) : TNumericLimits<T>::Max();

		T    NewValue = Value;
		bool bEdited;
		if (bSlider)
		{
			const T Min = static_cast<T>(*Info.SliderMin);
			const T Max = static_cast<T>(*Info.SliderMax);
			bEdited     = ImGui::SliderScalar("##Value", Type, &NewValue, &Min, &Max, Format, Flags);
		}
		else
		{
			// Scale the speed with the value, so both 0.5 and 50000 are comfortable to drag
			const float Speed = std::is_integral_v<T>
				                    ? 0.2f
				                    : FMath::Clamp(static_cast<float>(FMath::Abs(static_cast<double>(Value)) * 0.005),
				                                   0.001f, 1.e6f);
			bEdited = ImGui::DragScalar("##Value", Type, &NewValue, Speed,
			                            Info.ClampMin.IsSet() ? &ClampMin : nullptr,
			                            Info.ClampMax.IsSet() ? &ClampMax : nullptr,
			                            Format, Flags);
		}
		bCommitted |= ImGui::IsItemDeactivatedAfterEdit();

		if (!bEdited) { return false; }

		// Typed values (Ctrl+Click) can leave the slider range, but never the clamp range
		NewValue = FMath::Clamp(NewValue, ClampMin, ClampMax);
		if (NewValue == Value) { return false; }

		Value = NewValue;
		return true;
	}

	bool DrawBool(const FBoolProperty* Prop, void* Container, bool& bCommitted)
	{
		bool bValue = Prop->GetPropertyValue_InContainer(Container);
		if (!ImGui::Checkbox("##Value", &bValue)) { return false; }

		Prop->SetPropertyValue_InContainer(Container, bValue);
		bCommitted = true;
		return true;
	}

	bool DrawEnum(const FNumericProperty* Prop, void* ValuePtr, const FPropUI& Info, bool& bCommitted)
	{
		const int64       Current  = Prop->GetSignedIntPropertyValue(ValuePtr);
		const FEnumEntry* Selected = Info.EnumEntries.FindByPredicate(
			[Current](const FEnumEntry& Entry) { return Entry.Value == Current; });

		bool bChanged = false;
		if (ImGui::BeginCombo("##Value", Selected ? Selected->Label.GetData() : "(invalid)"))
		{
			for (const FEnumEntry& Entry : Info.EnumEntries)
			{
				const bool bSelected = &Entry == Selected;
				if (ImGui::Selectable(Entry.Label.GetData(), bSelected) && !bSelected)
				{
					Prop->SetIntPropertyValue(ValuePtr, Entry.Value);
					bCommitted = bChanged = true;
				}
				if (bSelected) { ImGui::SetItemDefaultFocus(); }
			}
			ImGui::EndCombo();
		}
		return bChanged;
	}

	bool IsSupported(const FProperty* Prop)
	{
		return Prop->IsA<FDoubleProperty>() || Prop->IsA<FFloatProperty>() || Prop->IsA<FIntProperty>()
			|| Prop->IsA<FBoolProperty>() || GetPropertyEnum(Prop) != nullptr;
	}

	bool DrawValue(const FProperty* Prop, void* Container, const FPropUI& Info, bool& bCommitted)
	{
		void* ValuePtr = Prop->ContainerPtrToValuePtr<void>(Container);

		if (Prop->IsA<FDoubleProperty>())
		{
			return DrawNumber(ImGuiDataType_Double, *static_cast<double*>(ValuePtr), Info, bCommitted);
		}
		if (Prop->IsA<FFloatProperty>())
		{
			return DrawNumber(ImGuiDataType_Float, *static_cast<float*>(ValuePtr), Info, bCommitted);
		}
		if (Prop->IsA<FIntProperty>())
		{
			return DrawNumber(ImGuiDataType_S32, *static_cast<int32*>(ValuePtr), Info, bCommitted);
		}
		if (const FBoolProperty* BoolProp = CastField<FBoolProperty>(Prop))
		{
			return DrawBool(BoolProp, Container, bCommitted);
		}
		if (const FEnumProperty* EnumProp = CastField<FEnumProperty>(Prop))
		{
			return DrawEnum(EnumProp->GetUnderlyingProperty(), ValuePtr, Info, bCommitted);
		}
		if (const FByteProperty* ByteProp = CastField<FByteProperty>(Prop))
		{
			return DrawEnum(ByteProp, ValuePtr, Info, bCommitted);
		}
		return false;
	}

	// -----------------------------------------------------------------------
	// Curves
	// -----------------------------------------------------------------------

	constexpr float CurveHeight = 160.f;

	struct FCurveRef
	{
		FRichCurve* Curve     = nullptr;
		bool        bIsCurve  = false; // The property is a curve, even if it's an empty reference
		bool        bIsShared = false; // Lives in a curve asset, which other objects may use too
	};

	/** Supports FRuntimeFloatCurve, FRichCurve and UCurveFloat references */
	FCurveRef FindCurve(const FProperty* Prop, void* Container)
	{
		FCurveRef Ref;
		if (const FStructProperty* StructProp = CastField<FStructProperty>(Prop))
		{
			if (StructProp->Struct == FRuntimeFloatCurve::StaticStruct())
			{
				FRuntimeFloatCurve* Value = StructProp->ContainerPtrToValuePtr<FRuntimeFloatCurve>(Container);
				Ref.bIsCurve              = true;
				Ref.bIsShared             = Value->ExternalCurve != nullptr;
				Ref.Curve                 = Ref.bIsShared ? &Value->ExternalCurve->FloatCurve : &Value->EditorCurveData;
			}
			else if (StructProp->Struct == FRichCurve::StaticStruct())
			{
				Ref.bIsCurve = true;
				Ref.Curve    = StructProp->ContainerPtrToValuePtr<FRichCurve>(Container);
			}
		}
		else if (const FObjectProperty* ObjectProp = CastField<FObjectProperty>(Prop))
		{
			if (ObjectProp->PropertyClass && ObjectProp->PropertyClass->IsChildOf(UCurveFloat::StaticClass()))
			{
				UCurveFloat* Asset = Cast<UCurveFloat>(ObjectProp->GetObjectPropertyValue_InContainer(Container));
				Ref.bIsCurve       = true;
				Ref.bIsShared      = true;
				Ref.Curve          = Asset ? &Asset->FloatCurve : nullptr;
			}
		}
		return Ref;
	}

	float KeyGap(const float Time) { return FMath::Max(1.e-3f, FMath::Abs(Time) * 1.e-6f); }

	/** Moves a key without letting it pass its neighbours, so key order never changes */
	bool MoveKey(FRichCurve& Curve, const int32 Index, float Time, float Value, const FPropUI& Info)
	{
		FRichCurveKey& Key = Curve.Keys[Index];

		const float Lo = Index > 0 ? Curve.Keys[Index - 1].Time + KeyGap(Time) : TNumericLimits<float>::Lowest();
		const float Hi = Index + 1 < Curve.Keys.Num()
			                 ? Curve.Keys[Index + 1].Time - KeyGap(Time)
			                 : TNumericLimits<float>::Max();
		Time = Lo <= Hi ? FMath::Clamp(Time, Lo, Hi) : Key.Time;

		if (Info.ClampMin.IsSet()) { Value = FMath::Max(Value, static_cast<float>(*Info.ClampMin)); }
		if (Info.ClampMax.IsSet()) { Value = FMath::Min(Value, static_cast<float>(*Info.ClampMax)); }

		if (Time == Key.Time && Value == Key.Value) { return false; }
		Key.Time  = Time;
		Key.Value = Value;
		Curve.AutoSetTangents();
		return true;
	}

	/** Returns the new key's index, or INDEX_NONE if a key already sits at that time */
	int32 InsertKey(FRichCurve& Curve, const float Time, const float Value, const FPropUI& Info)
	{
		TArray<FRichCurveKey> Keys = Curve.Keys;

		int32 Index = 0;
		while (Index < Keys.Num() && Keys[Index].Time < Time) { ++Index; }

		const float Gap = KeyGap(Time);
		if ((Index > 0 && Time - Keys[Index - 1].Time < Gap) || (Index < Keys.Num() && Keys[Index].Time - Time < Gap))
		{
			return INDEX_NONE;
		}

		FRichCurveKey Key(Time, Value);
		if (Keys.Num() > 0)
		{
			// Match the segment it was added to
			Key.InterpMode = Keys[FMath::Max(Index - 1, 0)].InterpMode;
		}
		Keys.Insert(Key, Index);
		Curve.SetKeys(Keys);
		MoveKey(Curve, Index, Time, Value, Info); // Applies the value clamp
		Curve.AutoSetTangents();
		return Index;
	}

	void RemoveKey(FRichCurve& Curve, const int32 Index)
	{
		TArray<FRichCurveKey> Keys = Curve.Keys;
		Keys.RemoveAt(Index);
		Curve.SetKeys(Keys); // Also refreshes the curve's internal key handles
		Curve.AutoSetTangents();
	}

	struct FCurveBounds
	{
		double MinX = 0.0, MaxX = 1.0, MinY = 0.0, MaxY = 1.0;
	};

	FCurveBounds GetCurveBounds(const FRichCurve& Curve)
	{
		FCurveBounds Bounds;
		if (Curve.Keys.Num() > 0)
		{
			Bounds.MinX = Bounds.MaxX = Curve.Keys[0].Time;
			Bounds.MinY = Bounds.MaxY = Curve.Keys[0].Value;
			for (const FRichCurveKey& Key : Curve.Keys)
			{
				Bounds.MinX = FMath::Min(Bounds.MinX, static_cast<double>(Key.Time));
				Bounds.MaxX = FMath::Max(Bounds.MaxX, static_cast<double>(Key.Time));
				Bounds.MinY = FMath::Min(Bounds.MinY, static_cast<double>(Key.Value));
				Bounds.MaxY = FMath::Max(Bounds.MaxY, static_cast<double>(Key.Value));
			}
		}

		// Margin around the keys. Flat or single-key curves still get a visible range.
		const auto Pad = [](double& Min, double& Max)
		{
			const double Margin = Max > Min ? (Max - Min) * 0.1 : FMath::Max(FMath::Abs(Max) * 0.5, 0.5);
			Min                 -= Margin;
			Max                 += Margin;
		};
		Pad(Bounds.MinX, Bounds.MaxX);
		Pad(Bounds.MinY, Bounds.MaxY);
		return Bounds;
	}

	/** Exact values for the selected key. Clears Selected if the key is deleted. */
	bool DrawKeyEditor(FRichCurve& Curve, int32& Selected, const FPropUI& Info, bool& bCommitted)
	{
		bool                bChanged = false;
		const FRichCurveKey Key      = Curve.Keys[Selected];

		float      Time      = Key.Time;
		float      Value     = Key.Value;
		const auto DrawField = [&](const char* Label, float& Field)
		{
			const float Speed = FMath::Max(FMath::Abs(Field) * 0.005f, 0.001f);
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.6f);
			if (ImGui::DragFloat(Label, &Field, Speed, 0.f, 0.f, "%.4f", ImGuiSliderFlags_NoRoundToFormat))
			{
				bChanged |= MoveKey(Curve, Selected, Time, Value, Info);
			}
			bCommitted |= ImGui::IsItemDeactivatedAfterEdit();
		};
		DrawField("Time", Time);
		DrawField("Value", Value);

		struct FMode
		{
			ERichCurveInterpMode Mode;
			const char*          Label;
		};
		static constexpr FMode Modes[] = {{RCIM_Linear, "Linear"}, {RCIM_Constant, "Constant"}, {RCIM_Cubic, "Cubic"}};

		const char* Preview = "None";
		for (const FMode& Mode : Modes)
		{
			if (Key.InterpMode == Mode.Mode) { Preview = Mode.Label; }
		}

		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.6f);
		if (ImGui::BeginCombo("Interp", Preview))
		{
			for (const FMode& Mode : Modes)
			{
				const bool bSelected = Key.InterpMode == Mode.Mode;
				if (ImGui::Selectable(Mode.Label, bSelected) && !bSelected)
				{
					Curve.Keys[Selected].InterpMode = Mode.Mode;
					Curve.AutoSetTangents();
					bCommitted = bChanged = true;
				}
			}
			ImGui::EndCombo();
		}

		if (ImGui::SmallButton("Delete key"))
		{
			RemoveKey(Curve, Selected);
			Selected   = INDEX_NONE;
			bCommitted = bChanged = true;
		}
		return bChanged;
	}

	bool DrawCurvePlot(FRichCurve& Curve, int32&    Selected, const bool bFit, const FPropUI& Info,
	                   const bool  bReadOnly, bool& bCommitted)
	{
		bool bChanged = false;

		// Double-click adds a key here, and the wheel should keep scrolling the panel
		ImPlotInputMap&      InputMap      = ImPlot::GetInputMap();
		const ImPlotInputMap SavedInputMap = InputMap;
		InputMap.Fit                       = ImGuiMouseButton_Middle;
		InputMap.ZoomMod                   = ImGuiMod_Shift;

		constexpr ImPlotFlags PlotFlags = ImPlotFlags_NoTitle | ImPlotFlags_NoLegend
			| ImPlotFlags_NoMenus | ImPlotFlags_NoBoxSelect;

		if (ImPlot::BeginPlot("##Curve", ImVec2(-1.f, CurveHeight), PlotFlags))
		{
			const FCurveBounds Bounds = GetCurveBounds(Curve);
			ImPlot::SetupAxesLimits(Bounds.MinX, Bounds.MaxX, Bounds.MinY, Bounds.MaxY,
			                        bFit ? ImPlotCond_Always : ImPlotCond_Once);

			// Sample across the visible range, so constant, cubic and extrapolated parts are all exact
			constexpr int32   NumSamples = 256;
			double            Times[NumSamples];
			double            Values[NumSamples];
			const ImPlotRange Visible = ImPlot::GetPlotLimits().X;
			for (int32 Sample = 0; Sample < NumSamples; ++Sample)
			{
				Times[Sample]  = Visible.Min + (Visible.Max - Visible.Min) * Sample / (NumSamples - 1);
				Values[Sample] = Curve.Eval(static_cast<float>(Times[Sample]));
			}
			if (Curve.Keys.Num() > 0)
			{
				ImPlot::PlotLine("Curve", Times, Values, NumSamples);
			}

			// Remember the drag across frames, so releasing the key commits once
			ImGuiStorage* Storage   = ImGui::GetStateStorage();
			const ImGuiID MovedId   = ImGui::GetID("KeyMoved");
			bool          bMoved    = Storage->GetBool(MovedId);
			bool          bAnyHeld  = false;
			bool          bAnyHover = false;
			int32         ToRemove  = INDEX_NONE;

			for (int32 Index = 0; Index < Curve.Keys.Num(); ++Index)
			{
				double Time     = Curve.Keys[Index].Time;
				double Value    = Curve.Keys[Index].Value;
				bool   bClicked = false, bHovered = false, bHeld = false;

				const ImVec4 Color = Index == Selected
					                     ? ImVec4(1.f, 0.7f, 0.1f, 1.f)
					                     : ImVec4(0.85f, 0.85f, 0.85f, 1.f);
				const ImPlotDragToolFlags Flags = ImPlotDragToolFlags_Delayed
					| (bReadOnly ? ImPlotDragToolFlags_NoInputs : ImPlotDragToolFlags_None);

				if (ImPlot::DragPoint(Index, &Time, &Value, Color, 4.f, Flags, &bClicked, &bHovered, &bHeld)
					&& MoveKey(Curve, Index, static_cast<float>(Time), static_cast<float>(Value), Info))
				{
					bMoved = bChanged = true;
				}

				if (bHeld) { Selected = Index; }
				if (bHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) { ToRemove = Index; }
				bAnyHeld  |= bHeld;
				bAnyHover |= bHovered;
			}

			if (bMoved && !bAnyHeld)
			{
				bCommitted = true;
				bMoved     = false;
			}
			Storage->SetBool(MovedId, bMoved);

			if (ToRemove != INDEX_NONE)
			{
				RemoveKey(Curve, ToRemove);
				Selected   = INDEX_NONE;
				bCommitted = bChanged = true;
			}
			else if (!bReadOnly && !bAnyHover && ImPlot::IsPlotHovered()
				&& ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
			{
				const ImPlotPoint Mouse = ImPlot::GetPlotMousePos();
				const int32 NewKey = InsertKey(Curve, static_cast<float>(Mouse.x), static_cast<float>(Mouse.y), Info);
				if (NewKey != INDEX_NONE)
				{
					Selected   = NewKey;
					bCommitted = bChanged = true;
				}
			}
			ImPlot::EndPlot();
		}

		InputMap = SavedInputMap;
		return bChanged;
	}

	// -----------------------------------------------------------------------
	// Layout
	// -----------------------------------------------------------------------

	void DrawToolTip(const FPropUI& Info)
	{
		if (Info.ToolTip.Num() > 0)
		{
			ImGui::SetItemTooltip("%s", Info.ToolTip.GetData());
		}
	}

	bool DrawSectionHeader(const FPropUI& Info, const int32 Depth)
	{
		constexpr ImGuiTreeNodeFlags Flags = ImGuiTreeNodeFlags_DefaultOpen
			| ImGuiTreeNodeFlags_SpanAllColumns | ImGuiTreeNodeFlags_LabelSpanAllColumns;

		ImGui::TableNextRow();
		ImGui::TableSetColumnIndex(0);

		ImGui::PushStyleColor(ImGuiCol_Header, Depth == 0 ? HeaderColor : SubHeaderColor);
		const bool bOpen = Depth == 0
			                   ? ImGui::CollapsingHeader(Info.Label.GetData(), Flags)
			                   : ImGui::TreeNodeEx(Info.Label.GetData(),
			                                       Flags | ImGuiTreeNodeFlags_Framed |
			                                       ImGuiTreeNodeFlags_NoTreePushOnOpen);
		ImGui::PopStyleColor();

		DrawToolTip(Info);
		return bOpen;
	}

	void DrawLabel(const FPropUI& Info)
	{
		ImGui::AlignTextToFramePadding();
		ImGui::PushStyleColor(ImGuiCol_Text, LabelColor);
		ImGui::TextUnformatted(Info.Label.GetData());
		ImGui::PopStyleColor();
		DrawToolTip(Info);
	}

	/** Label and key editor on the left, plot on the right */
	bool DrawCurveRow(const FCurveRef& Ref, const FPropUI& Info, const bool bReadOnly, bool& bCommitted)
	{
		ImGui::TableNextRow();
		ImGui::TableSetColumnIndex(0);
		DrawLabel(Info);

		if (!Ref.Curve)
		{
			ImGui::TableSetColumnIndex(1);
			ImGui::TextDisabled("No curve asset");
			return false;
		}

		FRichCurve&   Curve      = *Ref.Curve;
		ImGuiStorage* Storage    = ImGui::GetStateStorage();
		const ImGuiID SelectedId = ImGui::GetID("SelectedKey");

		int32 Selected = Storage->GetInt(SelectedId, INDEX_NONE);
		if (bReadOnly || Selected >= Curve.Keys.Num()) { Selected = INDEX_NONE; }

		bool       bChanged = false;
		const bool bFit     = ImGui::SmallButton("Fit");
		if (Selected != INDEX_NONE)
		{
			bChanged |= DrawKeyEditor(Curve, Selected, Info, bCommitted);
		}
		else if (bReadOnly)
		{
			ImGui::TextDisabled(Ref.bIsShared ? "Curve asset (read-only)" : "Read-only");
		}
		else
		{
			ImGui::PushTextWrapPos(0.f);
			ImGui::TextDisabled("Double-click: add key\nDrag: move key\nRight-click: delete key");
			ImGui::PopTextWrapPos();
		}

		ImGui::TableSetColumnIndex(1);
		bChanged |= DrawCurvePlot(Curve, Selected, bFit, Info, bReadOnly, bCommitted);

		Storage->SetInt(SelectedId, Selected);
		return bChanged;
	}

	bool DrawStruct(const UScriptStruct* StructType, void* Data, const int32 Depth, const bool bReadOnly,
	                bool&                bCommitted)
	{
		bool bChanged = false;

		for (TFieldIterator<FProperty> It(StructType); It; ++It)
		{
			const FProperty* Prop = *It;
			if (!Prop->HasAnyPropertyFlags(CPF_Edit)) { continue; }

			// VisibleAnywhere and friends
			const bool bPropReadOnly = bReadOnly || Prop->HasAnyPropertyFlags(CPF_EditConst);

			// Before structs: runtime curves are structs too
			if (const FCurveRef Curve = FindCurve(Prop, Data); Curve.bIsCurve)
			{
				ImGui::PushID(Prop);
				bChanged |= DrawCurveRow(Curve, GetPropInfo(Prop), bPropReadOnly || Curve.bIsShared, bCommitted);
				ImGui::PopID();
				continue;
			}

			if (const FStructProperty* StructProp = CastField<FStructProperty>(Prop))
			{
				ImGui::PushID(Prop);
				if (DrawSectionHeader(GetPropInfo(Prop), Depth))
				{
					ImGui::Indent(IndentPerLevel);
					bChanged |= DrawStruct(StructProp->Struct, StructProp->ContainerPtrToValuePtr<void>(Data),
					                       Depth + 1, bPropReadOnly, bCommitted);
					ImGui::Unindent(IndentPerLevel);
				}
				ImGui::PopID();
				continue;
			}

			if (!IsSupported(Prop)) { continue; }

			const FPropUI& Info = GetPropInfo(Prop);

			ImGui::PushID(Prop);
			ImGui::TableNextRow();

			ImGui::TableSetColumnIndex(0);
			DrawLabel(Info);

			ImGui::TableSetColumnIndex(1);
			ImGui::SetNextItemWidth(-FLT_MIN); // Fill the column
			ImGui::BeginDisabled(bPropReadOnly);
			bChanged |= DrawValue(Prop, Data, Info, bCommitted);
			ImGui::EndDisabled();

			ImGui::PopID();
		}
		return bChanged;
	}
}

bool SimUI::DrawStructPanel(const UScriptStruct* StructType, void* StructData, const FSimConfigChanged& OnChanged)
{
	if (!StructType || !StructData) { return false; }

	bool bChanged   = false;
	bool bCommitted = false;

	ImGui::PushStyleColor(ImGuiCol_TableRowBg, RowColor);
	ImGui::PushStyleColor(ImGuiCol_TableRowBgAlt, RowAltColor);
	ImGui::PushStyleColor(ImGuiCol_HeaderHovered, HeaderHoveredColor);
	ImGui::PushStyleColor(ImGuiCol_HeaderActive, HeaderActiveColor);
	ImGui::PushID(StructData); // Two panels can show the same struct type

	constexpr ImGuiTableFlags TableFlags =
		ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_SizingStretchProp;

	if (ImGui::BeginTable("Properties", 2, TableFlags))
	{
		ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthStretch, LabelFill);
		ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, ValueFill);

		bChanged = DrawStruct(StructType, StructData, 0, false, bCommitted);
		ImGui::EndTable();
	}

	ImGui::PopID();
	ImGui::PopStyleColor(4);

	// Fire after drawing, so the callback is free to modify the struct
	if (bCommitted) { OnChanged.ExecuteIfBound(); }

	return bChanged;
}
