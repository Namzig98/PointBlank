using UnrealBuildTool;
public class PointBlankRange : ModuleRules {
 public PointBlankRange(ReadOnlyTargetRules target):base(target){
 PublicIncludePaths.Add(System.IO.Path.GetFullPath(System.IO.Path.Combine(ModuleDirectory,"../../../GroundedCombat/Source/GroundedCombat")));
 RuntimeDependencies.Add("$(PluginDir)/Resources/Dock04/GuardNS11D1.txt", StagedFileType.UFS);
 RuntimeDependencies.Add("$(PluginDir)/Resources/Dock04/GuardNS11B2.txt", StagedFileType.UFS);
 RuntimeDependencies.Add("$(PluginDir)/Resources/Dock04/*.png", StagedFileType.UFS);
 PrivateDependencyModuleNames.Add("AIModule");
 PrivateDependencyModuleNames.Add("AudioMixer");
 PrivateDependencyModuleNames.AddRange(new[]{"SlateCore","Slate","MoviePlayer","RenderCore"});
 foreach (var Name in new[]{"Garage","Compound-Firefight"})
     RuntimeDependencies.Add("$(ProjectDir)/Docs/Art/Style-B/"+Name+".png", StagedFileType.UFS);
 RuntimeDependencies.Add("$(PluginDir)/Resources/Dock04/HUD/*.png", StagedFileType.UFS);
 // Interface fonts and their licences ship as loose files.
 RuntimeDependencies.Add("$(PluginDir)/Resources/Dock04/Fonts/*.ttf", StagedFileType.NonUFS);
 RuntimeDependencies.Add("$(PluginDir)/Resources/Dock04/Fonts/*.txt", StagedFileType.NonUFS);
 PrivateDependencyModuleNames.Add("UMG");
 PrivateDependencyModuleNames.Add("ImageCore");
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","GroundedCombat","RHI"});
 }
}
