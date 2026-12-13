// Bakunawa game module.

using UnrealBuildTool;

public class Bakunawa : ModuleRules
{
	public Bakunawa(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "Niagara", "AnimationCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "RenderCore" });
		PrivateIncludePaths.Add(ModuleDirectory);   // lets Tests/*.cpp include the module headers
	}
}
