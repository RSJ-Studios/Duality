using UnrealBuildTool;

// Build settings for running the project inside the Unreal Editor.
public class DualityEditorTarget : TargetRules
{
	public DualityEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Duality");
	}
}
