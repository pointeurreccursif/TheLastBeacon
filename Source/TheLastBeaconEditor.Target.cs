using UnrealBuildTool;
public class TheLastBeaconEditorTarget : TargetRules
{
	public TheLastBeaconEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("TheLastBeacon");
	}
}
