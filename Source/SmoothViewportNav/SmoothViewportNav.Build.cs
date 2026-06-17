// Copyright (c) 2026 Vitaly Krysin. Licensed under the MIT License - see LICENSE.
using UnrealBuildTool;

public class SmoothViewportNav : ModuleRules
{
	public SmoothViewportNav(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"Slate",
			"SlateCore",
			"UnrealEd",
			"InteractiveToolsFramework",
			"EditorInteractiveToolsFramework",
		});
	}
}
