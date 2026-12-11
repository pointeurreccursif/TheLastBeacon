using UnrealBuildTool;
public class TheLastBeaconTarget : TargetRules
{
	public TheLastBeaconTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("TheLastBeacon");
	}
}
