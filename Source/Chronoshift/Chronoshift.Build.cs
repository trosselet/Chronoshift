// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Chronoshift : ModuleRules
{
	public Chronoshift(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"Chronoshift",
			"Chronoshift/Variant_Platforming",
			"Chronoshift/Variant_Platforming/Animation",
			"Chronoshift/Variant_Combat",
			"Chronoshift/Variant_Combat/AI",
			"Chronoshift/Variant_Combat/Animation",
			"Chronoshift/Variant_Combat/Gameplay",
			"Chronoshift/Variant_Combat/Interfaces",
			"Chronoshift/Variant_Combat/UI",
			"Chronoshift/Variant_SideScrolling",
			"Chronoshift/Variant_SideScrolling/AI",
			"Chronoshift/Variant_SideScrolling/Gameplay",
			"Chronoshift/Variant_SideScrolling/Interfaces",
			"Chronoshift/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
