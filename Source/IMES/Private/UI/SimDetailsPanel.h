#pragma once

#include "CoreMinimal.h"

DECLARE_DELEGATE(FSimConfigChanged);

namespace SimUI
{
	/**
	 * Draws an editable property grid for a struct. Call every frame, inside an ImGui window.
	 * Returns true if any value changed this frame. OnChanged fires once an edit is finished:
	 * on release for sliders and drags, immediately for checkboxes and enums.
	 */
	bool DrawStructPanel(
		const UScriptStruct*     StructType,
		void*                    StructData,
		const FSimConfigChanged& OnChanged = FSimConfigChanged()
	);
}
