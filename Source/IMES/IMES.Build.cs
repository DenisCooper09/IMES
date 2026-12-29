// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class IMES : ModuleRules
{
	public IMES(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange([
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"StructUtils",
			"Slate",
			"SlateCore",
			"SlateIM"
		]);

		PrivateDependencyModuleNames.AddRange([
			"PhysicsCore",
			"ImGui",
			"RenderCore",
			"RHI"
		]);

		// Only needed by the terrain baker, which runs in the editor
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange([
				"UnrealEd",
				"AssetRegistry",
				"MeshDescription",
				"StaticMeshDescription"
			]);
		}
	}
}