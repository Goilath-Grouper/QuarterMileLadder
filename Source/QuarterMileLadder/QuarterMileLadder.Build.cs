using UnrealBuildTool;

public class QuarterMileLadder : ModuleRules
{
	public QuarterMileLadder(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bUseUnity = false;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "ProceduralMeshComponent", "AudioMixer", "AudioExtensions", "SignalProcessing", "HTTP" });
	}
}
