using UnrealBuildTool;

public class Yonderwood : ModuleRules
{
    public Yonderwood(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "ApplicationCore", "InputCore",
            "ProceduralMeshComponent", "Json", "SlateCore", "Slate", "AudioMixer"
        });
    }
}
