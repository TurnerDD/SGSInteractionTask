// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class SGSInteractionTaskTarget : TargetRules
{
	public SGSInteractionTaskTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("SGSInteractionTask");
	}
}
