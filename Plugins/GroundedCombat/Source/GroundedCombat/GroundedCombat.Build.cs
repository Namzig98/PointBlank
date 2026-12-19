using UnrealBuildTool;
public class GroundedCombat : ModuleRules {
 public GroundedCombat(ReadOnlyTargetRules target):base(target){
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","PhysicsCore","NetCore"});
 }
}
