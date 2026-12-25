using UnrealBuildTool;
public class Snazzikopia : ModuleRules
{
    public Snazzikopia(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // Compile every file by itself. Merged, their short helper names meet, and
        // which files are merged changes with their size and with what git calls
        // modified, so a clean checkout would build something nobody has tested.
        bUseUnity = false;
        // Short names in small scopes hide longer-lived ones here and there. On
        // Windows and older Xcodes the engine would call that an error.
        ShadowVariableWarningLevel = WarningLevel.Off;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "ApplicationCore", "Slate", "SlateCore", "CoreUObject", "Engine", "InputCore", "Json", "ProceduralMeshComponent",
            // Runtime-built static meshes, and the benchmark's thread and draw counters.
            "MeshDescription", "StaticMeshDescription", "RenderCore", "RHI"
        });
    }
}
