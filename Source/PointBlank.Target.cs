using UnrealBuildTool;
public class PointBlankTarget : TargetRules {
 public PointBlankTarget(TargetInfo target):base(target){
 Type=TargetType.Game;
 DefaultBuildSettings=BuildSettingsVersion.V8;
 IncludeOrderVersion=EngineIncludeOrderVersion.Unreal5_9;
 ExtraModuleNames.Add("PointBlank");
 }
}
