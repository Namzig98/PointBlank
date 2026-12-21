using UnrealBuildTool;
public class PointBlankRange : ModuleRules {
 public PointBlankRange(ReadOnlyTargetRules target):base(target){
 PublicIncludePaths.Add(System.IO.Path.GetFullPath(System.IO.Path.Combine(ModuleDirectory,"../../../GroundedCombat/Source/GroundedCombat")));
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","GroundedCombat","RHI"});
 }
}
