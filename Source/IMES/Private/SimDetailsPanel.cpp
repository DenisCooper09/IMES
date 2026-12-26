#include "SimDetailsPanel.h"

#include "Brushes/SlateColorBrush.h"
#include "Styling/CoreStyle.h"
#include "UObject/UnrealType.h"
#include "UObject/EnumProperty.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"

namespace
{
	constexpr float IndentPerLevel = 12.f;
	constexpr float LabelFill      = 0.42f;
	constexpr float ValueFill      = 0.58f;

	FLinearColor Hex(const uint8 R, const uint8 G, const uint8 B)
	{
		return FLinearColor::FromSRGBColor(FColor(R, G, B));
	}

	const FSlateBrush* RowBrush(const bool bOdd)
	{
		static const FSlateColorBrush A(Hex(0x26, 0x26, 0x26));
		static const FSlateColorBrush B(Hex(0x1E, 0x1E, 0x1E));
		return bOdd ? &B : &A;
	}

	const FSlateBrush* SubHeaderBrush()
	{
		static const FSlateColorBrush Br(Hex(0x2B, 0x2B, 0x2B));
		return &Br;
	}

	FSlateFontInfo RegularFont() { return FCoreStyle::GetDefaultFontStyle("Regular", 9); }
	FSlateFontInfo BoldFont() { return FCoreStyle::GetDefaultFontStyle("Bold", 9); }

	struct FPropInfo
	{
		TOptional<double> Min,       Max;
		TOptional<double> SliderMin, SliderMax;
		const TCHAR*      Unit = nullptr;
	};

	FPropInfo Info(
		const TOptional<double>& Min,
		const TOptional<double>& Max,
		const TOptional<double>& SMin,
		const TOptional<double>& SMax,
		const TCHAR*             Unit)
	{
		FPropInfo I;
		I.Min       = Min;
		I.Max       = Max;
		I.SliderMin = SMin;
		I.SliderMax = SMax;
		I.Unit      = Unit;
		return I;
	}

	void FillLimits(TMap<FName, FPropInfo>& T)
	{
#include "SimClampTable.inl"
	}

	struct FBuildCtx
	{
		TWeakObjectPtr<>       Owner;
		FSimConfigChanged      OnChanged;
		int32                  RowIndex = 0;
		TMap<FName, FPropInfo> Limits;
	};

	const FPropInfo* FindInfo(const FBuildCtx& Ctx, const FProperty* Prop)
	{
		return Ctx.Limits.Find(Prop->GetFName());
	}

	FString PrettyName(const FBuildCtx& Ctx, const FProperty* Prop)
	{
		FString Name = FName::NameToDisplayString(Prop->GetName(), Prop->IsA<FBoolProperty>());

		if (const FPropInfo* I = FindInfo(Ctx, Prop); I && I->Unit)
		{
			Name += FString::Printf(TEXT(" (%s)"), I->Unit);
		}

		return Name;
	}

	TSharedRef<SWidget> MakeSpin(
		const FPropInfo*        I,
		TFunction<double()>     Get,
		TFunction<void(double)> Set,
		TWeakObjectPtr<>        Owner,
		FSimConfigChanged       OnChanged)
	{
		const TOptional<double> Min       = I ? I->Min : TOptional<double>();
		const TOptional<double> Max       = I ? I->Max : TOptional<double>();
		const TOptional<double> SliderMin = I ? I->SliderMin : TOptional<double>();
		const TOptional<double> SliderMax = I ? I->SliderMax : TOptional<double>();

		auto Dirty = MakeShared<bool>(false);

		return SNew(SSpinBox<double>)
			.Value_Lambda([Owner, Get] { return Owner.IsValid() ? Get() : 0.0; })
			.MinValue(Min)
			.MaxValue(Max)
			.MinSliderValue(SliderMin)
			.MaxSliderValue(SliderMax)
			.MinFractionalDigits(1)
			.MaxFractionalDigits(4)
			.Font(RegularFont())
			.OnValueChanged_Lambda([Owner, Set, Dirty](const double V)
			{
				if (Owner.IsValid())
				{
					Set(V);
					*Dirty = true;
				}
			})
			.OnValueCommitted_Lambda([Owner, Get, Set, Dirty, OnChanged](const double V, ETextCommit::Type)
			{
				if (!Owner.IsValid()) { return; }
				if (!FMath::IsNearlyEqual(Get(), V, 1e-6)) { *Dirty = true; }
				Set(V);
				if (*Dirty)
				{
					*Dirty = false;
					OnChanged.ExecuteIfBound();
				}
			});
	}

	TSharedPtr<SWidget> MakeBool(
		const FBoolProperty* P,
		void*                Data,
		TWeakObjectPtr<>     Owner,
		FSimConfigChanged    OnChanged)
	{
		return SNew(SBox).HAlign(HAlign_Left)
			[
				SNew(SCheckBox)
				.IsChecked_Lambda([Owner, P, Data]
				{
					return Owner.IsValid() && P->GetPropertyValue_InContainer(Data)
						       ? ECheckBoxState::Checked
						       : ECheckBoxState::Unchecked;
				})
				.OnCheckStateChanged_Lambda([Owner, P, Data, OnChanged](const ECheckBoxState S)
				{
					if (!Owner.IsValid()) { return; }
					P->SetPropertyValue_InContainer(Data, S == ECheckBoxState::Checked);
					OnChanged.ExecuteIfBound();
				})
			];
	}

	TSharedPtr<SWidget> MakeEnum(
		const FEnumProperty* P,
		void*                Data,
		TWeakObjectPtr<>     Owner,
		FSimConfigChanged    OnChanged)
	{
		const UEnum*            Enum = P->GetEnum();
		const FNumericProperty* U    = P->GetUnderlyingProperty();
		if (!Enum || !U) { return nullptr; }

		void* Val = P->ContainerPtrToValuePtr<void>(Data);

		auto Names  = MakeShared<TArray<TSharedPtr<FString>>>();
		auto Values = MakeShared<TArray<int64>>();

		const int32 Count = Enum->ContainsExistingMax() ? Enum->NumEnums() - 1 : Enum->NumEnums();
		for (int32 i = 0; i < Count; ++i)
		{
			FString S = Enum->GetNameStringByIndex(i);
			if (int32 Colon; S.FindLastChar(TEXT(':'), Colon)) { S.RightChopInline(Colon + 1); }
			Names->Add(MakeShared<FString>(FName::NameToDisplayString(S, false)));
			Values->Add(Enum->GetValueByIndex(i));
		}
		if (Names->Num() == 0) { return nullptr; }

		auto CurIndex = [U, Val, Values]() -> int32
		{
			const int32 I = Values->IndexOfByKey(U->GetSignedIntPropertyValue(Val));
			return I == INDEX_NONE ? 0 : I;
		};

		return SNew(SComboBox<TSharedPtr<FString>>)
			.OptionsSource(&Names.Get())
			.InitiallySelectedItem((*Names)[CurIndex()])
			.OnGenerateWidget_Lambda([](const TSharedPtr<FString>& S) -> TSharedRef<SWidget>
			{
				return SNew(STextBlock).Text(FText::FromString(*S)).Font(RegularFont());
			})
			.OnSelectionChanged_Lambda(
				[Owner, U, Val, Names, Values, OnChanged](
				const TSharedPtr<FString>& S,
				const ESelectInfo::Type    SelectInfo)
				{
					if (!Owner.IsValid() || !S.IsValid() || SelectInfo == ESelectInfo::Direct) { return; }
					if (const int32 Idx = Names->IndexOfByKey(S); Idx != INDEX_NONE)
					{
						U->SetIntPropertyValue(Val, (*Values)[Idx]);
						OnChanged.ExecuteIfBound();
					}
				})
			[
				SNew(STextBlock)
				.Font(RegularFont())
				.Text_Lambda([Names, CurIndex] { return FText::FromString(*(*Names)[CurIndex()]); })
			];
	}

	TSharedPtr<SWidget> MakeValueWidget(const FBuildCtx& Ctx, FProperty* Prop, void* Data)
	{
		if (const FDoubleProperty* Dp = CastField<FDoubleProperty>(Prop))
		{
			double* V = Dp->ContainerPtrToValuePtr<double>(Data);

			return MakeSpin(
				FindInfo(Ctx, Prop),
				[V] { return *V; },
				[V](const double X) { *V = X; },
				Ctx.Owner,
				Ctx.OnChanged
			);
		}
		if (const FFloatProperty* Fp = CastField<FFloatProperty>(Prop))
		{
			float* V = Fp->ContainerPtrToValuePtr<float>(Data);

			return MakeSpin(
				FindInfo(Ctx, Prop),
				[V] { return static_cast<double>(*V); },
				[V](const double X) { *V = static_cast<float>(X); },
				Ctx.Owner,
				Ctx.OnChanged
			);
		}
		if (const FBoolProperty* Bp = CastField<FBoolProperty>(Prop))
		{
			return MakeBool(Bp, Data, Ctx.Owner, Ctx.OnChanged);
		}
		if (const FEnumProperty* Ep = CastField<FEnumProperty>(Prop))
		{
			return MakeEnum(Ep, Data, Ctx.Owner, Ctx.OnChanged);
		}
		return nullptr;
	}

	TSharedRef<SWidget> MakeRow(
		FBuildCtx&                 Ctx,
		const FString&             Label,
		const TSharedRef<SWidget>& Value,
		const int32                Depth)
	{
		return SNew(SBorder)
			.BorderImage(RowBrush((Ctx.RowIndex++ & 1) != 0))
			.Padding(0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(LabelFill)
				.VAlign(VAlign_Center)
				.Padding(FMargin(8.f + Depth * IndentPerLevel, 4.f, 4.f, 4.f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(Label))
					.Font(RegularFont())
					.ColorAndOpacity(FSlateColor(Hex(0xC8, 0xC8, 0xC8)))
					.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
				]
				+ SHorizontalBox::Slot()
				.FillWidth(ValueFill)
				.VAlign(VAlign_Center)
				.Padding(FMargin(0.f, 3.f, 8.f, 3.f))
				[
					Value
				]
			];
	}

	TSharedRef<SWidget> BuildStruct(FBuildCtx& Ctx, const UScriptStruct* StructType, void* Data, const int32 Depth)
	{
		TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);

		for (TFieldIterator<FProperty> It(StructType); It; ++It)
		{
			FProperty* Prop = *It;
			if (!Prop->HasAnyPropertyFlags(CPF_Edit)) { continue; }

			if (const FStructProperty* SP = CastField<FStructProperty>(Prop))
			{
				void* Inner = SP->ContainerPtrToValuePtr<void>(Data);

				Box->AddSlot().AutoHeight()
				   .Padding(FMargin(Depth * IndentPerLevel, Depth == 0 ? 4.f : 2.f, 0.f, 0.f))
				[
					SNew(SExpandableArea)
					.AreaTitle(FText::FromString(PrettyName(Ctx, Prop)))
					.AreaTitleFont(Depth == 0 ? BoldFont() : RegularFont())
					.InitiallyCollapsed(false)
					.AllowAnimatedTransition(false)
					.BorderImage(Depth == 0 ? SimUI::HeaderBrush() : SubHeaderBrush())
					.BodyBorderImage(RowBrush(true))
					.HeaderPadding(FMargin(6.f, 4.f))
					.Padding(0.f)
					.BodyContent()
					[
						BuildStruct(Ctx, SP->Struct, Inner, Depth + 1)
					]
				];
				continue;
			}

			if (TSharedPtr<SWidget> Value = MakeValueWidget(Ctx, Prop, Data))
			{
				Box->AddSlot().AutoHeight()
				[
					MakeRow(Ctx, PrettyName(Ctx, Prop), Value.ToSharedRef(), Depth)
				];
			}
		}
		return Box;
	}
}

const FSlateBrush* SimUI::PanelBrush()
{
	static const FSlateColorBrush Br(Hex(0x1A, 0x1A, 0x1A));
	return &Br;
}

const FSlateBrush* SimUI::HeaderBrush()
{
	static const FSlateColorBrush Br(Hex(0x33, 0x33, 0x33));
	return &Br;
}

TSharedRef<SWidget> SimUI::BuildStructPanel(
	UObject*                 Owner,
	const UScriptStruct*     StructType,
	void*                    StructData,
	const FSimConfigChanged& OnChanged)
{
	if (!StructType || !StructData)
	{
		return SNullWidget::NullWidget;
	}

	FBuildCtx Ctx;
	Ctx.Owner     = Owner;
	Ctx.OnChanged = OnChanged;
	FillLimits(Ctx.Limits);

	return BuildStruct(Ctx, StructType, StructData, 0);
}
	