#include "PointBlankRange.h"
#include "PlayerGait.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimAttributes.h"
#include "BonePose.h"
#include "Camera/CameraComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

// A glance changes only the rendered view. The gun and crawl direction
// stay aligned with the body while the player looks over the left shoulder.
void ARangeShooter::CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime,OutResult);
    if(Inspection.Active && Bay==7)
    {
        InspectCamera(OutResult);
        return;
    }
    const double Blend=FMath::SmoothStep(0.,1.,Locomotion.Glance);
    if(Blend<=0) return;
    OutResult.Rotation.Yaw-=188.*Blend;
    OutResult.Rotation.Pitch=FMath::Lerp(OutResult.Rotation.Pitch,-13.,Blend);
    OutResult.Location+=FRotator(0,Aim.Yaw,0).RotateVector(FVector(-16,-14,8)*Blend);
}

void ARangeShooter::UpdatePlayerBody(float Dt)
{
    if(!IsLocallyControlled() || !TargetMesh || ArmBind.IsEmpty()) return;
    if(!PlayerBody->GetSkinnedAsset()) PlayerBody->SetSkinnedAssetAndUpdate(TargetMesh,true);
    auto& Local=PlayerBody->BoneSpaceTransforms;
    if(!PlayerBody->GetSkinnedAsset() || Local.Num()!=ArmBind.Num()) return;
    const auto& Ref=TargetMesh->GetRefSkeleton();
    auto Bone=[&](FName Name){return Ref.FindBoneIndex(Name);};
    const int Pelvis=Bone("pelvis"),Neck=Bone("neck_01"),Left=Bone("upperarm_l"),Right=Bone("upperarm_r");
    if(Pelvis<0 || Neck<0 || Left<0 || Right<0) return;
    auto& G=Gait;
    const double H=FMath::Clamp(double(Dt),0.,.1);
    // Lean from the neck as the player looks down. The eye stays inside
    // the 38 cm movement capsule and remains the origin of every shot.
    const double Look=FMath::SmoothStep(28.,84.,-Aim.Pitch);
    const double Low=Locomotion.Low(),Flat=Locomotion.Flat();
    const double Cycle=Locomotion.CrawlPhase,Pull=Locomotion.Pull;
    const double Rock=Pull*FMath::Sin(Cycle-.4);
    const double Haul=Pull*FMath::Square(FMath::Sin(PI*FMath::Min(1.,Locomotion.Stroke()/Locomotion.ContactEnd)));
    const double Brace=Locomotion.Brace;
    const double TuckView=FMath::SmoothStep(46.,88.,-Aim.Pitch);
    const FVector Eye((19*Look-10.*TuckView*Low)*(1.-Flat)+TuckView*Flat+5.*Brace+2.6*Haul,-2.4*Rock-1.7*Brace,
        -5*Look*(1.-Flat)+8.*Flat*TuckView-Locomotion.Depth-1.6*Brace-2.1*Haul+1.1*Pull*FMath::Sin(Cycle));
    View->SetRelativeLocation(Locomotion.EyeOffset+FRotator(0,Aim.Yaw,0).RotateVector(Eye));
    const FVector V=Locomotion.Velocity;
    const FVector Root=GetActorLocation()-FVector(0,0,163);
    // Begin turning on the first input sample. Shoulders and eyes lead the
    // pelvis, with bounded separation even on a fast mouse flick across 180.
    if(!G.Ready) G.Yaw=Aim.Yaw;
    const double Error=FRotator::NormalizeAxis(Aim.Yaw-G.Yaw);
    const double Lag=FMath::Clamp(Error*FMath::Exp(-H*13.),-55.,55.);
    G.Yaw=FRotator::NormalizeAxis(Aim.Yaw-Lag);
    const FRotator Facing(0,G.Yaw,0);
    const FVector Base=Root+Facing.RotateVector(FVector(-10,0,0));
    const FVector Travel=Facing.UnrotateVector(V);
    const double Distance=G.Ready?FMath::Min(FVector::Dist2D(Root,G.LastPosition),H*440.):0.;
    G.LastPosition=Root;
    G.Ready=true;
    const FTransform Frame(FRotator(0,G.Yaw-90.,0),Base);
    PlayerBody->SetWorldTransform(Frame);
    Local=Ref.GetRefBonePose();
    // Retain the chest and clavicles through all stances. The weapon
    // rig supplies the sleeves and hands, so omit duplicate arm chains.
    for(int Id:{Neck,Left,Right}) Local[Id].SetScale3D(FVector::ZeroVector);
    const FVector Load=Facing.UnrotateVector(Locomotion.Load);
    FTransform CrouchFeet[2]={FTransform::Identity,FTransform::Identity};
    const bool Animated=SampleBodyClips(Travel,Distance,H,CrouchFeet);
    const FTransform Parent=ArmBind[Ref.GetParentIndex(Pelvis)];
    FTransform Hip=Local[Pelvis]*Parent;
    if(!Animated) Hip.AddToTranslation(FVector(0,0,-6.));
    const FTransform Standing=Hip;
    const double Trail=Facing.UnrotateVector(Locomotion.HipLag).Y;
    Hip.AddToTranslation(FVector(Trail,-Load.X*3.-Look*4.,0));
    const bool External=Inspection.Active && !Inspection.Raw;
    // Keep the first-person eye, trace origin and capsule at gameplay height.
    const double Lift=External?PlayerGait::CrouchLift(Low):0.;
    Hip.AddToTranslation(FVector(0,-10.*Low,-37.*Low+Lift));
    const double Settle=FMath::SmoothStep(55.,124.,Locomotion.Depth);
    Hip.SetTranslation(FMath::Lerp(Hip.GetTranslation(),FVector(-3.*Rock,-51.,15.+Pull*FMath::Sin(2.*Cycle)),Settle));
    // Sit the hips back before the shoulders rotate over the planted hand.
    // Keep the collar below the near plane throughout the transition.
    const double Hinge=4.*Flat*(1.-Flat);
    Hip.AddToTranslation(FVector(0,-17.,-6.)*Hinge);
    const double Fold=FMath::SmoothStep(48.,115.,Locomotion.Depth);
    Hip.SetRotation(FRotator(0,(-.7*Trail)*(1.-Flat)+5.*Rock,19.*Low-.4*Lift+71.*Fold).Quaternion()*Hip.GetRotation());
    Local[Pelvis]=Hip.GetRelativeTransform(Parent);
    FTransform LegFrame;
    LegFrame.Blend(Hip,Standing,FMath::SmoothStep(0.,.25,Low));
    // Rotational crossfades can arc the shoe below the floor even if both
    // source keys are clear. Reuse the stance solver only for penetration.
    for(int I=0;I<2;++I)
    {
        const int A=Bone(I?"thigh_r":"thigh_l"),B=Bone(I?"calf_r":"calf_l"),C=Bone(I?"foot_r":"foot_l");
        if(A<0 || B<0 || C<0) continue;
        const FVector Top=Hip.TransformPosition(Local[A].GetLocation());
        const FTransform Ankle=Local[C]*Local[B]*Local[A]*LegFrame;
        FVector Goal=Animated?Ankle.GetLocation():FVector(I?-15.:15.,I?-5.:5.,8.5);
        const double Side=I?-1.:1.;
        const int Ball=Bone(I?"ball_r":"ball_l");
        FQuat Shoe=Animated?Ankle.GetRotation():ArmBind[C].GetRotation();
        if(Animated && Low>0.)
        {
            // Keep each foot in its own lane. Reduce the swing height and
            // heel roll together so the toes still clear the floor.
            const double Blend=FMath::SmoothStep(0.,.25,Low);
            Goal=FMath::Lerp(Goal,CrouchFeet[I].GetLocation(),Blend);
            Goal.Z=8.4+(Goal.Z-8.4)*(1.-.34*Low);
            Shoe=FQuat::Slerp(Shoe,CrouchFeet[I].GetRotation(),Blend);
            Shoe=FQuat::Slerp(Shoe,ArmBind[C].GetRotation(),.46*Low);
            // A travelling squat needs more ankle flexion than a walk.
            // Let the trailing heel rise around the animated toe contact.
            if(Ball>=0 && Goal.Y<0.)
            {
                const double Roll=Low*FMath::SmoothStep(0.,23.,-Goal.Y)*28.;
                const FQuat Raised=FRotator(0,0,Roll).Quaternion()*Shoe;
                const FVector Toe=Local[Ball].GetLocation();
                Goal+=Shoe.RotateVector(Toe)-Raised.RotateVector(Toe);
                Local[Ball].SetRotation((Raised.Inverse()*Shoe*Local[Ball].GetRotation()).GetNormalized());
                Shoe=Raised;
            }
        }
        const double ToeZ=Ball<0?Goal.Z:Goal.Z+Shoe.RotateVector(Local[Ball].GetLocation()).Z;
        const double Correction=FMath::Max(8.25-Goal.Z,.65-ToeZ);
        if(Animated && Low<=0. && Correction<=0.) continue;
        Goal.Z+=FMath::Max(0.,Correction);
        const double Tuck=Pull*(.5+.5*Side*FMath::Sin(Cycle-.55));
        const double Extend=FMath::SmoothStep(I?62.:49.,I?124.:118.,Locomotion.Depth);
        Goal=FMath::Lerp(Goal,FVector(Side*(19.+9.*Tuck),-141.+15.*Tuck,13.+3.*Tuck),Extend);
        const double Upper=Local[B].GetTranslation().Size(),Lower=Local[C].GetTranslation().Size();
        const FVector Dir=(Goal-Top).GetSafeNormal();
        const double D=FMath::Clamp((Goal-Top).Size(),1.,Upper+Lower-.1);
        const double Along=(Upper*Upper-Lower*Lower+D*D)/(2.*D);
        const FVector Stance=FMath::Lerp(FVector(Side*(.14-.065*Low),1,0),FVector(Side,.1,-.08),Flat);
        const FVector KeyKnee=(Local[B]*Local[A]*LegFrame).GetLocation();
        const FVector Bend=Animated?FMath::Lerp((KeyKnee-Top).GetSafeNormal(),Stance,FMath::SmoothStep(0.,.25,Low)):Stance;
        const FVector Pole=FVector::VectorPlaneProject(Bend,Dir).GetSafeNormal();
        const FVector Knee=Top+Dir*Along+Pole*FMath::Sqrt(FMath::Max(0.,Upper*Upper-Along*Along));
        auto Align=[&](int Joint,int End,FVector Vector)
        {
            return FQuat::FindBetweenNormals((ArmBind[End].GetLocation()-ArmBind[Joint].GetLocation()).GetSafeNormal(),Vector.GetSafeNormal())*ArmBind[Joint].GetRotation();
        };
        const FQuat Thigh=Align(A,B,Knee-Top),Shin=Align(B,C,Top+Dir*D-Knee);
        const FQuat Crawl=FRotator(0,Side*19.,148.).Quaternion()*ArmBind[C].GetRotation();
        const FQuat Sole=FQuat::Slerp(Shoe,Crawl,Flat);
        const double Adapt=Animated && Correction<=0.?FMath::SmoothStep(0.,.25,Low):1.;
        auto Rotate=[&](int Id,FQuat Q){
            Local[Id].SetRotation(FQuat::Slerp(Local[Id].GetRotation(),Q.GetNormalized(),Adapt));
        };
        Rotate(A,Hip.GetRotation().Inverse()*Thigh);
        Rotate(B,Thigh.Inverse()*Shin);
        Rotate(C,Shin.Inverse()*Sole);
    }
    PosePlayerSpine(Hip,Travel,Load);
    PlayerBody->MarkRefreshTransformDirty();
}

// Solve in Manny component space (+Y forward), then put the rotations back
// in the existing local pose. Pelvis and all lower-body tracks stay untouched.
void ARangeShooter::PosePlayerSpine(const FTransform& Hip,const FVector& Travel,const FVector& Load)
{
    auto& Local=PlayerBody->BoneSpaceTransforms;
    const auto& Ref=TargetMesh->GetRefSkeleton();
    const int Pelvis=Ref.FindBoneIndex("pelvis"),Neck=Ref.FindBoneIndex("neck_01"),Head=Ref.FindBoneIndex("head");
    if(Head<0 || Neck<0 || Pelvis<0) return;
    TArray<int,TInlineAllocator<10>> Path;
    int Joint=Head,NeckCount=0;
    while(Joint!=Pelvis && Joint>=0)
    {
        Path.Add(Joint);
        if(Joint==Neck) NeckCount=Path.Num();
        Joint=Ref.GetParentIndex(Joint);
    }
    const int SpineCount=Path.Num()-NeckCount;
    if(Joint!=Pelvis || !NeckCount || !SpineCount) return;

    // Share the feet's contact phase and blend weights, including the reflected
    // phase on reversals. Do not feed this motion back into weapon sway.
    double Step=0.,Reach=0.,Bounce=0.,Sprint=0.;
    for(int I=0;I<UE_ARRAY_COUNT(Gait.Weights);++I)
    {
        const double W=Gait.Weights[I];
        if(W<.0001) continue;
        const double Phase=2.*PI*(Gait.Phase+Gait.PhaseOffset[I]);
        Step+=W*FMath::Sin(Phase);
        Reach+=W*FMath::Cos(Phase)*(I==0?-1.:1.);
        Bounce+=W*FMath::Cos(2.*Phase);
        if(PlayerGait::Cycles[I].Sprint) Sprint+=W;
    }
    const double Low=Locomotion.Low(),Flat=Locomotion.Flat();
    const double Side=FMath::Clamp(Travel.Y/245.,-1.,1.);
    const double Drive=FMath::Clamp(Travel.X/285.,-1.,1.);
    const double Freedom=(1.-.62*Locomotion.Focus)*(1.-Flat);
    const double Breath=BodyClips[0]?FMath::Sin(Gait.IdleTime*2.*PI/BodyClips[0]->GetPlayLength()):0.;
    // Follow the firing axis, not the model's reload, carry or recoil offsets.
    const FRotator SightLine=View->GetComponentRotation();
    const double Yaw=FRotator::NormalizeAxis(SightLine.Yaw-Gait.Yaw);
    const double Pitch=SightLine.Pitch;
    // A folded spine magnifies each shoulder turn into lateral head travel.
    // Quiet just the cyclic motion, retaining directional lean and aim response.
    const bool External=Inspection.Active && !Inspection.Raw;
    if(External)
    {
        Step*=1.-.89*Low;
        Reach*=1.-.77*Low;
        Bounce*=1.-.79*Low;
    }
    // The opposite shoulder comes forward as each shoe reaches ahead.
    Gait.Sprint=Sprint;
    Gait.ShoulderSwing=Reach*Freedom;
    const double Twist=(3.8+10.*Sprint)*Gait.ShoulderSwing;
    const double ChestYaw=Yaw*.64+(1.-Flat)*8.+Twist+Flat*Locomotion.Pull*5.*FMath::Sin(Locomotion.CrawlPhase);
    const double Lean=Freedom*(3.5*Drive+8.*Sprint+3.*Load.X+(1.35+Sprint)*Bounce);
    // PoseWeapon advances the clock immediately after the body update.
    const double Service=External && ReloadAge>=0?CharacterReloadWeight(ReloadAge/ReloadDuration())*(1.-Flat):0.;
    const double ShoulderSight=External && Caliber!=0?Sight*(1.-FMath::SmoothStep(10.,60.,-Pitch)):0.;
    const double Follow=External?.55-.08*FMath::SmoothStep(12.,80.,FMath::Abs(Pitch)):.48;
    // Fold from the waist without disturbing the pelvis or the planted feet.
    // Ease the load at each step and steady the shoulders under sights.
    const double Hunch=External?PlayerGait::CrouchLean(Low,Pitch):0.;
    const double Fold=Hunch*(18.+Freedom*(3.*Drive+1.3*Bounce));
    const double ChestPitch=FMath::Lerp(-5.-Fold-(External ? 17. : 12.)*Low-Lean+Follow*Pitch*(1.-.42*Service)+.6*Breath-5.*ShoulderSight,-73.+.23*Pitch,Flat);
    const double Bank=Freedom*(3.*Side+4.*Load.Y+2.*Step+Hunch*(2.*Side+1.4*Step))+5.*ShoulderSight*(1.-Flat);
    auto Orientation=[](double P,double Y,double R)
    {
        return FRotator(0,Y,0).Quaternion()*FRotator(0,0,-P).Quaternion()*FRotator(R,0,0).Quaternion();
    };
    const FQuat Base=Hip.GetRotation()*ArmBind[Pelvis].GetRotation().Inverse();
    // The first-person eye is fixed to the shot origin. Ease the collar
    // back to its original clearance as the camera looks into the chest.
    const double Clearance=Inspection.Active && !Inspection.Raw?0.:FMath::SmoothStep(18.,53.,-Pitch);
    const FQuat Chest=FQuat::Slerp(Orientation(ChestPitch,ChestYaw,Bank),Base,Clearance);
    const FQuat Waist=Orientation(-.7*Fold,0.,0.)*Base;
    const FQuat Gaze=Orientation(Pitch*(1.-.26*Service)-8.*Service-3.*Hunch*(1.-Sight),Yaw,0.);
    FQuat Parent=Hip.GetRotation();
    for(int I=0;I<Path.Num();++I)
    {
        const int Bone=Path[Path.Num()-1-I];
        const double Along=double(I+1)/SpineCount;
        const FQuat Delta=I<SpineCount?
            FQuat::Slerp(Waist,Chest,Along*(1.45-.45*Along)):
            FQuat::Slerp(Chest,Gaze,double(I+1-SpineCount)/NeckCount);
        const FQuat Absolute=Delta*ArmBind[Bone].GetRotation();
        Local[Bone].SetRotation((Parent.Inverse()*Absolute).GetNormalized());
        Parent=Absolute;
    }
}

void ARangeShooter::CheckPosture(float Dt)
{
    if(TestTime==0){EnterBay(7);Aim=FRotator::ZeroRotator;}
    const float T=TestTime+=Dt;
    auto Cross=[&](float At){return T>=At && T-Dt<At;};
    using EPosture=FRangeMovement::EPosture;
    if(Cross(.3f) || Cross(8.f)) Locomotion.Toggle(EPosture::Crouched);
    Aim.Pitch=T<.9?0.:T<2.45?-89.:T<2.9?0.:T<4.8?-36.:T<5.6?-89.:0.;
    Zoom=T>5.65 && T<6.2;
    if(Cross(6.3f)) StartReload(true);
    // Reverse under load, brake, crouch, then interrupt a second crouch.
    if(Cross(11.3f) || Cross(12.65f) || Cross(13.9f) || Cross(14.28f)) Locomotion.Toggle(EPosture::Crouched);
    if(T>=9.) Aim.Pitch=-88.*FMath::SmoothStep(9.f,9.17f,T)+56.*FMath::SmoothStep(11.05f,11.29f,T);
    const double Side=T>=9.2 && T<9.95?1.:T>=9.95 && T<10.7?-1.:0.;
    const double Before=View->GetComponentLocation().Z;
    MovePlayer(FVector(T>2.92 && T<5.6?1.:0.,Side,0),false,Dt);
    View->SetRelativeRotation(Aim);
    UpdatePlayerBody(Dt);
    PoseWeapon(Dt);
    ensureAlways(Locomotion.Depth>=0. && Locomotion.Depth<=FRangeMovement::CrouchDepth &&
        Locomotion.Flat()==0. && Locomotion.Glance==0. && Locomotion.Pull==0.);
    if(T>9.)
    {
        const double Z=View->GetComponentLocation().Z;
        ensureAlways(FMath::Abs(Z-Before)<260.*Dt);
        if(Cross(9.8f)) ensureAlways(Locomotion.HipLag.Y>3. && Locomotion.Velocity.Y>240.);
        if(Cross(10.78f)) ensureAlways(Locomotion.Velocity.Y<0 && Locomotion.Velocity.Y> -245.);
        if(Cross(11.18f)) ensureAlways(Locomotion.Velocity.IsNearlyZero() && Locomotion.HipLag.Size()<.2);
        if(T>11.4 && T<11.74) ensureAlways(Before>Z);
        if(Cross(12.5f)) ensureAlways(FMath::IsNearlyEqual(Z,115.,1.));
        if(Cross(15.1f)) ensureAlways(FMath::IsNearlyEqual(Z,163.,1.));
    }
    int N=0;
    for(float At:{.2f,.75f,1.3f,1.9f,2.4f,2.75f,3.12f,3.36f,3.62f,3.92f,4.24f,4.54f,4.75f,5.45f,6.f,6.85f,7.8f,8.6f,
        9.33f,9.62f,9.96f,10.12f,10.47f,10.81f,11.16f,11.48f,11.7f,11.86f,12.f,12.16f,12.46f,14.39f,15.1f,
        1.99f,2.06f,2.13f,2.19f,2.27f,5.12f,5.26f,5.56f,
        1.72f,1.78f,1.82f,1.86f,1.93f,1.96f,2.02f,2.1f})
    {
        if(Cross(At))
        {
            const double Z=View->GetComponentLocation().Z;
            ensureAlways(Gait.Ready && Z>32 && Z<165);
            if(N==1 || N==16) ensureAlways(FMath::IsNearlyEqual(Z,115.,1.));
            if(N==5 || N==11 || N==12) ensureAlways(FMath::IsNearlyEqual(Z,115.,1.));
            if(N==17) ensureAlways(FMath::IsNearlyEqual(Z,163.,1.));
            UE_LOG(LogTemp,Display,TEXT("Posture check %d height=%.1f speed=%.1f"),N,Z,Locomotion.Velocity.Size());
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Body%d.png"),N),true,false);
        }
        ++N;
    }
    if(T>15.35) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
}

void ARangeShooter::CheckPlayerBody(float Dt)
{
    if(TestTime==0){EnterBay(7);Select(2);Aim=FRotator::ZeroRotator;}
    const float T=TestTime+=Dt;
    auto Cross=[&](float At){return T>=At && T-Dt<At;};
    Aim.Pitch=-89.*FMath::SmoothStep(.2f,.92f,T);
    Aim.Yaw=85.*FMath::SmoothStep(3.8f,4.35f,T);
    FVector Input=FVector::ZeroVector;
    if(T>1.3 && T<2.35) Input.X=1;
    if(T>2.55 && T<3.55) Input.Y=1;
    if(T>4.7 && T<5.6) Input.X=1;
    if(T>8.8 && T<9.65) Input.X=-1;
    if(T>10.6 && T<11.2) Input.X=1;
    if(T>=11.2 && T<11.85) Input.X=-1;
    if(T>=11.85 && T<12.55) Input.Y=-1;
    if(T>=12.55 && T<13.25) Input.Y=1;
    if(T>=13.25 && T<14.05) Input=FVector(1,-1,0);
    if(T>=14.05 && T<14.85) Input=FVector(-1,1,0);
    if(Cross(10.5f)) Select(2);
    Zoom=T>6. && T<6.65;
    if(Cross(6.8f)){Select(0);StartReload(true);}
    // Long uninterrupted passes for comparing world-space shoe travel.
    const bool Review=FParse::Param(FCommandLine::Get(),TEXT("GaitReview"));
    if(Review && T>=15.5)
    {
        if(Cross(15.5f)){EnterBay(7);Select(2);}
        Aim=FRotator(-89.,0.,0.);
        if(T<17.4) Input.Y=-1;
        else if(T<19.5) Input.Y=1;
        else if(T<19.78) Input.Y=-1;
        else if(T<20.05) Input.Y=1;
        if(T>=20.5)
        {
            Aim.Yaw=90.;
            if(Cross(20.5f)) ResetMovement();
            if(T<22.6) Input.X=1;
            else if(T<23.25) Input.X=-1;
        }
    }
    MovePlayer(Input,T>4.7,Dt);
    View->SetRelativeRotation(Aim);
    UpdatePlayerBody(Dt);
    PoseWeapon(Dt);
    if(Cross(.2f))
    {
        for(const auto& Clip:BodyClips) ensureAlways(Clip!=nullptr);
        ensureAlways(PlayerBody->RequiredBones.GetCompactPoseNumBones()==PlayerBody->BoneSpaceTransforms.Num());
    }
    if(Cross(2.f)) ensureAlways(Gait.Weights[1]>.98 && Gait.Weights[2]<.01);
    if(Cross(5.4f)) ensureAlways(Gait.Weights[2]>.95);
    if(Cross(11.7f)) ensureAlways(Gait.Weights[0]>.95);
    if(Cross(12.45f)) ensureAlways(Gait.Weights[3]>.95);
    if(Cross(13.15f)) ensureAlways(Gait.Weights[4]>.95);
    if(Cross(14.75f)) ensureAlways(Gait.Weights[10]>.90);
    if(Cross(15.25f)) for(double W:Gait.Weights) ensureAlways(W<.01);
    const auto& Local=PlayerBody->BoneSpaceTransforms;
    const auto& Ref=TargetMesh->GetRefSkeleton();
    auto Joint=[&](FName Name)
    {
        FTransform Chain=FTransform::Identity;
        for(int I=Ref.FindBoneIndex(Name);I>=0;I=Ref.GetParentIndex(I))
        {
            ensureAlways(!Local[I].ContainsNaN());
            if(I!=Ref.FindBoneIndex("pelvis"))
                ensureAlways(Local[I].GetLocation().Equals(Ref.GetRefBonePose()[I].GetLocation(),.01));
            Chain*=Local[I];
        }
        return Chain.GetLocation();
    };
    const FVector L=Joint("foot_l"),R=Joint("foot_r");
    ensureAlways(L.X-R.X>12. && Joint("calf_l").X>Joint("calf_r").X);
    ensureAlways(L.Size2D()<60 && R.Size2D()<60);
    UE_LOG(LogTemp,Display,TEXT("Body stride %.3f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f"),
        T,L.X,L.Y,L.Z,R.X,R.Y,R.Z,Gait.Weights[1],Gait.Weights[0],Gait.Weights[2],Gait.Weights[3],Gait.Weights[4]);
    if(Review)
    {
        const FTransform Frame=PlayerBody->GetComponentTransform();
        auto Mark=[&](FName Name){return Frame.TransformPosition(Joint(Name));};
        const FVector A=Mark("foot_l"),B=Mark("foot_r"),C=Mark("ball_l"),D=Mark("ball_r");
        const FVector V=Locomotion.Velocity;
        ensureAlways(C.Z>=0. && D.Z>=0.);
        UE_LOG(LogTemp,Display,TEXT("Shoe %.4f %.2f %.2f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f"),
            T,V.X,V.Y,A.X,A.Y,A.Z,B.X,B.Y,B.Z,C.X,C.Y,C.Z,D.X,D.Y,D.Z);
        if(Cross(.1f)) for(FName Name:{FName("pelvis"),FName("thigh_l"),FName("calf_l"),FName("foot_l"),FName("ball_l"),FName("foot_r"),FName("ball_r")})
            UE_LOG(LogTemp,Display,TEXT("Body bind %s %s"),*Name.ToString(),*ArmBind[Ref.FindBoneIndex(Name)].GetLocation().ToString());
        if(T>15.5 && (Cross(16.15f) || Cross(16.28f) || Cross(16.41f) || Cross(16.54f)
            || Cross(19.72f) || Cross(19.94f) || Cross(22.8f) || (T>21. && T<21.59)))
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("StrideView%d.png"),FMath::RoundToInt(T*1000)),true,false);
    }
    int N=0;
    for(float At:{.15f,.66f,.76f,.84f,1.2f,1.65f,1.81f,2.12f,3.1f,3.7f,4.15f,4.64f,5.14f,5.89f,6.45f,7.2f,8.7f,9.3f,10.35f,11.1f,11.7f,12.45f,13.15f,13.95f,14.75f,15.2f})
    {
        if(Cross(At))
        {
            ensureAlways(Gait.Ready && !PlayerBody->IsCollisionEnabled());
            UE_LOG(LogTemp,Display,TEXT("Body check %d pitch=%.1f speed=%.1f left=%s right=%s"),N,Aim.Pitch,
                Locomotion.Velocity.Size(),*PlayerBody->GetSocketLocation("foot_l").ToCompactString(),*PlayerBody->GetSocketLocation("foot_r").ToCompactString());
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Gait%d.png"),N),true,false);
        }
        ++N;
    }
    if(T>(Review?23.8:15.3)) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
}

void ARangeShooter::SetupBodyClips()
{
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("BakePlayerGait")))
    {
        extern void BakePlayerGait(ARangeShooter&);
        BakePlayerGait(*this);
        FPlatformMisc::RequestExit(false);
        return;
    }
#endif
    static_assert(UE_ARRAY_COUNT(PlayerGait::Cycles)==UE_ARRAY_COUNT(BodyClips));
    if(!TargetMesh) return;
    for(int I=0;I<UE_ARRAY_COUNT(BodyClips);++I)
    {
        const FString Path=FString::Printf(TEXT("/Game/FirstPerson/AS_FP_%s.AS_FP_%s"),PlayerGait::Cycles[I].Asset,PlayerGait::Cycles[I].Asset);
        auto* Clip=LoadObject<UAnimSequence>(nullptr,*Path,nullptr,LOAD_NoWarn);
        if(Clip && Clip->GetSkeleton()==TargetMesh->GetSkeleton() && Clip->IsValidToPlay()
            && Clip->GetAdditiveAnimType()==AAT_None && Clip->GetPlayLength()>0 && Clip->GetNumberOfSampledKeys()>1)
            BodyClips[I]=Clip;
        else UE_LOG(LogTemp,Warning,TEXT("Unavailable body clip %s, using fallback"),*Path);
    }
}

bool ARangeShooter::SampleBodyClips(const FVector& Travel,double Distance,double Dt,FTransform (&CrouchFeet)[2])
{
    auto& Local=PlayerBody->BoneSpaceTransforms;
    const FBoneContainer& Bones=PlayerBody->RequiredBones;
    if(!BodyClips[0] || !Bones.IsValid() || Bones.GetCompactPoseNumBones()!=Local.Num()) return false;

    // Blend between the two directions bracketing actual travel. A diagonal
    // has its own contact keys because averaging two full strides cuts reach.
    auto& G=Gait;
    const double Speed=Travel.Size2D();
    // Aimed crouch movement is slower than the standing walk blend.
    // Reach full foot contact by the slowest sustained crouch speed.
    const double Low=Locomotion.Low();
    const double Drive=FMath::SmoothStep(3.,FMath::Lerp(82.,48.,Low),Speed);
    const double Run=Travel.X>0 && BodyClips[2]?FMath::SmoothStep(285.,355.,Speed):0.;
    const bool Right=Travel.Y>0;
    const int Side=Right?4:3;
    static_assert(UE_ARRAY_COUNT(G.Weights)==UE_ARRAY_COUNT(BodyClips));
    double Target[UE_ARRAY_COUNT(G.Weights)]={};
    auto AddDirection=[&](int Straight,int Diagonal,double Weight)
    {
        if(Weight<=0.) return;
        const auto& Diag=PlayerGait::Cycles[Diagonal];
        const double X=FMath::Abs(Travel.X),Y=FMath::Abs(Travel.Y);
        const double A=X/FMath::Abs(Diag.Forward),B=Y/FMath::Abs(Diag.Right);
        const double Along=BodyClips[Diagonal]?FMath::Min(A,B):0.;
        const double F=(X-Along*FMath::Abs(Diag.Forward))/PlayerGait::Cycles[Straight].Length();
        const double L=(Y-Along*FMath::Abs(Diag.Right))/PlayerGait::Cycles[Side].Length();
        const double Scale=Weight/(Along+F+L);
        Target[Travel.X<0?0:Straight]+=F*Scale;
        Target[Side]+=L*Scale;
        Target[Diagonal]+=Along*Scale;
    };
    // Weight zero indexes the walk played backwards, idle is the remainder.
    AddDirection(1,(Travel.X<0?9:5)+int(Right),Drive*(1.-Run));
    AddDirection(2,7+int(Right),Drive*Run);
    double Previous=0.;
    for(double W:G.Weights) Previous+=W;
    if(Previous<.001 && Drive>0.)
    {
        const bool RightFirst=FMath::Abs(Travel.Y)>FMath::Abs(Travel.X)?Right:Travel.X>0.;
        G.Phase=RightFirst?.5:0.;
    }
    // At a reversal preserve which shoe is forward (or outside). Reflect
    // the incoming phase around support, leaving outgoing keys continuous.
    int Strongest=0;
    for(int I=1;I<UE_ARRAY_COUNT(Target);++I)
        if(Target[I]>Target[Strongest]) Strongest=I;
    if(Previous<.001) G.Dominant=INDEX_NONE;
    auto Direction=[](int Index)
    {
        if(Index==0) return FVector2D(-1.,0.);
        const auto& Clip=PlayerGait::Cycles[Index];
        return FVector2D(Clip.Forward,Clip.Right).GetSafeNormal();
    };
    if(Drive>0.)
    {
        const int Old=G.Dominant;
        const double Offset=Old==INDEX_NONE?0.:G.PhaseOffset[Old];
        for(int I=0;I<UE_ARRAY_COUNT(Target);++I)
        {
            if(Target[I]<=0. || I==Old || G.Weights[I]>.04) continue;
            const bool Reverse=Old!=INDEX_NONE && FVector2D::DotProduct(Direction(I),Direction(Old))<-.65;
            G.PhaseOffset[I]=Reverse?FMath::Fmod(3.5-2.*G.Phase-Offset,1.):Offset;
        }
        G.Dominant=Strongest;
    }
    double Idle=1.;
    FVector2D Stride=FVector2D::ZeroVector;
    for(int I=0;I<UE_ARRAY_COUNT(G.Weights);++I)
    {
        const int Index=I==0?1:I;
        const auto& Cycle=PlayerGait::Cycles[Index];
        Stride+=FVector2D(I==0?-Cycle.Forward:Cycle.Forward,Cycle.Right)*Target[I];
        const double Wanted=BodyClips[Index]?Target[I]:0.;
        G.Weights[I]+=(Wanted-G.Weights[I])*(1.-FMath::Exp(-Dt*(Drive<.5?20.:23.)));
        Idle-=G.Weights[I];
    }
    // Integrate distance after collision. Keep the weapon and camera clock
    // independent so correcting foot speed cannot change the sight picture.
    if(Drive>0. && Stride.SizeSquared()>UE_SMALL_NUMBER)
        G.Phase=FMath::Fmod(G.Phase+Distance*Drive/(Stride.Size()*PlayerGait::StrideScale(Low)),1.);
    G.IdleTime=FMath::Fmod(G.IdleTime+Dt,double(BodyClips[0]->GetPlayLength()));
    FMemMark Mark(FMemStack::Get());
    FCompactPose Pose;
    Pose.SetBoneContainer(&Bones);
    FBlendedCurve Curve;
    Curve.InitFrom(Bones);
    double Total=0;
    auto Sample=[&](const UAnimSequence* Clip,double Seconds,double Weight,int Index)
    {
        if(Weight<.0001) return;
        UE::Anim::FStackAttributeContainer Attributes;
        FAnimationPoseData Data(Pose,Curve,Attributes);
        Clip->GetAnimationPose(Data,FAnimExtractContext(Seconds));
        Total+=Weight;
        const auto& Ref=TargetMesh->GetRefSkeleton();
        for(FName Name:{FName("pelvis"),FName("thigh_l"),FName("calf_l"),FName("foot_l"),
                       FName("thigh_r"),FName("calf_r"),FName("foot_r")})
        {
            const int Id=Ref.FindBoneIndex(Name);
            if(Id==INDEX_NONE) continue;
            const FTransform& Key=Pose[FCompactPoseBoneIndex(Id)];
            Local[Id].SetRotation(FQuat::Slerp(Local[Id].GetRotation(),Key.GetRotation(),Weight/Total));
            if(Name!="pelvis") continue;
            FVector Position=Key.GetTranslation();
            if(Inspection.Active && !Inspection.Raw && Low>0. && Index!=0 && !PlayerGait::Cycles[Index].Sprint)
            {
                // The bake dips the standing pelvis at full leg extension.
                // Bent knees have reach to spare. Keep the cycle mean and
                // support phase, without passing those dips into the spine.
                // Shoe sampling below still uses the unmodified clip.
                const double Phase=2.*PI*Seconds/Clip->GetPlayLength();
                const double Drop=PlayerGait::Cycles[Index].Forward==0. ? 8.25 : 7.1;
                const FVector Offset(-.85*FMath::Sin(Phase),0.,.45*FMath::Cos(2.*Phase)-Drop);
                const FTransform& RootBind=ArmBind[Ref.GetParentIndex(Id)];
                const FVector Support=RootBind.InverseTransformPosition(ArmBind[Id].GetLocation()+Offset);
                Position=FMath::Lerp(Position,Support,Low);
            }
            Local[Id].SetTranslation(FMath::Lerp(Local[Id].GetTranslation(),Position,Weight/Total));
        }
        if(Low<=0.) return;
        // Retain the original pelvis clock. Sample each shoe on its own
        // contact timeline so extending support doesn't freeze the other leg.
        const auto& Cycle=PlayerGait::Cycles[Index];
        const int Pelvis=Ref.FindBoneIndex("pelvis");
        for(int Foot=0;Foot<2;++Foot)
        {
            double Scale=1.;
            if(Index!=0)
            {
                const double Support=Cycle.Forward==0. ? .365 : (Cycle.Right==0. ? .47 : .415);
                const double Contact=FMath::Lerp(Cycle.Contact,Support,Low);
                const double Center=Foot ? .25 : .75;
                const double Offset=FMath::Fmod(Seconds/Clip->GetPlayLength()-Center+1.5,1.)-.5;
                const double D=FMath::Abs(Offset);
                const double Rate=Cycle.Contact/Contact;
                // Linear during support, then smoothly catch up in swing.
                const double Swing=FMath::SmoothStep(Contact*.5,.5,D);
                const double Warped=Rate*Offset+FMath::Sign(Offset)*.5*(1.-Rate)*Swing;
                const double Time=FMath::Fmod(Center+Warped+1.,1.)*Clip->GetPlayLength();
                Clip->GetAnimationPose(Data,FAnimExtractContext(Time));
                Scale=PlayerGait::StrideScale(Low)/Rate;
            }
            int Bone=Ref.FindBoneIndex(Foot?"foot_r":"foot_l");
            FTransform Shoe=FTransform::Identity;
            for(;Bone!=INDEX_NONE;Bone=Ref.GetParentIndex(Bone))
            {
                Shoe*=Pose[FCompactPoseBoneIndex(Bone)];
                if(Bone==Pelvis) break;
            }
            Shoe*=ArmBind[Ref.GetParentIndex(Pelvis)];
            const double Lane=Foot ? -8.5 : 8.5;
            FVector Location=Shoe.GetLocation();
            Location.X=Lane+(Location.X-Lane)*Scale;
            if(Cycle.Right!=0.)
            {
                // Trim the wide shuffle without reducing planted foot speed.
                Location.X+=(Foot ? 2. : -2.)*Low;
                if(Cycle.Forward==0.) Location.Z=FMath::Lerp(Location.Z,8.4,.22*Low);
            }
            Location.Y*=Scale;
            Shoe.SetLocation(Location);
            CrouchFeet[Foot].BlendWith(Shoe,Weight/Total);
        }
    };
    Sample(BodyClips[0],G.IdleTime,Idle,0);
    for(int I=0;I<UE_ARRAY_COUNT(G.Weights);++I)
    {
        const UAnimSequence* Clip=BodyClips[I==0?1:I];
        const double U=FMath::Fmod(G.Phase+G.PhaseOffset[I],1.);
        const double Phase=I==0?FMath::Fmod(1.5-U,1.):U;
        if(Clip) Sample(Clip,Phase*Clip->GetPlayLength(),G.Weights[I],I==0?1:I);
    }
    return Total>0;
}
