using UnrealBuildTool;

public class QuarterMileLadderTarget : TargetRules
{
	public QuarterMileLadderTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("QuarterMileLadder");
	}
}
