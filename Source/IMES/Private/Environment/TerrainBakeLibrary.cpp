#include "Environment/TerrainBakeLibrary.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Async/ParallelFor.h"
#include "Editor.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/ScopedSlowTask.h"
#include "PhysicsEngine/BodySetup.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "UObject/GCObjectScopeGuard.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace TerrainBake
{
	constexpr double EarthRadiusM = 6371000.0;
	const FName      MaterialSlot(TEXT("Terrain"));

	// Read-only during the bake, so worker threads can share it safely.
	struct FHeightmap
	{
		TArray64<uint8> Bytes;
		int32           Res        = 0;
		double          StepM      = 0.0;
		double          HalfSizeM  = 0.0;
		double          MinM       = 0.0;
		double          RangeM     = 0.0;
		bool            bCurvature = false;

		// Takes GLOBAL pixel coordinates, so neighbouring tiles agree on shared edges.
		double HeightM(int32 Px, int32 Py) const
		{
			const uint16* Samples = reinterpret_cast<const uint16*>(Bytes.GetData());
			const int64   Index   = static_cast<int64>(Py) * Res + Px;
			double        H       = MinM + (Samples[Index] / 65535.0) * RangeM;

			if (bCurvature)
			{
				const double X = Px * StepM - HalfSizeM;
				const double Y = Py * StepM - HalfSizeM;
				H              -= (X * X + Y * Y) / (2.0 * EarthRadiusM);
			}
			return H;
		}

		// Central difference, one-sided at the map border.
		FVector3f Normal(int32 Px, int32 Py) const
		{
			const int32 X0 = FMath::Max(Px - 1, 0);
			const int32 X1 = FMath::Min(Px + 1, Res - 1);
			const int32 Y0 = FMath::Max(Py - 1, 0);
			const int32 Y1 = FMath::Min(Py + 1, Res - 1);

			const double DhDx = (HeightM(X1, Py) - HeightM(X0, Py)) / ((X1 - X0) * StepM);
			const double DhDy = (HeightM(Px, Y1) - HeightM(Px, Y0)) / ((Y1 - Y0) * StepM);
			return FVector3f(FVector(-DhDx, -DhDy, 1.0).GetSafeNormal());
		}
	};

	FString TileName(int32 TileX, int32 TileY)
	{
		return FString::Printf(TEXT("SM_Terrain_X%02d_Y%02d"), TileX, TileY);
	}

	// Pure geometry, no UObjects: safe on worker threads.
	void BuildTile(const FHeightmap& Map, int32 TileX, int32 TileY, int32 Quads, FMeshDescription& Mesh)
	{
		FStaticMeshAttributes Attributes(Mesh);
		Attributes.Register();

		const int32 Verts = Quads + 1;
		Mesh.ReserveNewVertices(Verts * Verts);
		Mesh.ReserveNewVertexInstances(Verts * Verts);
		Mesh.ReserveNewTriangles(Quads * Quads * 2);

		TVertexAttributesRef<FVector3f>         Positions = Attributes.GetVertexPositions();
		TVertexInstanceAttributesRef<FVector3f> Normals   = Attributes.GetVertexInstanceNormals();
		TVertexInstanceAttributesRef<FVector2f> UVs       = Attributes.GetVertexInstanceUVs();

		const FPolygonGroupID Group                          = Mesh.CreatePolygonGroup();
		Attributes.GetPolygonGroupMaterialSlotNames()[Group] = MaterialSlot;

		TArray<FVertexInstanceID> Grid;
		Grid.SetNum(Verts * Verts);

		for (int32 Y = 0; Y < Verts; ++Y)
		{
			for (int32 X = 0; X < Verts; ++X)
			{
				const int32 Px = TileX * Quads + X;
				const int32 Py = TileY * Quads + Y;

				const FVertexID Vertex = Mesh.CreateVertex();
				// X and Y are local to the tile, which keeps float precision high.
				Positions[Vertex]      = FVector3f(
					static_cast<float>(X * Map.StepM * 100.0),
					static_cast<float>(Y * Map.StepM * 100.0),
					static_cast<float>(Map.HeightM(Px, Py) * 100.0));

				// Smooth surface: one shared instance per vertex is enough.
				const FVertexInstanceID Instance = Mesh.CreateVertexInstance(Vertex);
				Normals[Instance]                = Map.Normal(Px, Py);
				UVs.Set(Instance, 0, FVector2f(static_cast<float>(X) / Quads, static_cast<float>(Y) / Quads));
				Grid[Y * Verts + X] = Instance;
			}
		}

		for (int32 Y = 0; Y < Quads; ++Y)
		{
			for (int32 X = 0; X < Quads; ++X)
			{
				const FVertexInstanceID V00 = Grid[Y * Verts + X];
				const FVertexInstanceID V10 = Grid[Y * Verts + X + 1];
				const FVertexInstanceID V01 = Grid[(Y + 1) * Verts + X];
				const FVertexInstanceID V11 = Grid[(Y + 1) * Verts + X + 1];

				const FVertexInstanceID A[3] = {V00, V01, V10};
				const FVertexInstanceID B[3] = {V10, V01, V11};
				Mesh.CreateTriangle(Group, A);
				Mesh.CreateTriangle(Group, B);
			}
		}
	}
}
#endif

void UTerrainBakeLibrary::BakeTerrainTiles(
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
	bool                bCurvature,
	bool                bCollision,
	int32               BatchSize)
{
#if WITH_EDITOR
	using namespace TerrainBake;

	// ---- Validate ----
	if (Resolution < 2 || GridCount <= 0 || (Resolution - 1) % GridCount != 0)
	{
		UE_LOG(LogTemp, Error, TEXT("TerrainBake: (Resolution - 1) must be divisible by GridCount."));
		return;
	}
	if (!SaveFolderPath.StartsWith(TEXT("/Game/")))
	{
		UE_LOG(LogTemp, Error, TEXT("TerrainBake: SaveFolderPath must start with /Game/."));
		return;
	}
	if (TotalWorldSizeKm <= 0.0 || MaxHeightMeters <= MinHeightMeters)
	{
		UE_LOG(LogTemp, Error, TEXT("TerrainBake: Invalid world size or height range."));
		return;
	}
	if (FirstTileX < 0 || FirstTileY < 0 || LastTileX >= GridCount || LastTileY >= GridCount
		|| FirstTileX > LastTileX || FirstTileY > LastTileY)
	{
		UE_LOG(LogTemp, Error, TEXT("TerrainBake: Tile range must be within 0..%d."), GridCount - 1);
		return;
	}

	// ---- Load heightmap ----
	FHeightmap Map;
	if (!FFileHelper::LoadFileToArray(Map.Bytes, *RawFilePath))
	{
		UE_LOG(LogTemp, Error, TEXT("TerrainBake: Can't read %s"), *RawFilePath);
		return;
	}
	const int64 ExpectedBytes = static_cast<int64>(Resolution) * Resolution * 2;
	if (Map.Bytes.Num() != ExpectedBytes)
	{
		UE_LOG(LogTemp, Error, TEXT("TerrainBake: File is %lld bytes, expected %lld."),
		       static_cast<int64>(Map.Bytes.Num()), ExpectedBytes);
		return;
	}
	Map.Res        = Resolution;
	Map.StepM      = TotalWorldSizeKm * 1000.0 / (Resolution - 1);
	Map.HalfSizeM  = TotalWorldSizeKm * 500.0;
	Map.MinM       = MinHeightMeters;
	Map.RangeM     = MaxHeightMeters - MinHeightMeters;
	Map.bCurvature = bCurvature;

	if (!Material)
	{
		Material = UMaterial::GetDefaultMaterial(MD_Surface);
	}
	TGCObjectScopeGuard<UMaterialInterface> MaterialGuard(Material);

	// ---- Collect tiles, skipping finished ones ----
	TArray<FIntPoint> Tiles;
	int32             Skipped = 0;
	for (int32 Y = FirstTileY; Y <= LastTileY; ++Y)
	{
		for (int32 X = FirstTileX; X <= LastTileX; ++X)
		{
			if (FPackageName::DoesPackageExist(SaveFolderPath / TileName(X, Y)))
			{
				++Skipped;
			}
			else
			{
				Tiles.Add(FIntPoint(X, Y));
			}
		}
	}

	const int32 Quads = (Resolution - 1) / GridCount;
	BatchSize         = FMath::Max(BatchSize, 1);
	int32 Saved       = 0;
	int32 Failed      = 0;

	FScopedSlowTask SlowTask(Tiles.Num(), FText::FromString(TEXT("Baking terrain tiles...")));
	SlowTask.MakeDialog(true);

	for (int32 Start = 0; Start < Tiles.Num(); Start += BatchSize)
	{
		if (SlowTask.ShouldCancel())
		{
			break;
		}
		const int32 Count = FMath::Min(BatchSize, Tiles.Num() - Start);
		SlowTask.EnterProgressFrame(Count);

		// 1. Geometry, in parallel. Each worker writes only to its own index.
		const double             T0 = FPlatformTime::Seconds();
		TArray<FMeshDescription> Descriptions;
		Descriptions.SetNum(Count);
		ParallelFor(Count, [&](int32 i)
		{
			const FIntPoint Tile = Tiles[Start + i];
			BuildTile(Map, Tile.X, Tile.Y, Quads, Descriptions[i]);
		});

		// 2. UObjects, game thread only.
		const double         T1 = FPlatformTime::Seconds();
		TArray<UStaticMesh*> Meshes;
		for (int32 i = 0; i < Count; ++i)
		{
			const FString Name    = TileName(Tiles[Start + i].X, Tiles[Start + i].Y);
			UPackage*     Package = CreatePackage(*(SaveFolderPath / Name));
			UStaticMesh*  Mesh    = NewObject<UStaticMesh>(Package, *Name, RF_Public | RF_Standalone);

			Mesh->NaniteSettings.bEnabled = true;
			if (bCollision)
			{
				// Complex collision uses the Nanite fallback mesh, so keep it at full detail.
				// Check this in the mesh editor: newer versions also have a Fallback Target setting.
				Mesh->NaniteSettings.FallbackPercentTriangles = 1.0f;
				Mesh->NaniteSettings.FallbackRelativeError    = 0.0f;
			}

			Mesh->GetStaticMaterials().Add(FStaticMaterial(Material, MaterialSlot, MaterialSlot));

			FStaticMeshSourceModel& Source            = Mesh->AddSourceModel();
			Source.BuildSettings.bRecomputeNormals    = false; // keep our seamless normals
			Source.BuildSettings.bRecomputeTangents   = true;
			Source.BuildSettings.bGenerateLightmapUVs = false;

			Mesh->CreateMeshDescription(0, MoveTemp(Descriptions[i]));
			Mesh->CommitMeshDescription(0);

			Mesh->CreateBodySetup();
			if (UBodySetup* Body = Mesh->GetBodySetup())
			{
				// Simple-as-complex with no simple shapes means no collision at all.
				Body->CollisionTraceFlag = bCollision ? CTF_UseComplexAsSimple : CTF_UseSimpleAsComplex;
			}
			Meshes.Add(Mesh);
		}
		Descriptions.Empty();

		// 3. Render data and Nanite. Unreal spreads this over the cores itself.
		const double T2 = FPlatformTime::Seconds();
		UStaticMesh::BatchBuild(Meshes, true);
		FStaticMeshCompilingManager::Get().FinishCompilation(Meshes);

		// 4. Save, one by one.
		const double T3 = FPlatformTime::Seconds();
		for (UStaticMesh* Mesh : Meshes)
		{
			UPackage* Package = Mesh->GetPackage();
			FAssetRegistryModule::AssetCreated(Mesh);
			Package->MarkPackageDirty();

			const FString FileName = FPackageName::LongPackageNameToFilename(
				Package->GetName(), FPackageName::GetAssetPackageExtension());
			FSavePackageArgs Args;
			Args.TopLevelFlags = RF_Public | RF_Standalone;

			if (UPackage::SavePackage(Package, Mesh, *FileName, Args))
			{
				++Saved;
				Mesh->ClearFlags(RF_Standalone); // lets GC free it, it's on disk now
			}
			else
			{
				++Failed;
				UE_LOG(LogTemp, Error, TEXT("TerrainBake: Failed to save %s"), *FileName);
			}
		}
		const double T4 = FPlatformTime::Seconds();

		Meshes.Empty();
		CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);

		UE_LOG(LogTemp, Log, TEXT("TerrainBake: %d tiles | geometry %.2fs | objects %.2fs | build %.2fs | save %.2fs"),
		       Count, T1 - T0, T2 - T1, T3 - T2, T4 - T3);
	}

	UE_LOG(LogTemp, Warning, TEXT("TerrainBake: %d saved, %d failed, %d skipped (already existed)."),
	       Saved, Failed, Skipped);
#endif
}

void UTerrainBakeLibrary::PlaceTerrainTiles(const FString& SaveFolderPath, int32 GridCount, double TotalWorldSizeKm)
{
#if WITH_EDITOR
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World || GridCount <= 0)
	{
		UE_LOG(LogTemp, Error, TEXT("TerrainBake: No editor world, or invalid GridCount."));
		return;
	}

	const double TotalCm = TotalWorldSizeKm * 100000.0;
	const double TileCm  = TotalCm / GridCount;
	int32        Placed  = 0;

	for (int32 Y = 0; Y < GridCount; ++Y)
	{
		for (int32 X = 0; X < GridCount; ++X)
		{
			const FString Name        = TerrainBake::TileName(X, Y);
			const FString PackageName = SaveFolderPath / Name;
			if (!FPackageName::DoesPackageExist(PackageName))
			{
				continue;
			}
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *(PackageName + TEXT(".") + Name));
			if (!Mesh)
			{
				continue;
			}

			const FVector     Location(X * TileCm - TotalCm * 0.5, Y * TileCm - TotalCm * 0.5, 0.0);
			AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(Location, FRotator::ZeroRotator);
			if (!Actor)
			{
				continue;
			}
			Actor->GetStaticMeshComponent()->SetStaticMesh(Mesh);
			Actor->SetActorLabel(Name);
			Actor->SetFolderPath(TEXT("Terrain"));
			++Placed;
		}
	}
	World->MarkPackageDirty();
	UE_LOG(LogTemp, Warning, TEXT("TerrainBake: Placed %d tiles."), Placed);
#endif
}
