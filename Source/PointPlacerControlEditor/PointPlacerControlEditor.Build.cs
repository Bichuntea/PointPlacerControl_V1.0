using UnrealBuildTool;

public class PointPlacerControlEditor : ModuleRules
{
    public PointPlacerControlEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "InputCore",
            "UnrealEd",
            "LevelEditor",
            "ToolMenus",
            "Slate",
            "SlateCore",
            "DesktopPlatform",
            "PropertyEditor",
            "Projects",
            "AssetRegistry"
        });
    }
}
