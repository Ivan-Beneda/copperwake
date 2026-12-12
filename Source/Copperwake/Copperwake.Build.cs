using UnrealBuildTool;

public class Copperwake : ModuleRules
{
    public Copperwake(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] {
            "Json", "ProceduralMeshComponent", "ImageWrapper", "RenderCore", "RHI",
            "Slate", "SlateCore", "ApplicationCore"
        });
    }
}
