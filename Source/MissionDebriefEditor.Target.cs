using UnrealBuildTool;
using System.Collections.Generic;

public class MissionDebriefEditorTarget : TargetRules
{
	public MissionDebriefEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("MissionDebrief");
	}
}
