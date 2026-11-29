using UnrealBuildTool;

public class ExpeditionLog : ModuleRules
{
	public ExpeditionLog(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"AIModule",
			"ProceduralMeshComponent",
			"Slate",
			"SlateCore"
		});
	}
}
