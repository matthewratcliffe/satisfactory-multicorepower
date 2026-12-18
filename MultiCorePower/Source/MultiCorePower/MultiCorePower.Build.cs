using UnrealBuildTool;

public class MultiCorePower : ModuleRules
{
    public MultiCorePower(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "UMG", "FactoryGame", "SML" });
        PublicDependencyModuleNames.AddRange(new[] { "NetCore" });
    }
}
