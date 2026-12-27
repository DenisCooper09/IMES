#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "StructUtils/InstancedStruct.h"
#include "Guidance/Laws/GuidanceLaw.h"
#include "GuidanceConfigData.generated.h"

/**
 * Data asset storing a missile's selected guidance algorithm and its specific tuning parameters.
 */
UCLASS(BlueprintType)
class IMES_API UGuidanceConfigData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guidance",
		meta = (BaseStruct = "/Script/IMES.GuidanceLaw", ExcludeBaseStruct))
	FInstancedStruct GuidanceLaw;

	FGuidanceCommand ComputeGuidance(
		const FMissileState& State,
		const FVector&       TargetPosition,
		const FVector&       TargetVelocity,
		const double         DeltaTime
	) const;
};
