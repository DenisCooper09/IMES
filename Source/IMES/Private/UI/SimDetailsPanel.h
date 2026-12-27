#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

struct FSlateBrush;

DECLARE_DELEGATE(FSimConfigChanged);

namespace SimUI
{
	TSharedRef<SWidget> BuildStructPanel(
		UObject*                 Owner,
		const UScriptStruct*     StructType,
		void*                    StructData,
		const FSimConfigChanged& OnChanged
	);

	const FSlateBrush* PanelBrush();
	const FSlateBrush* HeaderBrush();
}
