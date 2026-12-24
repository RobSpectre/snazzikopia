using UnrealBuildTool;
public class SnazzikopiaEditorTarget : TargetRules
{
    public SnazzikopiaEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.Add("Snazzikopia");
    }
}
