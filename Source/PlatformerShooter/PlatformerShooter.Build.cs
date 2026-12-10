// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class PlatformerShooter : ModuleRules
{
	public PlatformerShooter(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Iron March keeps headers in Public/ and code in Private/.
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PrivateIncludePaths.Add(ModuleDirectory + "/Private");

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "InputCore",
			"EnhancedInput", // keyboard / mouse / controller input
			"AIModule",      // AAIController for the Conscript enemy
			"Niagara",       // muzzle flash and explosion effects
			"AnimationCore"  // two-bone IK for Kade's crouch
		});
	}
}
