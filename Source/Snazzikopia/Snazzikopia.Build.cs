using UnrealBuildTool;
public class Snazzikopia : ModuleRules
{
    public Snazzikopia(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "ApplicationCore", "Slate", "SlateCore", "CoreUObject", "Engine", "InputCore", "Json", "ProceduralMeshComponent"
        });
    }
}
