using UnrealBuildTool;

public class CopperwakeTarget : TargetRules
{
    public CopperwakeTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("Copperwake");
    }
}
