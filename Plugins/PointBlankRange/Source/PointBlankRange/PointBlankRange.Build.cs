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
 // Reuse the approved illustrations in place, without duplicating the sources.
 foreach (var Name in new[]{"Garage","Compound-Firefight"})
     RuntimeDependencies.Add("$(ProjectDir)/Docs/Art/Style-B/"+Name+".png", StagedFileType.UFS);
 foreach (var Layer in new[]{"Backpack","Equipment","Glass","CashTile","Hatch","Tab","Lockbox","Vicinity"})
     RuntimeDependencies.Add("$(PluginDir)/Resources/Dock04/Proof/"+Layer+".png", StagedFileType.UFS);
 RuntimeDependencies.Add("$(PluginDir)/Resources/Dock04/Garage/*.png", StagedFileType.UFS);
 RuntimeDependencies.Add("$(PluginDir)/Resources/Dock04/Combat/*.png", StagedFileType.UFS);
 PrivateDependencyModuleNames.Add("UMG");
 PrivateDependencyModuleNames.Add("ImageCore");
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","GroundedCombat","RHI"});
 }
}
