using UnrealBuildTool;

public class MissionDebrief : ModuleRules
{
	public MissionDebrief(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"MissionScenarioRuntime"
		});
	}
}
