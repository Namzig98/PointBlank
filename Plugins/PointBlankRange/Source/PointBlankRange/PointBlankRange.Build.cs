using UnrealBuildTool;
public class PointBlankRange : ModuleRules {
 public PointBlankRange(ReadOnlyTargetRules target):base(target){
 PublicIncludePaths.Add(System.IO.Path.GetFullPath(System.IO.Path.Combine(ModuleDirectory,"../../../GroundedCombat/Source/GroundedCombat")));
 RuntimeDependencies.Add("$(PluginDir)/Resources/Dock04/*.png", StagedFileType.UFS);
 PrivateDependencyModuleNames.Add("AIModule");
 PrivateDependencyModuleNames.Add("AudioMixer");
 PrivateDependencyModuleNames.Add("SlateCore");
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","GroundedCombat","RHI"});
 }
}
