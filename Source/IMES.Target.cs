// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Linq;

public static class SimClampTable
{
	// Relative to Source/IMES. Folders work too.
	private static readonly string[] ConfigHeaders =
	[
		@"Public\Missile\MissileConfigData.h"
	];

	private const string Output = @"Private\UI\SimClampTable.inl";

	public static void AddBuildStep(TargetRules Target)
	{
		const string Python = @"""$(EngineDir)\Binaries\ThirdParty\Python3\Win64\python.exe""";
		const string Script = @"""$(ProjectDir)\Tools\gen_clamp_table.py""";

		// The output file must come last
		var Files = string.Join(" ",
			ConfigHeaders.Append(Output).Select(File => $@"""$(ProjectDir)\Source\IMES\{File}"""));

		Target.PreBuildSteps.Add($"{Python} -I {Script} {Files}");
	}
}

public class IMESTarget : TargetRules
{
	public IMESTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.AddRange(["IMES"]);
		SimClampTable.AddBuildStep(this);
	}
}