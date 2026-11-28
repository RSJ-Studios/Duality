using UnrealBuildTool;

// Lists the engine modules our game code uses.
// Add a module name here when you start using a new engine system.
public class Duality : ModuleRules
{
	public Duality(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput", // controller + keyboard/mouse input
			"AIModule",      // enemy and companion AI
			"UMG"            // menus and HUD widgets
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore"
		});

		// Lets code include files by folder, e.g. #include "Combat/StatsComponent.h"
		PublicIncludePaths.Add(ModuleDirectory);
	}
}
