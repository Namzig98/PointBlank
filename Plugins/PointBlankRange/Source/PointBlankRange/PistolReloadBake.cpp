#include "PointBlankRange.h"

#if WITH_EDITOR
#include "Animation/AnimSequence.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "UObject/SavePackage.h"

// Offline only. Never overwrite a clip edited in the animation editor.
bool BakeFPPistol(ARangeShooter& Shooter)
{
    const FString Name=TEXT("/Game/FirstPerson/AS_FP_Pistol");
    const FString File=FPaths::ProjectSavedDir()/TEXT("AS_FP_Pistol.uasset");
    if(FPaths::FileExists(File) || Shooter.FirstPersonReloads[0] || !Shooter.TargetMesh || Shooter.ArmBind.IsEmpty()) return false;

    const FReferenceSkeleton& Ref=Shooter.TargetMesh->GetRefSkeleton();
    constexpr int Frames=156;
    TArray<TArray<FTransform>> Keys;
    Shooter.Zoom=false;
    Shooter.SinceShot=1;
    for(int Frame=0;Frame<=Frames;++Frame)
    {
        Shooter.ReloadAge=Shooter.ReloadDuration()*Frame/Frames;
        Shooter.PoseWeapon(0);
        Keys.Add(Shooter.Arms->BoneSpaceTransforms);
    }

    UPackage* Package=CreatePackage(*Name);
    // Build the complete standalone package in memory for the Saved export.
    Package->MarkAsFullyLoaded();
    UAnimSequence* Clip=NewObject<UAnimSequence>(Package,TEXT("AS_FP_Pistol"),RF_Public|RF_Standalone);
    Clip->SetSkeleton(Shooter.TargetMesh->GetSkeleton());
    Clip->SetPreviewMesh(Shooter.TargetMesh);
    IAnimationDataController& Controller=Clip->GetController();
    Controller.InitializeModel();
    Controller.OpenBracket(FText::FromString(TEXT("Bake first-person pistol reload")),false);
    Controller.SetFrameRate(FFrameRate(100,1),false);
    Controller.SetNumberOfFrames(FFrameNumber(Frames),false);
    bool Valid=true;
    const int32 L=Ref.FindBoneIndex("clavicle_l"),R=Ref.FindBoneIndex("clavicle_r");
    for(int I=0;I<Ref.GetRawBoneNum();++I)
    {
        if(I && I!=L && I!=R && !Ref.BoneIsChildOf(I,L) && !Ref.BoneIsChildOf(I,R)) continue;
        const FName Bone=Ref.GetBoneName(I);
        TArray<FVector3f> Position,Scale;
        TArray<FQuat4f> Rotation;
        for(const auto& Key:Keys)
        {
            Position.Add(FVector3f(Key[I].GetTranslation()));
            Scale.Add(FVector3f(Key[I].GetScale3D()));
            FQuat4f Q(Key[I].GetRotation());
            if(!Rotation.IsEmpty()) Q.EnforceShortestArcWith(Rotation.Last());
            Rotation.Add(Q);
        }
        Valid &= Controller.AddBoneCurve(Bone,false) && Controller.SetBoneTrackKeys(Bone,Position,Rotation,Scale,false);
    }
    Controller.NotifyPopulated();
    Controller.CloseBracket(false);
    if(!Valid) return false;
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    return UPackage::SavePackage(Package,Clip,*File,Args);
}

// Sample the final blended chain, including compression and retargeting.
void TracePistolGrip(const ARangeShooter& Shooter,double Phase)
{
    const auto& Ref=Shooter.TargetMesh->GetRefSkeleton();
    TArray<FTransform> Pose=Shooter.Arms->BoneSpaceTransforms;
    for(int I=1;I<Pose.Num();++I) Pose[I]*=Pose[Ref.GetParentIndex(I)];
    const auto Gun=Shooter.Weapon->GetRelativeTransform();
    const auto View=Shooter.Arms->GetRelativeTransform();
    for(int Side:{-1,1})
    {
        auto Bone=[&](const TCHAR* Stem){return Ref.FindBoneIndex(FName(*(FString(Stem)+(Side<0?TEXT("_l"):TEXT("_r")))));};
        FString Line=FString::Printf(TEXT("0 %d %.6f 0 0"),Side,Phase);
        auto Point=[&](FVector P){Line+=FString::Printf(TEXT(" %.4f %.4f %.4f"),P.X,P.Y,P.Z);};
        Point(View.TransformPosition(Pose[Bone(TEXT("hand"))].GetTranslation()));
        Point(View.TransformPosition(Pose[Bone(TEXT("lowerarm"))].GetTranslation()));
        Point(Gun.GetLocation());
        Point(Gun.Rotator().Euler());
        Point(Shooter.Magazine->GetRelativeLocation());
        Point(Shooter.Magazine->GetRelativeRotation().Euler());
        for(const TCHAR* Stem:{TEXT("index_01"),TEXT("middle_01"),TEXT("ring_01"),TEXT("pinky_01"),TEXT("thumb_01")})
        {
            const int I=Bone(Stem);
            if(I<0 || !Pose.IsValidIndex(I+2)) return;
            for(int K=0;K<3;++K) Point(Gun.InverseTransformPosition(View.TransformPosition(Pose[I+K].GetTranslation())));
            const FVector Axis=Shooter.ArmBind[I+2].GetTranslation()-Shooter.ArmBind[I+1].GetTranslation();
            const FVector Tip=Pose[I+2].GetTranslation()+Pose[I+2].GetRotation().RotateVector(
                Shooter.ArmBind[I+2].GetRotation().UnrotateVector(Axis.GetSafeNormal()))*1.85;
            Point(Gun.InverseTransformPosition(View.TransformPosition(Tip)));
        }
        UE_LOG(LogTemp,Display,TEXT("PistolTrace %s"),*Line);
    }
}
#endif
