using UnrealBuildTool;

public class MTAUnreal : ModuleRules
{
	public MTAUnreal(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicIncludePaths.Add(ModuleDirectory);
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"ApplicationCore",
			"Slate",
			"SlateCore",
			"Json",
			"ProceduralMeshComponent"
		});
	}
}
