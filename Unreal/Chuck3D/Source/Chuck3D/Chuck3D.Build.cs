using UnrealBuildTool;
public class Chuck3D : ModuleRules
{
    public Chuck3D(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "HairStrandsCore", "AnimationCore", "RHI", "RenderCore", "ProceduralMeshComponent", "Slate", "SlateCore", "MediaAssets" });
    }
}
