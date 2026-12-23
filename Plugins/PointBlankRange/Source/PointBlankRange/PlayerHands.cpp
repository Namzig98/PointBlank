#include "PointBlankRange.h"
#include "SceneFinish.h"
#include "HandFits.h"
#include "Camera/CameraComponent.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimAttributes.h"
#include "BonePose.h"
#include "Misc/ConfigCacheIni.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

void ARangeShooter::SetupHands()
{
    auto* Mesh=TargetMesh.Get();
    if(!Mesh) return;
    Arms->SetSkinnedAssetAndUpdate(Mesh,true);
    Arms->SetRelativeLocationAndRotation(FVector(-23,0,-164),FRotator(0,-90,0));
    auto* Fabric=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/RangeWeapons/M_RangeGlove.M_RangeGlove"));
    Fabric=SceneFinish::Material(TEXT("GloveDetail"),Fabric);
    for(int I=0;Fabric && I<Arms->GetNumMaterials();++I)
    {
        auto* M=UMaterialInstanceDynamic::Create(Fabric,Arms);
        M->SetVectorParameterValue("Color",I?FLinearColor(.007f,.009f,.012f):FLinearColor(.014f,.018f,.023f));
        Arms->SetMaterial(I,M);
    }
    const auto& Skeleton=Mesh->GetRefSkeleton();
    ArmBind=Skeleton.GetRefBonePose();
    for(int I=1;I<ArmBind.Num();++I) ArmBind[I]*=ArmBind[Skeleton.GetParentIndex(I)];

    // Resolve once, never while firing or scrubbing a reload.
    const TCHAR* Keys[]={TEXT("Pistol"),TEXT("Compact"),TEXT("Rifle")};
    for(int Slot=0;Slot<3;++Slot)
    {
        FString Path;
        if(!GConfig->GetString(TEXT("PointBlank.FirstPersonReload"),Keys[Slot],Path,GGameIni)
            || Path.IsEmpty() || Path==TEXT("None")) continue;
        UAnimSequence* Clip=Cast<UAnimSequence>(FSoftObjectPath(Path).TryLoad());
        if(!Clip || !Clip->GetSkeleton() || Clip->GetSkeleton()!=Mesh->GetSkeleton()
            || Clip->GetAdditiveAnimType()!=AAT_None || !(Clip->GetPlayLength()>0.f) || Clip->GetNumberOfSampledKeys()<2)
        {
            UE_LOG(LogTemp,Warning,TEXT("First-person reload %s rejected %s; using procedural hands"),Keys[Slot],*Path);
            continue;
        }
        FirstPersonReloads[Slot]=Clip;
        UE_LOG(LogTemp,Display,TEXT("First-person reload %s loaded %s"),Keys[Slot],*Path);
    }
    if(FirstPersonReloads[0] || FirstPersonReloads[1] || FirstPersonReloads[2])
    {
        for(FName Root:{FName("clavicle_l"),FName("clavicle_r")})
        {
            const int32 Parent=Skeleton.FindBoneIndex(Root);
            if(Parent==INDEX_NONE) continue;
            for(int32 I=Parent;I<Skeleton.GetNum();++I)
                if(I==Parent || Skeleton.BoneIsChildOf(I,Parent)) ReloadArmBones.Add(I);
        }
    }
}

namespace
{
struct FGripPose
{
    FVector Knuckle;
    FQuat Frame;
    static FGripPose Make(const FHandFit& Fit)
    {
        return {Fit.Anchor,FRotationMatrix::MakeFromXZ(Fit.Forward,Fit.Up).ToQuat()};
    }
    FGripPose ToView(const FTransform& Space) const
    {
        return {Space.TransformPosition(Knuckle),Space.GetRotation()*Frame};
    }
};
}

void ARangeShooter::PoseHands(double T,const FTransform& ReloadReference)
{
    if(ArmBind.IsEmpty() || !Arms->GetSkinnedAsset()) return;
    auto& Local=Arms->BoneSpaceTransforms;
    if(Local.Num()!=ArmBind.Num()) return;
    const auto& Ref=Arms->GetSkinnedAsset()->GetRefSkeleton().GetRefBonePose();
    // Restore even the twist and clavicle bones the procedural solver never
    // writes. This also handles slot changes and cancelled reloads.
    for(int32 I:ReloadArmBones) Local[I]=Ref[I];
    const UAnimSequence* Clip=FirstPersonReloads[Caliber];
    const FBoneContainer& Bones=Arms->RequiredBones;
    const double Weight=Clip && !ReloadArmBones.IsEmpty() && Bones.IsValid() &&
        Bones.GetCompactPoseNumBones()==Local.Num() ?
        FMath::SmoothStep(0.,.12,T)*(1.-FMath::SmoothStep(.86,1.,T)) : 0.;
    if(Weight<1.) PoseProceduralHands(T);
    if(Weight>0.)
    {
        FMemMark Mark(FMemStack::Get());
        FCompactPose Pose;
        Pose.SetBoneContainer(&Bones);
        FBlendedCurve Curve;
        Curve.InitFrom(Bones);
        UE::Anim::FStackAttributeContainer Attributes;
        FAnimationPoseData Data(Pose,Curve,Attributes);
        const double Seconds=T*Clip->GetPlayLength();
        Clip->GetAnimationPose(Data,FAnimExtractContext(Seconds));
        // Follow only the difference from the baked gun path (ADS exit,
        // locomotion and recoil). Apply once at each branch root.
        const FTransform Delta=ReloadReference.Inverse()*Weapon->GetRelativeTransform();
        const auto& RefSkeleton=Arms->GetSkinnedAsset()->GetRefSkeleton();
        for(FName Root:{FName("clavicle_l"),FName("clavicle_r")})
        {
            const int32 I=RefSkeleton.FindBoneIndex(Root);
            if(I==INDEX_NONE) continue;
            const FTransform Parent=ArmBind[RefSkeleton.GetParentIndex(I)]*Arms->GetRelativeTransform();
            FTransform& Shoulder=Pose[FCompactPoseBoneIndex(I)];
            Shoulder=(Shoulder*Parent*Delta).GetRelativeTransform(Parent);
        }
        // PoseableMesh requires every mesh bone in mesh order. Both
        // sources are absolute parent-local poses, never additive offsets.
        for(int32 I:ReloadArmBones)
        {
            const FCompactPoseBoneIndex Index(I);
            checkSlow(Bones.MakeMeshPoseIndex(Index).GetInt()==I);
            Local[I].BlendWith(Pose[Index],Weight);
        }
        if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("HandsCheck")))
            UE_LOG(LogTemp,Display,TEXT("Reload sample slot=%d phase=%.6f seconds=%.6f weight=%.6f bones=%d"),
                Caliber,T,Seconds,Weight,ReloadArmBones.Num());
    }
    Arms->MarkRefreshTransformDirty();
}

void ARangeShooter::PoseProceduralHands(double T)
{
    const auto& Skeleton=Arms->GetSkinnedAsset()->GetRefSkeleton();
    auto& Local=Arms->BoneSpaceTransforms;
    const bool Pistol=Caliber==0;
    // Use mesh-specific finger fits and a shared box magazine path for both long guns.
    const FTransform Gun=Weapon->GetRelativeTransform();
    auto Ease=[T](double A,double B){return FMath::SmoothStep(A,B,T);};
    const double Reach=Ease(.025,.185)*(1.-Ease(.77,.955));
    const double Exchange=Ease(.436,.46)*(1.-Ease(.48,.50));
    const double Arc=4.*Reach*(1.-Reach);
    const auto& Main=RangeGrips::Firing[Caliber];
    const auto& Rest=RangeGrips::Support[Caliber];
    const auto& AmmoGrip=RangeGrips::Magazine[Caliber];
    const FGripPose Firing=FGripPose::Make(Main).ToView(Gun);
    FGripPose OffHand=FGripPose::Make(Rest).ToView(Gun);
    const FGripPose Contact=FGripPose::Make(AmmoGrip).ToView(Magazine->GetRelativeTransform()*Gun);
    const bool Author=Pistol && TestStage && FParse::Param(FCommandLine::Get(),TEXT("BakeFPPistol"));
    // Leave the fore-end before rotating the palm and approach the
    // replacement from the side. Both ends ease into a firm contact.
    const double Return=Ease(.715,.745);
    const FVector Clear=Pistol?FVector(-1,-7,-6):FVector(-3,-9,-8);
    OffHand.Knuckle=FMath::Lerp(OffHand.Knuckle,Contact.Knuckle,Reach)+
        (Clear+Return*FVector(2,-1,1))*Arc;
    const double Peel=Ease(.715,.785)*(1.-Ease(.8,.875));
    const double Lift=Ease(.005,.045)*(1.-Ease(.055,.11))+Ease(.855,.899)*(1.-Ease(.916,.955));
    const FVector Unseat=FVector(0,-4.5,Pistol?-6.5:-2.5);
    const FVector Detach=Pistol?FVector(0,-1.7,-.4):FVector(0,1.2,-4.);
    OffHand.Knuckle+=Gun.TransformVectorNoScale(Peel*Unseat+Lift*Detach);
    const double Turn=Ease(.066,.189)*(1.-Ease(.782,.912));
    OffHand.Frame=FQuat::Slerp(OffHand.Frame,Contact.Frame,Turn);
    // Release the fore-end for the pull. Give the grip back to sights and reloads.
    const double Crawl=FMath::Lerp(Locomotion.Pull,1.,Locomotion.Brace)*(1.-FMath::SmoothStep(0.,.65,double(Sight)))*
        (1.-Ease(0.,.08)+Ease(.92,1.));
    const FTransform GripSpace=Arms->GetAttachParent()->GetComponentTransform();
    const double Anchor=Crawl*Locomotion.Flat();
    const double ArmScale=FMath::Lerp(1.,1./GripSpace.GetScale3D().X,Anchor);
    if(Crawl>0)
    {
        const FRotator Heading(0,Aim.Yaw,0);
        const FVector BracePoint=GetActorLocation()+Heading.RotateVector(FVector(31.,-22.,-159.));
        // Invert the complete grip transform, including the near-floor scale.
        FVector WorldPoint=FMath::Lerp(BracePoint,Locomotion.CrawlHand,Locomotion.Pull);
        if(Locomotion.Pull<1.) WorldPoint.Z=FMath::Max(WorldPoint.Z,GripSpace.GetLocation().Z-49.);
        const FVector ReachPoint=GripSpace.InverseTransformPosition(WorldPoint);
        OffHand.Knuckle=FMath::Lerp(OffHand.Knuckle,ReachPoint,Crawl);
        const FQuat Palm=FRotationMatrix::MakeFromXZ(FVector(1,.12,-.07),FVector::RightVector).ToQuat();
        const FQuat Floor=GripSpace.InverseTransformRotation(FRotator(0,Locomotion.HandYaw,0).Quaternion());
        const FQuat Level=GripSpace.InverseTransformRotation(Heading.Quaternion());
        OffHand.Frame=FQuat::Slerp(OffHand.Frame,FQuat::Slerp(Level,Floor,Locomotion.Pull)*Palm,Crawl);
    }
    double Squeeze=0.;
    if(Gesture.Reach>0.)
    {
        const bool Pulling=Gesture.Action==EOperatorGesture::Pull;
        const bool Pushing=Gesture.Action==EOperatorGesture::Push;
        const bool Mounting=Gesture.Action==EOperatorGesture::Mount;
        const double Held=FMath::SmoothStep(.20,Gesture.Release,Gesture.Age);
        const double Press=FMath::Sin(PI*Held);
        const double ReachWeight=Gesture.Reach;
        Squeeze=FMath::SmoothStep(.15,.23,Gesture.Age)*
            (1.-FMath::SmoothStep(Gesture.Release-.04,Gesture.Release+.06,Gesture.Age));

        // Aim toward the actual contact point. Clamp long-distance interactions
        // into reach instead of stretching the operator or pulling the camera.
        const FQuat Basis=Inspection.Active?FRotator(0.,Aim.Yaw,0.).Quaternion():View->GetComponentQuat();
        const FVector Origin=Inspection.Active?GetActorLocation()-FVector(0.,0.,Locomotion.Depth):View->GetComponentLocation();
        const FVector LocalTarget=Basis.UnrotateVector(Gesture.Target-Origin);
        const FVector Direction=LocalTarget.GetSafeNormal();
        const double Forward=FMath::Clamp(LocalTarget.X-7.,35.,52.);
        FVector Point(Forward,FMath::Clamp(Direction.Y*Forward,-25.,-5.),
            FMath::Clamp(Direction.Z*Forward,Inspection.Active?-48.:-30.,Inspection.Active?8.:-7.));
        if(Pulling) Point+=FVector(-9.,-3.,13.)*Held;
        else if(Pushing)
        {
            // Meet the handle at its actual height, even when the target is
            // farther forward than the wrist can reach.
            if(Inspection.Active) Point.Z=FMath::Clamp(LocalTarget.Z+5.,-49.,-12.);
            Point+=FVector(9.,1.,-3.)*(Held-1.);
        }
        else if(Mounting) Point+=FVector(2.*Press,1.5*Press,10.-5.*Held);
        else Point+=FVector(3.5*Press,0.,-5.-3.*Held);

        const FVector Axis=FVector(1.,.14,(Point.Z+20.)*.012+(Pulling?.24:0.)).GetSafeNormal();
        const FVector Edge=Pulling?FVector(0.,.88,.48):Pushing?FVector(0.,.55,.83):FVector::UpVector;
        const FQuat Palm=FRotationMatrix::MakeFromXZ(Axis,Edge).ToQuat();
        const FVector ContactPoint=GripSpace.InverseTransformPosition(Origin+Basis.RotateVector(Point));
        const FVector Clearance=GripSpace.InverseTransformVectorNoScale(Basis.RotateVector(FVector(-4.,-8.,-3.)));
        OffHand.Knuckle=FMath::Lerp(OffHand.Knuckle,ContactPoint,ReachWeight)+Clearance*(4.*ReachWeight*(1.-ReachWeight));
        OffHand.Frame=FQuat::Slerp(OffHand.Frame,GripSpace.InverseTransformRotation(Basis*Palm),ReachWeight);
    }
    // Bake-only keys. Clear the grip heel in a shallow arc, square up
    // for the pull, then roll the palm out as the fresh magazine seats.
    const double SweepOut=Author?Ease(.025,.097)*(1.-Ease(.097,.18)):0.;
    const double Recover=Author?Ease(.719,.794)*(1.-Ease(.794,.948)):0.;
    if(Author)
    {
        OffHand.Knuckle+=FVector(1.35,-2.2,-1.1)*SweepOut+FVector(2.1,-1.6,1.35)*Recover;
        OffHand.Frame=FRotator(7.*SweepOut-6.*Recover,-9.*SweepOut,13.*Recover-8.*SweepOut).Quaternion()*OffHand.Frame;
    }

    const FTransform ToMesh=Arms->GetRelativeTransform().Inverse();
    // Open the thumb away from the well before wrapping the magazine.
    const double Spread=Ease(.085,.145)*(1.-Ease(.79,.855));
    const bool Validate=TestStage && FParse::Param(FCommandLine::Get(),TEXT("HandsCheck"));
    const bool Check=TestStage && FParse::Param(FCommandLine::Get(),TEXT("GripTrace"));
    for(int Side:{-1,1})
    {
        const bool Left=Side<0;
        const FGripPose Goal=(Left?OffHand:Firing).ToView(ToMesh);
        auto Bone=[&](const TCHAR* Stem){return Arms->GetBoneIndex(FName(*(FString(Stem)+(Left?TEXT("_l"):TEXT("_r")))));};
        auto Pos=[&](int Id){return ArmBind[Id].GetLocation();};
        const int Wrist=Bone(TEXT("hand")),Elbow=Bone(TEXT("lowerarm")),Upper=Bone(TEXT("upperarm"));
        const int Middle=Bone(TEXT("middle_01")),Index=Bone(TEXT("index_01")),Little=Bone(TEXT("pinky_01"));
        if(FMath::Min3(Wrist,Elbow,Upper)<0 || FMath::Min3(Middle,Index,Little)<0) continue;
        const FVector Palm=Pos(Middle)-Pos(Wrist);
        const FQuat Reference=FRotationMatrix::MakeFromXZ(Palm,Pos(Index)-Pos(Little)).ToQuat();
        const FQuat Change=Goal.Frame*Reference.Inverse();
        const double Sleeve=Left?ArmScale:1.;
        const double GloveScale=.87*Sleeve;
        const FVector End=Goal.Knuckle-Change.RotateVector(Palm)*GloveScale;
        const double A=(Pos(Elbow)-Pos(Upper)).Size()*Sleeve,B=(Pos(Wrist)-Pos(Elbow)).Size()*Sleeve;
        FVector Shoulder=ToMesh.TransformPosition(FVector(-5,Side*17.,-21));
        if(Left && Anchor>0)
        {
            const FVector Socket=GetActorLocation()+FRotator(0,Aim.Yaw,0).RotateVector(FVector(-14,-20,-Locomotion.Depth-17.));
            Shoulder=FMath::Lerp(Shoulder,Arms->GetComponentTransform().InverseTransformPosition(Socket),Anchor);
        }
        const FVector Dir=(End-Shoulder).GetSafeNormal();
        const double D=FMath::Clamp((End-Shoulder).Size(),FMath::Abs(A-B)+.5,A+B-1.);
        Shoulder=End-Dir*D;
        const double Along=(D*D+A*A-B*B)/(2.*D);
        // Steer the elbow toward the neutral forearm line. When the
        // resulting bend is still excessive the shoulder follows through.
        const FVector Neutral=Change.RotateVector((Pos(Wrist)-Pos(Elbow)).GetSafeNormal());
        const double Flare=Author && Left?.23*Ease(.04,.195)*(1.-Ease(.27,.425))+
            .18*Ease(.5,.66)*(1.-Ease(.74,.925)):0.;
        const FVector Outward=ToMesh.TransformVectorNoScale({-.22,Side*(.63+Flare),-1});
        FVector ElbowBend=Outward-Neutral*.72;
        if(Left && Anchor>0)
        {
            const FVector Down=FRotator(0,Aim.Yaw,0).RotateVector(FVector(-.24,-.82,-1.));
            ElbowBend=FMath::Lerp(ElbowBend,Arms->GetComponentTransform().InverseTransformVectorNoScale(Down),Anchor);
        }
        const FVector Pole=FVector::VectorPlaneProject(ElbowBend,Dir).GetSafeNormal();
        FVector Joint=Shoulder+Dir*Along+Pole*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
        if(Left && Anchor>0)
        {
            FVector World=Arms->GetComponentTransform().TransformPosition(Joint);
            World.Z=FMath::Lerp(World.Z,FMath::Max(World.Z,6.),Anchor);
            Joint=Arms->GetComponentTransform().InverseTransformPosition(World);
        }
        const FVector LowDir=(End-Joint).GetSafeNormal();
        const double FlexAngle=FMath::Acos(FMath::Clamp(FVector::DotProduct(LowDir,Neutral),-1.,1.));
        const double Relax=FMath::DegreesToRadians(33.);
        if(FlexAngle>Relax && !(Left && Anchor>=1.))
        {
            const double Excess=FlexAngle-Relax;
            const double Correction=Excess*FMath::SmoothStep(0.,.22,Excess)*.82*(Left?1.-Anchor:1.);
            const FQuat Swing=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(LowDir,Neutral),Correction/FlexAngle);
            Joint=End-Swing.RotateVector(LowDir)*B;
            Shoulder=Joint+(Shoulder-Joint).GetSafeNormal()*A;
        }
        const FQuat TopQ=FQuat::FindBetweenNormals((Pos(Elbow)-Pos(Upper)).GetSafeNormal(),(Joint-Shoulder).GetSafeNormal())*ArmBind[Upper].GetRotation();
        const FQuat LowQ=FQuat::FindBetweenNormals(Change.RotateVector((Pos(Wrist)-Pos(Elbow)).GetSafeNormal()),(End-Joint).GetSafeNormal())*Change*ArmBind[Elbow].GetRotation();
        const FTransform TopPose(TopQ,Shoulder,FVector(Sleeve)),LowPose(LowQ,Joint,FVector(Sleeve)),HandPose(Change*ArmBind[Wrist].GetRotation(),End,FVector(GloveScale));
        Local[Upper]=TopPose.GetRelativeTransform(ArmBind[Skeleton.GetParentIndex(Upper)]);
        Local[Elbow]=LowPose.GetRelativeTransform(TopPose);
        Local[Wrist]=HandPose.GetRelativeTransform(LowPose);
        if(Validate)
            ensureAlwaysMsgf(LowQ.AngularDistance(Change*ArmBind[Elbow].GetRotation())<FMath::DegreesToRadians(45.),TEXT("Excess wrist bend at %.3f"),T);
        // Optional offline clearance check. Positions are in cm in weapon
        // space, including a short extension beyond each distal joint.
        FString Samples;
        if(Check)
        {
            const double Flex=FMath::RadiansToDegrees(LowQ.AngularDistance(Change*ArmBind[Elbow].GetRotation()));
            Samples=FString::Printf(TEXT("%d %d %.5f %.3f %.3f"),Caliber,Side,T,Flex,Reach);
            auto Sample=[&](FVector V){Samples+=FString::Printf(TEXT(" %.3f %.3f %.3f"),V.X,V.Y,V.Z);};
            Sample(Arms->GetRelativeTransform().TransformPosition(End));
            Sample(Arms->GetRelativeTransform().TransformPosition(Joint));
            Sample(Gun.GetLocation());
            Sample(Gun.Rotator().Euler());
            Sample(Magazine->GetRelativeLocation());
            Sample(Magazine->GetRelativeRotation().Euler());
        }
        // Curve each phalanx in the palm plane. The index rests nearer the trigger.
        int Finger=0;
        for(const TCHAR* Stem:{TEXT("index_01"),TEXT("middle_01"),TEXT("ring_01"),TEXT("pinky_01"),TEXT("thumb_01")})
        {
            const int Start=Bone(Stem);
            if(Start<0) continue;
            const bool Thumb=Finger==4;
            const bool Trigger=!Left && Finger==0;
            const double Pull=1.-FMath::SmoothStep(.02,.13,double(SinceShot));
            // Uncurl before the support hand travels. Index leads the return.
            const double Lag=Author?(Thumb?.003:Finger*.009):(Thumb?1:Finger)*.006;
            const double Release=!Left?0.:Ease(.015+Lag,.075+Lag)*(1.-Ease(.17+Lag,.237+Lag))+
                Exchange*.17+Ease(.69+Lag,.757+Lag)*(1.-Ease(.87+Lag,.95+Lag));
            const double* From=Left?Rest.Finger[Finger]:Main.Finger[Finger];
            const double* To=Left?AmmoGrip.Finger[Finger]:From;
            FVector JointPos=End+Change.RotateVector(Pos(Start)-Pos(Wrist))*GloveScale;
            FQuat ParentChange=Change;
            for(int Link=0;Link<3;++Link)
            {
                const int I=Start+Link;
                if(!Local.IsValidIndex(I) || (Link && Skeleton.GetParentIndex(I)!=I-1)) break;
                const FVector Natural=Link<2?Pos(I+1)-Pos(I):Pos(I)-Pos(I-1);
                const int J=Link*2;
                const double Open=Thumb?(25.+53.*Spread):10.+Link*12.;
                // Index comes off the trigger and the thumb reaches the catch.
                const double IndexOut=Author && Trigger?Ease(.077,.172)*(1.-Ease(.787,.882)):0.;
                const double Catch=Author && Thumb && !Left?Ease(.035,.096)*(1.-Ease(.11,.195)):0.;
                // Withdraw the fingertip through the guard before extending it.
                const double Withdraw=4.*IndexOut*(1.-IndexOut);
                const double Bend=FMath::Lerp(FMath::Lerp(From[J],To[J],Turn),Open,Release)-
                    IndexOut*(Link==0?23.:Link==1?44.49:76.)-Catch*5.+
                    Withdraw*(Link==0?-30.2:Link==1?6.2:26.8)+
                    (Trigger?Pull*(Link?6.:1.5):0.);
                const double Pitch=FMath::Lerp(FMath::Lerp(From[J+1],To[J+1],Turn),Thumb?(36.-48.*Spread):0.,Release)+
                    IndexOut*5.+Catch*7.-Withdraw*(Link==0?2.3:Link==1?16.9:5.7);
                const double Plant=Left?FMath::Max(Crawl,Gesture.Reach):0.;
                // Lead a switch press with the index. Hook the other fingers
                // under a lid or close them around the tool before pulling.
                const bool Pointing=Gesture.Action==EOperatorGesture::Press && Finger==0;
                const double Curl=Gesture.Action==EOperatorGesture::Push || Pointing?0.:
                    (Gesture.Action==EOperatorGesture::Press?24.:39.)*Squeeze;
                const double Angle=FMath::DegreesToRadians(FMath::Lerp(Bend,Thumb?24.:4.+Curl*(Link+.3),Plant));
                const double Elevation=FMath::DegreesToRadians(FMath::Lerp(Pitch,Thumb?38.:3.-Finger*2.,Plant));
                const FVector Target(FMath::Cos(Angle)*FMath::Cos(Elevation),
                    -Side*FMath::Sin(Angle)*FMath::Cos(Elevation),FMath::Sin(Elevation));
                // Bind fingers already have a partial curl. Align their
                // directions in the palm frame to avoid adding it twice.
                const FQuat Align=FQuat::FindBetweenNormals(ParentChange.RotateVector(Natural.GetSafeNormal()),
                    Goal.Frame.RotateVector(Target.GetSafeNormal()));
                const FQuat Parent=ParentChange*ArmBind[Skeleton.GetParentIndex(I)].GetRotation();
                ParentChange=Align*ParentChange;
                if(Check)
                {
                    const FVector P=Gun.InverseTransformPosition(Arms->GetRelativeTransform().TransformPosition(JointPos));
                    Samples+=FString::Printf(TEXT(" %.3f %.3f %.3f"),P.X,P.Y,P.Z);
                    JointPos+=ParentChange.RotateVector(Natural.GetSafeNormal())*(Link==2?1.85:Natural.Size()*GloveScale);
                    if(Link==2)
                    {
                        const FVector Tip=Gun.InverseTransformPosition(Arms->GetRelativeTransform().TransformPosition(JointPos));
                        Samples+=FString::Printf(TEXT(" %.3f %.3f %.3f"),Tip.X,Tip.Y,Tip.Z);
                    }
                }
                Local[I].SetRotation((Parent.Inverse()*ParentChange*ArmBind[I].GetRotation()).GetNormalized());
            }
            ++Finger;
        }
        if(Check) UE_LOG(LogTemp,Display,TEXT("GripTrace %s"),*Samples);
    }
    if(Validate)
    {
        // Compare the final chain against the camera-space grip targets,
        // including the moving magazine from the first pull through seating.
        auto CheckGrip=[&](FName Bone,const FGripPose& Expected)
        {
            FTransform Chain=FTransform::Identity;
            for(int I=Arms->GetBoneIndex(Bone);I>=0;I=Skeleton.GetParentIndex(I)) Chain*=Local[I];
            const double Gap=FVector::Dist(Arms->GetRelativeTransform().TransformPosition(Chain.GetLocation()),Expected.Knuckle);
            ensureAlwaysMsgf(Gap<.05,TEXT("Grip drift %s slot=%d gap=%.3f"),*Bone.ToString(),Caliber,Gap);
        };
        CheckGrip("middle_01_r",Firing);
        CheckGrip("middle_01_l",T>=.215 && T<=.715?Contact:OffHand);
    }
}
