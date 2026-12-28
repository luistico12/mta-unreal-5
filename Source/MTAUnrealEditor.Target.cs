using UnrealBuildTool;
using System.Collections.Generic;

public class MTAUnrealEditorTarget : TargetRules
{
	public MTAUnrealEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("MTAUnreal");
	}
}
