using UnrealBuildTool;

// Build settings for the packaged game.
public class DualityTarget : TargetRules
{
	public DualityTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Duality");
	}
}
