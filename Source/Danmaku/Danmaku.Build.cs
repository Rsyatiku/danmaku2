using UnrealBuildTool;

public class Danmaku : ModuleRules
{
	public Danmaku(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"Niagara",
			"UMG",
			"Slate",
			"SlateCore"
		});

		PublicIncludePaths.AddRange(new string[]
		{
			"Danmaku",
			"Danmaku/Player",
			"Danmaku/Game",
			"Danmaku/Projectile",
			"Danmaku/Boss",
			"Danmaku/Boss/Attacks",
			"Danmaku/UI"
		});
	}
}
