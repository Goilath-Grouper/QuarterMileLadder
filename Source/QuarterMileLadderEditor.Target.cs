using UnrealBuildTool;

public class QuarterMileLadderEditorTarget : TargetRules
{
	public QuarterMileLadderEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("QuarterMileLadder");
	}
}
