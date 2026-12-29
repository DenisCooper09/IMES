#pragma once

#include "CoreMinimal.h"

class ACameraActor;
class UCameraViewSubsystem;

class FTargetCalloutOverlay
{
public:
	static void Draw(
		const UCameraViewSubsystem& CameraViews,
		const ACameraActor&         Camera,
		FVector2f                   Min,
		FVector2f                   Max);
};
