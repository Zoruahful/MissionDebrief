using UnrealBuildTool;
using System.Collections.Generic;

public class MissionDebriefTarget : TargetRules
{
	public MissionDebriefTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("MissionDebrief");
	}
}
