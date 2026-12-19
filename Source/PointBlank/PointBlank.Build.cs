using UnrealBuildTool;
public class PointBlank : ModuleRules {
 public PointBlank(ReadOnlyTargetRules target):base(target){
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","PhysicsCore","NetCore"});
 }
}
