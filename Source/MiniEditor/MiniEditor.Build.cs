using UnrealBuildTool;

public class MiniEditor : ModuleRules
{
	public MiniEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateDependencyModuleNames.AddRange(new[]
		{
			"Mini", "Core", "CoreUObject", "Engine", "GameplayTags", "InputCore",
			"Slate", "SlateCore", "UnrealEd", "ToolMenus", "WorkspaceMenuStructure", "LevelEditor"
		});
	}
}
