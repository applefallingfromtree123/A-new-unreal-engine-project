using UnrealBuildTool;
using System.Collections.Generic;

public class ExpeditionLogTarget : TargetRules
{
	public ExpeditionLogTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("ExpeditionLog");
	}
}
