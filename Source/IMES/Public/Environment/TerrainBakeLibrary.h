#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TerrainBakeLibrary.generated.h"

class UMaterialInterface;

UCLASS()
class UTerrainBakeLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Bakes tiles [FirstTileX..LastTileX] x [FirstTileY..LastTileY] (inclusive) to Nanite meshes.
	 * Tiles whose asset already exists are skipped, so a cancelled bake can be resumed.
	 * Use a different SaveFolderPath whenever you change any setting.
	 *
	 * @param RawFilePath   Headerless 16-bit little-endian square heightmap, row 0 = north
	 * @param Resolution    Samples per side, e.g. 12289
	 * @param SaveFolderPath Must start with /Game/
	 * @param GridCount     Tiles per side. (Resolution - 1) must be divisible by it
	 */
	UFUNCTION(BlueprintCallable, Category = "Terrain Bake")
	static void BakeTerrainTiles(
		const FString&      RawFilePath,
		int32               Resolution,
		const FString&      SaveFolderPath,
		int32               GridCount,
		double              TotalWorldSizeKm,
		double              MinHeightMeters,
		double              MaxHeightMeters,
		int32               FirstTileX,
		int32               FirstTileY,
		int32               LastTileX,
		int32               LastTileY,
		UMaterialInterface* Material,
		bool                bCurvature = false,
		bool                bCollision = false,
		int32               BatchSize  = 16);

	/** Places every baked tile it finds into the open level. The map centre is at the world origin. */
	UFUNCTION(BlueprintCallable, Category = "Terrain Bake")
	static void PlaceTerrainTiles(const FString& SaveFolderPath, int32 GridCount, double TotalWorldSizeKm);
};
