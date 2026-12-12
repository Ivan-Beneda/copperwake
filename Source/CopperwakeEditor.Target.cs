using UnrealBuildTool;

public class CopperwakeEditorTarget : TargetRules
{
    public CopperwakeEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("Copperwake");
    }
}
