// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class MyRPG : ModuleRules
{
	public MyRPG(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivatePCHHeaderFile = "Public/MyRPG.h";

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "UMG", "DeveloperSettings", "GameplayAbilities", "GameplayTags", "GameplayTasks", "AIModule", "Niagara", "CommonUI", "CommonInput" });

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
			"InputCore"
		});
	}
}
