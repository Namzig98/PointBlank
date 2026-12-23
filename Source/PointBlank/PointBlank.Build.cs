using UnrealBuildTool;
public class PointBlank : ModuleRules {
 public PointBlank(ReadOnlyTargetRules target):base(target){
 if (target.bBuildEditor) PrivateDependencyModuleNames.Add("UnrealEd");
 else PrivateDependencyModuleNames.Add("EngineSettings");
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","PhysicsCore","NetCore"});
 }
}
