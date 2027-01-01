using UnrealBuildTool;

public class Yonderwood : ModuleRules
{
    public Yonderwood(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent"
        });
        PrivateDependencyModuleNames.AddRange(new[] {
            "ApplicationCore", "Json", "SlateCore", "Slate", "AudioMixer"
        });
    }
}
