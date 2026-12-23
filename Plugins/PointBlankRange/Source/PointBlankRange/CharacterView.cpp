#include "PointBlankRange.h"
#include "PlayerGait.h"
#include "OperatorHeadFit.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "SkeletalRenderPublic.h"

void ARangeShooter::EndInspection()
{
    if(!Inspection.Active) return;
    if(OperatorHead) OperatorHead->SetHiddenInGame(true);
    Inspection=FCharacterView();
    Weapon->GetAttachParent()->SetRelativeLocationAndRotation(FVector::ZeroVector,FQuat::Identity);
    Arms->SetHiddenInGame(false);
    // A bay change or picker can return before the next normal pose update.
    if(ArmBind.Num() && PlayerBody->GetSkinnedAsset()) UpdatePlayerBody(0);
}

void ARangeShooter::InspectCamera(FMinimalViewInfo& Out) const
{
    // Only replace the rendered POV. View still drives the live weapon, sights,
    // recoil, shot traces and movement. Keep the same pawn as the view target.
    const double Flat=Locomotion.Flat();
    FVector Pivot=GetActorLocation()+FRotator(0,Aim.Yaw,0).RotateVector(
        FVector(-3.-50.*Flat,0.,-72.-25.*Locomotion.Low()-38.*Flat));
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("PitchDetail")))
        Pivot.Z+=FMath::Lerp(38.,79.,FMath::SmoothStep(0.,65.,Aim.Pitch));
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("HeadFitCheck")) && Inspection.Distance<160.)
    {
        Pivot=PlayerBody->GetSocketLocation("head");
        Pivot.Z-=6.;
    }
    Pivot.X=FMath::Max(-272.,Pivot.X);
    const double Range=Inspection.Distance;
    const FRotator Orbit(Inspection.Elevation,Aim.Yaw+Inspection.Azimuth,0.);
    auto ClearOffset=[&](FVector Offset)
    {
        Offset.Z=FMath::Max(Offset.Z,18.-Pivot.Z);
        // The rear panel is visual only. Solid cover and walls belong to
        // the shooter, so ignoring the owner would skip scenery too.
        if(Pivot.X+Offset.X< -278.) Offset*=(-278.-Pivot.X)/Offset.X;
        FHitResult Hit;
        if(GetWorld()->SweepSingleByChannel(Hit,Pivot,Pivot+Offset,FQuat::Identity,
            ECC_Visibility,FCollisionShape::MakeSphere(12.f)))
            Offset*=FMath::Max(0.,double(Hit.Time)-.01);
        return Offset;
    };
    FVector Offset=ClearOffset(Orbit.Vector()*Range);
    // If backed against a wall, look over it instead of going inside the pawn.
    if(Offset.Size()<135.)
    {
        const FVector High=ClearOffset(FRotator(65.,Orbit.Yaw,0.).Vector()*Range);
        if(High.SizeSquared()>Offset.SizeSquared()) Offset=High;
        if(Offset.Size()<135.) Offset=ClearOffset(FVector(0,0,Range));
    }
    Out.Location=Pivot+Offset;
    Out.Rotation=(-Offset).Rotation();
    // Widen only when obstructed. Manual zoom still permits a close-up.
    const double Framing=FMath::Clamp(Range/FMath::Max(1.,Offset.Size()),1.,1.8);
    Out.FOV=2.*FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(FMath::DegreesToRadians(36.))*Framing));
}

void ARangeShooter::PresentCharacter()
{
    // Raw mode is precisely the owner render stack, including the second
    // Manny used as a first-person sleeve rig. No other pawn is spawned.
    auto& Body=PlayerBody->BoneSpaceTransforms;
    const auto& Hands=Arms->BoneSpaceTransforms;
    const bool Combine=!Inspection.Raw && TargetMesh && Body.Num()==ArmBind.Num() &&
        Body.Num()==Hands.Num() && !Body.IsEmpty();
    Arms->SetHiddenInGame(Combine);
    if(!Combine)
    {
        if(OperatorHead) OperatorHead->SetHiddenInGame(true);
        return;
    }
    const auto& Ref=TargetMesh->GetRefSkeleton();
    const int Neck=Ref.FindBoneIndex("neck_01");
    // Reveal the live aim pose without erasing the neck rotation.
    if(Neck>=0) Body[Neck].SetScale3D(Ref.GetRefBonePose()[Neck].GetScale3D());
    // Pitching the eye rig straight down puts its grips inside the ribcage.
    // Translate the complete grip frame together, leaving View and shot rays alone.
    const FRotator Facing(0,Aim.Yaw,0);
    const double Standing=1.-Locomotion.Flat();
    // Move all grip targets with the lifted pelvis, including the belt arc.
    const double PoseDepth=Locomotion.Depth-PlayerGait::CrouchLift(Locomotion.Low());
    const double Phase=ReloadAge<0?0.:ReloadAge/ReloadDuration();
    const double Service=CharacterReloadWeight(Phase);
    FVector PocketShift=FVector::ZeroVector;
    const double Down=FMath::SmoothStep(5.,55.,-Aim.Pitch)*Standing;
    auto Chain=[&](const TArray<FTransform>& Pose,int Index)
    {
        FTransform ResultPose=FTransform::Identity;
        for(;Index>=0;Index=Ref.GetParentIndex(Index)) ResultPose*=Pose[Index];
        return ResultPose;
    };
    const bool Pistol=Caliber==0, Rifle=!Pistol;
    const double Ads=FMath::Clamp(double(Sight),0.,1.);
    // Carry already responds to aim input. Applying the sight blend a
    // second time would double the lift speed when aiming out of sprint.
    const double Run=Gait.Carry*(1.-FMath::SmoothStep(6.,63.,FMath::Abs(Aim.Pitch)));
    const FVector Gun=Facing.UnrotateVector(Weapon->GetComponentLocation()-GetActorLocation());
    auto* Grip=Weapon->GetAttachParent();
    const FQuat Eye=View->GetComponentQuat();
    const double Above=FMath::SmoothStep(15.,75.,Aim.Pitch)*Standing;
    const double Solve=Standing;
    if(Standing>0.)
    {
        // Hand-keyed from the side/front demo, in cm from the standing eye
        // height. Extend to ready first, then lift onto the sight line.
        const double Rise=FMath::Clamp(Aim.Pitch/89.,0.,1.);
        const double Up=FMath::Sin(Rise*PI*.5);
        const double Overhead=1.-FMath::Cos(Rise*PI*.5);
        const double Dip=FMath::Clamp(-Aim.Pitch/89.,0.,1.);
        const double Arc=FMath::Sin(Dip*PI*.5);
        const double Swing=Gait.ShoulderSwing;
        FVector Ready=Pistol?FVector(51.+4.*Ads,1.,-25.+18.*Ads):
            FVector(41.+4.*Ads,12.-4.*Ads,-20.+12.*Ads);
        // Sweep over the shoulders as the spine extends. Move the grips
        // farther down and out on the opposite arc to clear the face.
        const FVector High=Pistol?FVector(-16.-6.*Ads,1.,24.+4.*Ads):FVector(-19.-4.*Ads,16.,18.+2.*Ads);
        Ready.X=FMath::Lerp(Ready.X,High.X,Overhead)-6.*FMath::Sin(PI*Rise);
        Ready.Y=FMath::Lerp(Ready.Y,High.Y,Overhead);
        Ready.Z=FMath::Lerp(Ready.Z,High.Z,Up);
        const FVector Vertical=Pistol?FVector(48.,1.,-76.):FVector(46.,15.,-76.);
        Ready.X=FMath::Lerp(Ready.X,Vertical.X,Arc*Arc)+(Rifle?5.:0.)*FMath::Square(FMath::Sin(PI*Dip));
        Ready.Y=FMath::Lerp(Ready.Y,Vertical.Y,Down);
        Ready.Z=FMath::Lerp(Ready.Z,Vertical.Z,Arc);
        // Translate both hands together with the forward fold. Rifle sight
        // alignment below takes its position directly from the clavicle.
        const double Hunch=PlayerGait::CrouchLean(Locomotion.Low(),Aim.Pitch);
        Ready+=FVector(Pistol?13.:10.,0.,-7.+(Pistol?6.*Ads:0.))*Hunch;
        if(Rifle && Ads>0.)
        {
            // Seat the rubber pad (-43 cm, centered 3.4 cm below the
            // bore) just inside the firing shoulder, then free it for steep aim.
            const int Right=Ref.FindBoneIndex("upperarm_r");
            const FTransform Clavicle=Chain(Body,Ref.GetParentIndex(Right))*PlayerBody->GetComponentTransform();
            const FVector Socket=Clavicle.TransformPosition(Ref.GetRefBonePose()[Right].GetLocation());
            const FVector Pocket=Facing.UnrotateVector(Socket-GetActorLocation())+FVector(8.4,-6.5+3.*Hunch,12.+PoseDepth-4.*Hunch);
            const FVector Seated=Pocket+FRotator(Aim.Pitch,0,0).RotateVector(FVector(43.,0.,3.4));
            Ready=FMath::Lerp(Ready,Seated,Ads*(1.-FMath::SmoothStep(2.,32.,FMath::Abs(Aim.Pitch))));
        }
        const FVector Close=Pistol?FVector(33.,2.+Swing,-43.):FVector(26.+Swing,-4.+2.*Swing,-52.);
        const FRotator Sling=Pistol?FRotator(-15.,2.*Swing,-3.):
            FRotator(-46.+2.*Swing,-48.+6.*Swing,-8.);
        FQuat Target=Recoil->WeaponOffset.GetRotation()*FQuat::Slerp(FQuat::Identity,Sling.Quaternion(),Run);
        FVector Goal=FMath::Lerp(Ready,Close,Run);
        Goal.Z-=PoseDepth;
        Goal+=Facing.UnrotateVector(Locomotion.EyeOffset)+FRotator(Aim.Pitch,0.,0.).RotateVector(
            Recoil->WeaponOffset.GetLocation()+Locomotion.WeaponOffset*(1.-Ads));
        if(Service>0.)
        {
            // Work in the yaw frame. The viewmodel pivots at the eye, but
            // the reload belongs in front of the moving upper chest.
            const FTransform Spine=Chain(Body,Ref.FindBoneIndex("spine_05"))*PlayerBody->GetComponentTransform();
            const FVector Chest=Facing.UnrotateVector(Spine.GetLocation()-GetActorLocation());
            const double Look=Aim.Pitch/89.;
            const double Pull=FMath::SmoothStep(.25,.42,Phase)*(1.-FMath::SmoothStep(.50,.70,Phase));
            const double Seat=FMath::SmoothStep(.63,.71,Phase)*(1.-FMath::SmoothStep(.71,.79,Phase));
            const FVector Center=Chest+FVector((Pistol?36.:46.)+2.*Pull,4.+Swing,
                -4.+6.*Look-2.*Pull+1.4*Seat);
            const FRotator Tilt(-4.+12.*Look-3.*Pull+2.*Seat,(Pistol?-18.:-22.)-3.*Pull,21.+5.*Pull);
            Target=FQuat::Slerp(Target,Eye.Inverse()*Facing.Quaternion()*Tilt.Quaternion(),Service);
            Goal=FMath::Lerp(Goal,Center,Service);
            // Bow the upward sweep out around the face. Leave the stock
            // outside the cheek on the way up from a downward aim.
            const double ArcWeight=4.*Service*(1.-Service);
            Goal.X+=ArcWeight*(3.+26.*Up);
            Goal.Y+=ArcWeight*Arc*(Pistol?2.:6.);
        }
        if(Gesture.Lower>0.)
        {
            // Keep the one-handed carry beside the chest on steep looks.
            // When loading cargo, free the support hand and tuck the long
            // gun beside the right hip before the cargo slides past the body.
            const bool Push=Gesture.Action==EOperatorGesture::Push;
            const FRotator Low=Push?FRotator(-61.+Aim.Pitch*.07,23.,-12.):FRotator(-32.+Aim.Pitch*.11,7.,-10.);
            const FVector Carry=Push?FVector(24.,Pistol?25.:31.,-47.-PoseDepth):FVector(Pistol?32.:39.,19.,-37.-PoseDepth);
            Target=FQuat::Slerp(Target,Eye.Inverse()*Facing.Quaternion()*Low.Quaternion(),Gesture.Lower);
            Goal=FMath::Lerp(Goal,Carry,Gesture.Lower);
        }
        const FQuat Delta=FQuat::Slerp(FQuat::Identity,Target*Weapon->GetRelativeRotation().Quaternion().Inverse(),Standing);
        const FVector Pivot=Weapon->GetRelativeLocation()*Grip->GetRelativeScale3D();
        const FVector Shift=Eye.UnrotateVector(Facing.RotateVector((Goal-Gun)*Standing));
        Grip->SetRelativeLocationAndRotation(Pivot+Shift-Delta.RotateVector(Pivot),Delta);
        // Compress the viewmodel's offscreen exchange into a reachable
        // belt arc. Apply the same world displacement to the gripping hand.
        const double Away=FMath::SmoothStep(.34,.46,Phase)*(1.-FMath::SmoothStep(.48,.595,Phase));
        if(Away>0.)
        {
            const FVector Pocket=GetActorLocation()+Facing.RotateVector(FVector(20.,-20.,-62.-PoseDepth));
            const FVector Source=Grip->GetComponentTransform().TransformPosition(FVector(27,-23,-44));
            PocketShift=(Pocket-Source)*(Away*Standing);
            Magazine->AddWorldOffset(PocketShift);
        }
    }
    // The remote carry has just moved the grip parent. Re-solve the free
    // hand against its world target in this final frame, before copying bones.
    if(Gesture.Reach>0.) PoseHands(0.,FTransform::Identity);
    // Use the live camera-space arms, including reload and finger motion.
    // Rebase at each shoulder to keep the hand/weapon relation in world space.
    for(FName Name:{FName("upperarm_l"),FName("upperarm_r")})
    {
        const int Upper=Ref.FindBoneIndex(Name);
        if(Upper<0) continue;
        FTransform Arm=Chain(Hands,Upper)*Arms->GetComponentTransform();
        const FTransform Parent=Chain(Body,Ref.GetParentIndex(Upper))*PlayerBody->GetComponentTransform();
        for(int I=Upper+1;I<Body.Num();++I)
            if(Ref.BoneIsChildOf(I,Upper)) Body[I]=Hands[I];

        // Keep the original pivot for crawling.
        const int Lower=Ref.FindBoneIndex(Name=="upperarm_l"?"lowerarm_l":"lowerarm_r");
        if(Lower>=0)
        {
            const FTransform Source=Arm;
            FTransform Elbow=Hands[Lower]*Arm;
            const FVector Socket=Parent.TransformPosition(Ref.GetRefBonePose()[Upper].GetLocation());
            const FVector Original=Arm.GetLocation()-Elbow.GetLocation();
            const FVector Axis=Socket-Elbow.GetLocation();
            const FQuat Swing=FQuat::FindBetweenVectors(Original,Axis);
            Arm.SetLocation(Elbow.GetLocation()+Swing.RotateVector(Original));
            Arm.SetRotation((Swing*Arm.GetRotation()).GetNormalized());
            const bool Left=Name=="upperarm_l";
            const int Wrist=Ref.FindBoneIndex(Left?"hand_l":"hand_r");
            if(Solve>0. && Wrist>=0)
            {
                // Blend the shoulder and pole, then intersect the two limb
                // spheres. Interpolating elbows directly shortens the forearm.
                FTransform Hand=Hands[Wrist]*Elbow;
                const FVector OriginalForearm=Hand.GetLocation()-Elbow.GetLocation();
                if(Left) Hand.AddToTranslation(PocketShift);
                const FVector End=Hand.GetLocation(), Old=Elbow.GetLocation();
                const double A=Original.Size(), B=OriginalForearm.Size();
                const FVector Span=End-FMath::Lerp(Arm.GetLocation(),Socket,Solve);
                const FVector Dir=Span.GetSafeNormal();
                // Ease into full extension. A hard reach limit makes the
                // bend radius snap to zero as the supporting elbow straightens.
                const double Limit=A+B-6.;
                const double Reach=Span.Size();
                double D=FMath::Clamp(Reach,FMath::Abs(A-B)+.01,A+B-.01);
                if(Reach>Limit)
                    D=FMath::Lerp(D,Limit+5.5*(1.-FMath::Exp((Limit-Reach)/5.5)),Solve);
                FVector Root=End-Dir*D;
                const double Along=(D*D+A*A-B*B)/(2.*D);
                const FVector Out=Facing.RotateVector(FVector(-.35,Left?-1.:1.,-.85));
                // A vertical grip needs the elbow above the wrist. Project
                // the hand's neutral forearm direction onto the bend circle.
                const FQuat Change=Hand.GetRotation()*ArmBind[Wrist].GetRotation().Inverse();
                const FVector Neutral=Change.RotateVector((ArmBind[Wrist].GetLocation()-ArmBind[Lower].GetLocation()).GetSafeNormal());
                // Bring the firing elbow down alongside the ribs without
                // moving either grip or the shoulder pocket. Retain the
                // diagonal sprint carry and the clearance at steep pitch.
                const double Tuck=Rifle && !Left?(1.-Run)*(1.-FMath::SmoothStep(8.,46.,FMath::Abs(Aim.Pitch))):0.;
                const FVector RunPole=Pistol?Out*.42-Neutral:Out*.65-Neutral*.74+
                    Facing.RotateVector(FVector(0.,-.45,-.5))*Tuck;
                const FVector AimPole=Out*.30-Neutral*1.6+
                    FVector::DownVector*(Pistol?.25:Rifle && !Left?.46:0.)+
                    Facing.RotateVector(FVector(0,Left && Caliber==0?-.23:0.,0.));
                const FVector Preferred=FMath::Lerp(RunPole,AimPole,Down);
                const FVector Raised=Facing.RotateVector(FVector(.8,Left?-.8:.8,-.25))-Neutral;
                const FVector ServicePole=Facing.RotateVector(FVector(-.35,Left?-.8:.72,-1.))-.48*Neutral;
                FVector BendTarget=FMath::Lerp(FMath::Lerp(Preferred,Raised,Above),ServicePole,Service);
                // Keep the firing elbow behind the relaxed grip as the other
                // arm reaches. The aimed wrist pole would flare it above the ribs.
                const double Push=!Left && Gesture.Action==EOperatorGesture::Push?Gesture.Lower:0.;
                if(Push>0.) BendTarget=FMath::Lerp(BendTarget,Facing.RotateVector(FVector(-.85,.28,-1.)),Push);
                const FVector Pole=FMath::Lerp((Old-End).GetSafeNormal(),BendTarget,Solve);
                const FVector Bend=FVector::VectorPlaneProject(Pole,Dir).GetSafeNormal();
                FVector Joint=Root+Along*Dir+FMath::Sqrt(FMath::Max(0.,A*A-Along*Along))*Bend;
                if(Rifle && !Left)
                {
                    // Bringing the stock to the cheek crowds the firing arm.
                    // Let the shoulder retract while holding both segment lengths.
                    const FVector Forearm=(End-Joint).GetSafeNormal();
                    const double Angle=FMath::Acos(FMath::Clamp(FVector::DotProduct(Forearm,Neutral),-1.,1.));
                    const double Excess=Angle-FMath::DegreesToRadians(40.+15.*Push);
                    if(Excess>0.)
                    {
                        const double Ease=FMath::SmoothStep(0.,.16,Excess)*Solve;
                        const FQuat Relax=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(Forearm,Neutral),Ease*Excess/Angle);
                        Joint=End-Relax.RotateVector(Forearm)*B;
                        Root=Joint+(Root-Joint).GetSafeNormal()*A;
                    }
                }
                Arm.SetLocation(Root);
                FQuat UpperRotation=FQuat::FindBetweenVectors(-Original,Joint-Root)*Source.GetRotation();
                // The sleeve rig pitches around the eye. At steep pitch, use
                // the clavicle frame for upper-arm roll to avoid twisting the
                // shoulder skin when the sleeve crosses the camera.
                const FQuat SocketFrame=Parent.GetRotation()*Ref.GetRefBonePose()[Upper].GetRotation();
                const FVector Rest=SocketFrame.RotateVector(Ref.GetRefBonePose()[Lower].GetLocation());
                const FQuat Anatomical=FQuat::FindBetweenVectors(Rest,Joint-Root)*SocketFrame;
                UpperRotation=FQuat::Slerp(UpperRotation,Anatomical,Solve*FMath::Lerp(FMath::SmoothStep(10.,55.,FMath::Abs(Aim.Pitch)),1.,Service));
                Arm.SetRotation(UpperRotation.GetNormalized());
                Elbow.SetLocation(Joint);
                Elbow.SetRotation((FQuat::FindBetweenVectors(OriginalForearm,End-Joint)*Elbow.GetRotation()).GetNormalized());
                Body[Wrist]=Hand.GetRelativeTransform(Elbow);
            }
            Body[Lower]=Elbow.GetRelativeTransform(Arm);
        }
        Body[Upper]=Arm.GetRelativeTransform(Parent);
    }
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("ReloadViewCheck")))
    {
        // The magazine and left hand must travel together even at the
        // deepest point of the pocket arc. The firing grip stays fixed.
        for(FName Name:{FName("hand_l"),FName("hand_r")})
        {
            const int I=Ref.FindBoneIndex(Name);
            const FVector Expected=(Chain(Hands,I)*Arms->GetComponentTransform()).GetLocation()+
                (Name=="hand_l"?PocketShift:FVector::ZeroVector);
            ensureAlways((Chain(Body,I)*PlayerBody->GetComponentTransform()).GetLocation().Equals(Expected,.05));
        }
    }
    // Load only on first inspection. First person keeps its own rig.
    if(!OperatorHead)
    {
        OperatorHead=NewObject<UPoseableMeshComponent>(this,TEXT("OperatorAHead"));
        OperatorHead->SetupAttachment(PlayerBody);
        OperatorHead->SetOnlyOwnerSee(PlayerBody->bOnlyOwnerSee);
        OperatorHead->AddTickPrerequisiteActor(this);
        FOperatorHeadFit::Initialize(*OperatorHead);
        OperatorHead->RegisterComponent();
    }
    if(OperatorHead->GetSkinnedAsset())
    {
        FOperatorHeadFit Fit;
        for(int I=0;I<UE_ARRAY_COUNT(Fit.Bones);++I)
        {
            const int Source=Ref.FindBoneIndex(Fit.Bones[I]);
            if(Source<0)
            {
                OperatorHead->SetHiddenInGame(true);
                PlayerBody->MarkRefreshTransformDirty();
                return;
            }
            Fit.Delta[I]=ArmBind[Source].Inverse()*Chain(Body,Source);
        }
        Fit.Apply(*OperatorHead);
        FOperatorHeadFit::Tuck(Body[Neck],Body[Ref.FindBoneIndex("neck_02")],Body[Ref.FindBoneIndex("head")]);
    }
    PlayerBody->MarkRefreshTransformDirty();
}

// Drive the regular input handler and inspect the finalized previous frame.
void ARangeShooter::CheckCharacterView(float Dt)
{
    auto* PC=CastChecked<APlayerController>(GetController());
    if(TestTime==0) EnterBay(7);
    const float T=TestTime+=Dt;
    auto Cross=[&](float At){return T>=At && T-Dt<At;};
    auto Key=[&](float At,FKey Button,float Duration=.08f)
    {
        if(!Cross(At) && !Cross(At+Duration)) return;
        const bool Down=Cross(At);
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Button,
            Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    if(FParse::Param(FCommandLine::Get(),TEXT("HeadFitCheck")))
    {
        if(T>=30.f){PC->ConsoleCommand(TEXT("quit"));return;}
        const int Slot=FMath::FloorToInt(T/10.f);
        const float Start=Slot*10.f,U=T-Start;
        if(U<=Dt+.0001f)
        {
            EnterBay(7);
            Select(Slot);
            Inspection.Active=true;
            Aim=FRotator::ZeroRotator;
        }
        Inspection.Distance=U<3.8 || (U>6.6 && U<7.6)?142.:285.;
        Inspection.Elevation=4.;
        Inspection.Azimuth=U<.65?0.:U<1.?90.:U<1.35?155.:U<1.9?32.:U<2.55?-78.:
            U<3.8?80.:U<4.9?39.:U<5.65?125.:U<6.85?75.:28.;
        Key(Start+1.4f,EKeys::RightMouseButton,1.15f);
        Aim.Pitch=-89.*FMath::SmoothStep(2.56f,2.95f,U)+178.*FMath::SmoothStep(3.04f,3.55f,U)
            -89.*FMath::SmoothStep(3.68f,4.f,U);
        Key(Start+4.f,EKeys::D,.82f);
        Key(Start+4.85f,EKeys::C);
        Key(Start+5.f,EKeys::W,1.55f);
        Key(Start+5.68f,EKeys::RightMouseButton,1.48f);
        Key(Start+7.2f,EKeys::C);
        Key(Start+7.7f,EKeys::W,1.f);
        Key(Start+7.7f,EKeys::LeftShift,1.f);
        Key(Start+8.85f,EKeys::K);
        Key(Start+9.4f,EKeys::RightMouseButton,.42f);
        if(U>.3 && U<8.8)
        {
            ensureAlways(OperatorHead && !OperatorHead->bHiddenInGame);
            ensureAlways(PlayerBody->GetSocketTransform("head").GetScale3D().IsNearlyZero());
        }
        if(U>9.f) ensureAlways(!Inspection.Active && OperatorHead && OperatorHead->bHiddenInGame);
        for(int N:{55,85,120,180,221,300,362,450,550,620,699,839,920,975})
            if(Cross(Start+.01f*N))
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("OperatorA%d_%d.png"),Slot,N),true,false);
        return;
    }
    auto MeasureStock=[&](int Slot,int N)
    {
        TArray<FFinalSkinVertex> Vertices;
        PlayerBody->GetCPUSkinnedVertices(Vertices,0);
        const FTransform IntoGun=PlayerBody->GetComponentTransform().GetRelativeTransform(Weapon->GetComponentTransform());
        double X=-100.,LowerPad=-100.;
        for(const auto& V:Vertices)
        {
            const FVector P=IntoGun.TransformPosition(FVector(V.Position));
            if(FMath::Abs(P.Y)<2. && P.Z>=-8. && P.Z<=1.2 && P.X< -32.)
            {
                X=FMath::Max(X,P.X);
                if(P.Z< -3.) LowerPad=FMath::Max(LowerPad,P.X);
            }
        }
        const double Pad=Slot==1?43.2:43.15;
        // The cheek can touch the comb. Check the lower pad separately
        // to catch an unsupported stock even with the head close to it.
        if(Locomotion.Low()>.99) ensureAlways(LowerPad+Pad>0. && LowerPad+Pad<3.);
        UE_LOG(LogTemp,Display,TEXT("Butt sample %d verts %d overlap %.2f lower %.2f slot %d"),N,Vertices.Num(),X+Pad,LowerPad+Pad,Slot);
    };
    if(FParse::Param(FCommandLine::Get(),TEXT("CrouchWalkCheck")))
    {
        // Use the normal stance and movement inputs, including both transitions.
        const FIntPoint Directions[]={{1,0},{0,-1},{0,1},{-1,0},{1,-1},{1,1},{-1,-1},{-1,1}};
        const int Pass=FMath::FloorToInt(T/3.5f);
        const bool FireCheck=FParse::Param(FCommandLine::Get(),TEXT("CrouchFireCheck"));
        if(FireCheck && Pass>=24){PC->ConsoleCommand(TEXT("quit"));return;}
        if(Pass>=24)
        {
            // Reverse under sights, exchange magazines on the move and
            // finish standing in first person with each weapon.
            if(T>=111.f){PC->ConsoleCommand(TEXT("quit"));return;}
            const int Slot=FMath::FloorToInt((T-84.f)/9.f);
            const float Begin=84.f+9.f*Slot;
            if(Cross(Begin))
            {
                EnterBay(7);
                Select(Slot);
                Inspection.Active=true;
                Inspection.Distance=270.;
                Inspection.Azimuth=55.;
                Aim=FRotator::ZeroRotator;
            }
            Key(Begin+.1f,EKeys::C);
            Key(Begin+.24f,EKeys::RightMouseButton,2.42f);
            Key(Begin+.30f,EKeys::A,.8f);
            Key(Begin+1.10f,EKeys::D,.8f);
            Key(Begin+1.9f,EKeys::S,.8f);
            Key(Begin+2.70f,EKeys::W,1.55f);
            Key(Begin+2.79f,EKeys::V);
            // Check idle, raising to the shoulder and settling back to ready.
            if(Cross(Begin+5.f)) Inspection.Azimuth=90.;
            Key(Begin+5.5f,EKeys::RightMouseButton,1.8f);
            if(Cross(Begin+6.25f)) Inspection.Azimuth=12.;
            if(Cross(Begin+6.75f)) Inspection.Azimuth=-85.;
            if(Cross(Begin+6.f)) ensureAlways(Sight>.99 && Locomotion.Low()>.99 && ReloadAge<0);
            if(Slot!=0)
                for(int N:{90,115,155,205,250,600})
                    if(Cross(Begin+.01f*N)) MeasureStock(Slot,N);
            Key(Begin+7.94f,EKeys::K);
            Key(Begin+8.16f,EKeys::C);
            if(Cross(Begin+1.55f)) ensureAlways(Sight>.99 && Locomotion.Low()>.99);
            if(Cross(Begin+3.65f)) ensureAlways(ReloadAge>0 && Locomotion.Low()>.99);
            if(Cross(Begin+8.85f)) ensureAlways(!Inspection.Active && Locomotion.Low()==0.);
            for(int N:{90,115,155,205,250,275,343,377,438,535,561,600,654,695,742,770,810,885})
                if(Cross(Begin+.01f*N))
                    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("CrouchTurn%d_%d.png"),Slot,N),true,false);
            return;
        }
        const int Slot=(1+Pass/8)%3, Index=Pass%8;
        const float Start=Pass*3.5f,U=T-Start;
        if(U<=Dt+.0001f)
        {
            EnterBay(7);
            Select(Slot);
            Aim=FRotator::ZeroRotator;
            Inspection.Active=true;
            if(Index==0) SetActorLocation(FVector(0,140,163));
            Inspection.Distance=275.;
            Inspection.Elevation=4.;
            Inspection.Azimuth=Index==0?85.:Index==3?-80.:Index==1?12.:Index==2?159.:42.;
        }
        Key(Start+.08f,EKeys::C);
        Key(Start+2.55f,EKeys::LeftControl);
        if(FireCheck)
        {
            Key(Start+.90f,EKeys::LeftMouseButton,.045f);
            Key(Start+1.22f,EKeys::RightMouseButton,1.26f);
            Key(Start+2.16f,EKeys::LeftMouseButton,.045f);
            if(Cross(Start+1.03f)) ensureAlways(Shots==1 && Sight<.01 && Locomotion.Low()>.99);
            if(Cross(Start+2.24f)) ensureAlways(Shots==2 && Sight>.99 && Locomotion.Low()>.99);
        }
        const auto Direction=Directions[Index];
        if(Direction.X) Key(Start+.35f,Direction.X>0?EKeys::W:EKeys::S,2.55f);
        if(Direction.Y) Key(Start+.35f,Direction.Y>0?EKeys::D:EKeys::A,2.55f);
        if(U>.09f)
        {
            ensureAlways(Locomotion.Flat()==0. && Inspection.Active);
            if(U>.65f && U<2.5f) ensureAlways(Locomotion.Low()>.99);
            if(U>3.2f) ensureAlways(Locomotion.Low()<.01);
            FString Trace=FString::Printf(TEXT("CrouchStep %d %d %.4f %.4f %.4f"),Slot,Index,U,Locomotion.Low(),Gait.Phase);
            auto Write=[&](FVector V){Trace+=FString::Printf(TEXT(" %.2f %.2f %.2f"),V.X,V.Y,V.Z);};
            // Compare the camera and animated joints in the same pawn frame.
            if(PC->PlayerCameraManager)
            {
                FString Motion=FString::Printf(TEXT("CrouchMotion %d %d %.4f"),Slot,Index,U);
                auto LogVector=[&](FVector V){Motion+=FString::Printf(TEXT(" %.3f %.3f %.3f"),V.X,V.Y,V.Z);};
                LogVector(PC->PlayerCameraManager->GetCameraLocation()-GetActorLocation());
                LogVector(PC->PlayerCameraManager->GetCameraRotation().Vector());
                for(FName Name:{FName("spine_05"),FName("upperarm_l"),FName("upperarm_r"),FName("head")})
                    LogVector(PlayerBody->GetSocketLocation(Name)-GetActorLocation());
                LogVector(Weapon->GetComponentLocation()-GetActorLocation());
                UE_LOG(LogTemp,Display,TEXT("%s"),*Motion);
            }
            Write(GetActorLocation());
            if(U>.65f && U<2.5f)
            {
                auto Joint=[&](FName Name){return PlayerBody->GetSocketLocation(Name);};
                ensureAlways(Joint("foot_r").Y-Joint("foot_l").Y>12.);
                ensureAlways(Joint("calf_r").Y>Joint("calf_l").Y);
                ensureAlways(Joint("ball_l").Z>=0. && Joint("ball_r").Z>=0.);
            }
            for(FName Name:{FName("pelvis"),FName("head"),FName("calf_l"),FName("calf_r"),
                FName("foot_l"),FName("foot_r"),FName("ball_l"),FName("ball_r")})
                Write(PlayerBody->GetSocketLocation(Name));
            UE_LOG(LogTemp,Display,TEXT("%s"),*Trace);
        }
        int N=0;
        for(float At:{.32f,.86f,1.03f,1.21f,1.39f,1.56f,1.73f,2.24f,2.8f,3.35f})
        {
            if(Cross(Start+At))
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Crouch%s%d_%d_%d.png"),FireCheck?TEXT("Fire"):TEXT("Step"),Slot,Index,N),true,false);
            ++N;
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("HipLineCheck")))
    {
        if(T>=12.f){PC->ConsoleCommand(TEXT("quit"));return;}
        const int Pass=FMath::FloorToInt(T/3.f);
        const float Start=Pass*3.f,U=T-Start;
        const bool Low=Pass%2!=0;
        if(U<=Dt+.0001f)
        {
            EnterBay(7);
            Select(1+Pass/2);
        }
        if(Low) Key(Start+.05f,Pass==1?EKeys::C:EKeys::LeftControl);
        Key(Start+.2f,EKeys::P);
        Key(Start+.65f,EKeys::P);
        Key(Start+.66f,EKeys::LeftAlt,.32f);
        if(U>.72 && U<1.29)
            Aim=(Targets[0]->Body->GetSocketLocation("spine_03")-View->GetComponentLocation()).Rotation();
        Key(Start+1.25f,EKeys::LeftMouseButton,.04f);
        if(Cross(Start+1.32f)) ensureAlways(LastHit && Sight==0);
        Key(Start+1.65f,EKeys::K);
        Key(Start+2.12f,EKeys::LeftControl);
        Key(Start+2.28f,EKeys::C);
        Key(Start+2.45f,EKeys::P);
        if(U>.1) ensureAlways(Locomotion.Depth<=FRangeMovement::CrouchDepth && Locomotion.Flat()==0 && Locomotion.Glance==0);
        int N=0;
        for(float At:{1.16f,1.32f,2.f,2.94f})
        {
            if(Cross(Start+At))
            {
                ensureAlways(FMath::IsNearlyEqual(Locomotion.Depth,Low?48.:0.,.01));
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("HipLine%d_%d.png"),Pass,N),true,false);
            }
            ++N;
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ReloadViewCheck")))
    {
        // Down, level, up, lateral pitch sweep, then sustained sprint.
        if(T>=52.5f){PC->ConsoleCommand(TEXT("quit"));return;}
        const int Pass=FMath::FloorToInt(T/3.5f), Slot=2-Pass/5, Mode=Pass%5;
        const float Start=Pass*3.5f, U=T-Start;
        if(U<=Dt+.0001f)
        {
            EnterBay(7);
            Select(Slot);
            Inspection.Active=true;
            // Take the clear lane for sustained sprint, away from the target and cover.
            if(Mode==4) Aim.Yaw=18.;
            Inspection.Distance=240.;
            Inspection.Elevation=8.;
            Inspection.Azimuth=Mode==1?-76.:Mode==3?38.:Mode==4?-44.:Mode==0?42.:78.;
        }
        Aim.Pitch=Mode==3?80.*FMath::Sin((U-.76)*PI):Mode==4?0.:89.*(Mode-1);
        if(Mode>=3)
        {
            Key(Start+.04f,Mode==3?EKeys::D:EKeys::W,3.25f);
            if(Mode==4) Key(Start+.05f,EKeys::LeftShift,3.20f);
        }
        else Key(Start+.08f,EKeys::RightMouseButton,3.1f);
        const float Begin=Start+.68f;
        Key(Begin,EKeys::V);
        if(Cross(Begin+.28f)) ensureAlways(ReloadAge>0);
        if(Cross(Begin+ReloadDuration()+.42f)) ensureAlways(ReloadAge<0 && (Mode>=3 || Sight>.98));
        if(Cross(Begin+ReloadDuration()*.5f))
        {
            const double Height=Weapon->GetComponentLocation().Z-PlayerBody->GetSocketLocation("spine_05").Z;
            ensureAlways(FMath::Abs(Height)<16.);
        }
        if(Mode==4 && Cross(Begin+ReloadDuration()*.97f))
        {
            UE_LOG(LogTemp,Display,TEXT("Reload sprint %d speed=%.1f carry=%.3f"),Slot,Locomotion.Velocity.Size2D(),Gait.Carry);
            ensureAlways(Locomotion.Velocity.Size2D()>420. && Gait.Carry>.9);
        }
        if(U>.4f)
        {
            FString Trace=FString::Printf(TEXT("Exchange %d %d %.4f %.4f %.2f"),Slot,Mode,U,ReloadAge/ReloadDuration(),Aim.Pitch);
            auto Write=[&](FVector V)
            {
                V=FRotator(0,Aim.Yaw,0).UnrotateVector(V-GetActorLocation())+FVector(0,0,163);
                Trace+=FString::Printf(TEXT(" %.2f %.2f %.2f"),V.X,V.Y,V.Z);
            };
            Write(Weapon->GetComponentLocation());
            Write(Magazine->GetComponentLocation());
            for(FName Bone:{FName("head"),FName("spine_05"),FName("upperarm_l"),FName("lowerarm_l"),FName("hand_l"),
                FName("upperarm_r"),FName("lowerarm_r"),FName("hand_r")}) Write(PlayerBody->GetSocketLocation(Bone));
            UE_LOG(LogTemp,Display,TEXT("%s"),*Trace);
        }
        for(int N:{-4,10,21,31,39,47,56,68,81,91,99,112})
            if(Cross(Begin+.01f*N*ReloadDuration()))
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Exchange%d_%d_%d.png"),Slot,Mode,N),true,false);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("CarryCheck")))
    {
        if(T>=60.f){PC->ConsoleCommand(TEXT("quit"));return;}
        const int Slot=FMath::FloorToInt(T/20.f);
        const float Start=Slot*20.f,U=T-Start;
        if(U<=Dt+.0001f)
        {
            EnterBay(7);
            Select(Slot);
            Inspection.Active=true;
        }
        const double Down=FMath::SmoothStep(.25f,1.85f,U)*(1.-FMath::SmoothStep(3.25f,3.95f,U));
        Aim=FRotator(-89.*Down,90.,0.);
        Inspection.Azimuth=U<2.1?84.:U<2.48?-78.:U<2.86?28.:U<3.25?110.:U<5.9?70.:130.;
        Inspection.Elevation=U>2.5 && U<2.85?38.:10.;
        Key(Start+2.81f,EKeys::RightMouseButton,1.08f);
        Key(Start+4.f,EKeys::W,2.01f);
        Key(Start+4.69f,EKeys::LeftShift,1.25f);
        Key(Start+5.55f,EKeys::LeftMouseButton,.071f);
        Key(Start+6.58f,EKeys::K);
        if(Cross(Start+6.9f)){ResetMovement();SetActorLocation(FVector(0,0,163));}
        Key(Start+7.f,EKeys::W,2.75f);
        Key(Start+7.66f,EKeys::LeftShift,1.9f);
        Key(Start+8.56f,EKeys::RightMouseButton,.58f);
        if(U>10.) Aim.Pitch=-89.*FMath::SmoothStep(10.f,10.6f,U);
        if(U>11.)
        {
            Aim.Pitch=89.*FMath::SmoothStep(11.f,11.65f,U)*(1.-FMath::SmoothStep(13.36f,14.4f,U));
            Inspection.Azimuth=U<13.4?84.:U<14.8?32.:U<15.8?14.:78.;
            if(Cross(Start+12.f)){ResetMovement();SetActorLocation(FVector(0,0,163));}
            Key(Start+12.05f,EKeys::K);
            Key(Start+12.76f,EKeys::RightMouseButton,1.81f);
            Key(Start+14.9f,EKeys::W,2.34f);
            Key(Start+14.9f,EKeys::LeftShift,1.18f);
            Key(Start+16.63f,EKeys::RightMouseButton,.55f);
            Key(Start+17.45f,EKeys::K);
            if(Cross(Start+17.94f)){ResetMovement();SetActorLocation(FVector(0,0,163));}
            Key(Start+18.f,EKeys::K);
            Key(Start+18.1f,EKeys::W,1.35f);
            Key(Start+18.1f,EKeys::LeftShift,1.35f);
            Key(Start+18.85f,EKeys::RightMouseButton,.55f);
            Key(Start+19.6f,EKeys::K);
        }
        const bool Detail=FParse::Param(FCommandLine::Get(),TEXT("PitchDetail"));
        if(Detail && Inspection.Active)
        {
            Inspection.Distance=Aim.Pitch>25.?270.:190.;
            Inspection.Azimuth=U<1.6?-35.:U<2.1?15.:U<2.5?-74.:U<3.?94.:U<3.9?-46.:
                U<12.7?-82.:U<13.4?32.:U<14.4?75.:U<14.7?92.:U<16.?25.:U<17.4?142.:55.;
            Inspection.Elevation=U>1.6 && U<2.1?62.:U>12. && U<13.4?12.:10.;
        }
        if(Detail && U>18.2f && U<19.55f)
            Aim.Pitch=-89.*FMath::SmoothStep(18.24f,18.72f,U)*(1.-FMath::SmoothStep(18.94f,19.22f,U));
        if((U>.12f && U<6.48f) || (U>12.2f && U<17.4f) || (U>18.15f && U<19.55f))
        {
            const FRotator Frame(0,90,0);
            auto Point=[&](FVector P){return Frame.UnrotateVector(P-GetActorLocation())+FVector(0,0,163);};
            FString Trace=FString::Printf(TEXT("Carry pose %d %.3f %.1f %.1f"),Slot,U,View->GetComponentRotation().Pitch,Locomotion.Velocity.Size2D());
            auto Write=[&](FVector V){Trace+=FString::Printf(TEXT(" %.2f %.2f %.2f"),V.X,V.Y,V.Z);};
            Write(Point(Weapon->GetComponentLocation()));
            Write(Frame.UnrotateVector(Weapon->GetForwardVector()));
            for(FName Bone:{FName("pelvis"),FName("spine_03"),FName("spine_05"),FName("head"),
                FName("upperarm_l"),FName("lowerarm_l"),FName("hand_l"),FName("upperarm_r"),FName("lowerarm_r"),FName("hand_r")})
                Write(Point(PlayerBody->GetSocketLocation(Bone)));
            for(FName Bone:{FName("hand_l"),FName("hand_r")})
            {
                const int Wrist=TargetMesh->GetRefSkeleton().FindBoneIndex(Bone);
                const int Lower=TargetMesh->GetRefSkeleton().GetParentIndex(Wrist);
                ensureAlways(PlayerBody->GetSocketTransform(Bone).Equals(Arms->GetSocketTransform(Bone),.01));
                const FName ElbowName=TargetMesh->GetRefSkeleton().GetBoneName(Lower);
                const FVector Joint=PlayerBody->GetSocketLocation(ElbowName);
                ensureAlways(FMath::IsNearlyEqual(FVector::Dist(Joint,PlayerBody->GetSocketLocation(Bone)),
                    FVector::Dist(Arms->GetSocketLocation(ElbowName),Arms->GetSocketLocation(Bone)),.05));
                const FName Shoulder=TargetMesh->GetRefSkeleton().GetBoneName(TargetMesh->GetRefSkeleton().GetParentIndex(Lower));
                ensureAlways(FMath::IsNearlyEqual(FVector::Dist(Joint,PlayerBody->GetSocketLocation(Shoulder)),
                    FVector::Dist(Arms->GetSocketLocation(ElbowName),Arms->GetSocketLocation(Shoulder)),.05));
                if(View->GetComponentRotation().Pitch< -40.)
                {
                    const FVector Chest=PlayerBody->GetSocketLocation("spine_05");
                    ensureAlways(FVector::Dist2D(Joint,Chest)>13. && Point(PlayerBody->GetSocketLocation(Bone)).X>17.);
                }
                const FQuat Rotation=PlayerBody->GetSocketQuaternion(Bone)*ArmBind[Wrist].GetRotation().Inverse();
                Write(Frame.UnrotateVector(Rotation.RotateVector((ArmBind[Wrist].GetLocation()-ArmBind[Lower].GetLocation()).GetSafeNormal())));
            }
            if(Detail)
            {
                for(FName Bone:{FName("upperarm_l"),FName("lowerarm_l"),FName("upperarm_r"),FName("lowerarm_r")})
                {
                    const FQuat Q=PlayerBody->GetSocketQuaternion(Bone);
                    Trace+=FString::Printf(TEXT(" %.5f %.5f %.5f %.5f"),Q.X,Q.Y,Q.Z,Q.W);
                }
            }
            UE_LOG(LogTemp,Display,TEXT("%s"),*Trace);
        }
        int N=0;
        for(float At:{.19f,.78f,1.05f,1.27f,1.51f,2.f,2.29f,2.72f,3.15f,3.53f,4.52f,4.88f,5.17f,5.34f,5.52f,5.74f,6.34f,
                      7.46f,7.92f,8.36f,8.68f,9.06f,9.9f,10.9f,11.7f,12.6f,13.3f,14.45f,14.87f,15.55f,15.94f,16.17f,16.55f,17.1f,17.8f,18.81f,18.93f,19.24f,19.85f,13.61f,13.83f,14.06f,18.5f,19.08f})
        {
            if(Cross(Start+At))
            {
                ensureAlways(Caliber==Slot && Inspection.Active==(At<6.58f || (At>12.05f && At<17.45f) || (At>18.f && At<19.6f)));
                if(N==24 || N==25 || N==26) ensureAlways(Aim.Pitch>88.8 && View->GetForwardVector().Z>.999);
                if(N==29)
                {
                    const FVector Axis=FRotator(0,90,0).UnrotateVector(Weapon->GetForwardVector());
                    ensureAlways(Gait.Carry>.96 && (Slot!=0?(Axis.Z<-.6 && Axis.Y<-.35):Axis.X>.93));
                }
                if(N==32 || N==33) ensureAlways(Gait.Carry<.03 && ((N==33)==(Sight>.95)));
                if(Detail && Slot!=0 && (N==27 || N==33 || N==37))
                    MeasureStock(Slot,N);
                if(N==10 || N==17) ensureAlways(Gait.LowReady<.01);
                if(N==13 || N==19) ensureAlways(Gait.LowReady>.95 && Locomotion.Velocity.Size2D()>420.);
                if(N==15) ensureAlways(Shots==1 && Gait.LowReady<.02);
                if(N==21) ensureAlways(Sight>.99 && Gait.LowReady<.01);
                if(N==35) ensureAlways(Gait.Carry>.95);
                if(N==37) ensureAlways(Gait.Carry<.01 && Sight>.98);
                if((N>=17 && N<=24) || N==34 || N==38) ensureAlways(Weapon->GetAttachParent()->GetRelativeLocation().IsNearlyZero() &&
                    Weapon->GetAttachParent()->GetRelativeRotation().IsNearlyZero());
                UE_LOG(LogTemp,Display,TEXT("Carry sample %d %d speed=%.1f pitch=%.1f shots=%d"),Slot,N,Locomotion.Velocity.Size2D(),Aim.Pitch,Shots);
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s%d_%d.png"),Detail?TEXT("Pitch"):TEXT("Carry"),Slot,N),true,false);
            }
            ++N;
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("BodyAimCheck")))
    {
        Key(.05f,EKeys::Three);
        Key(.21f,EKeys::K);
        Key(5.7f,EKeys::W,.72f);
        Key(6.62f,EKeys::D,.58f);
        Key(7.2f,EKeys::A,.63f);
        Key(8.2f,EKeys::W,.82f);
        Key(8.2f,EKeys::LeftShift,.82f);
        Key(9.35f,EKeys::K);
        Key(10.f,EKeys::RightMouseButton,.72f);
        auto Ramp=[T](float A,float B){return double(FMath::SmoothStep(A,B,T));};
        const double LastYaw=Aim.Yaw;
        const double PreviousFacing=Gait.Yaw;
        // Observe from a fixed world bearing while the player turns.
        const double Turn=4.*Ramp(.6f,.74f)-10.*Ramp(1.f,1.18f)+76.*Ramp(1.5f,1.86f)
                         -140.*Ramp(2.2f,2.76f)+70.*Ramp(3.f,3.35f);
        const double Pitch=24.*Ramp(3.45f,3.7f)-75.*Ramp(3.98f,4.43f)-38.*Ramp(4.58f,4.8f)
                          +89.*Ramp(5.f,5.45f)-89.*Ramp(9.42f,9.7f)+89.*Ramp(9.76f,10.f);
        Aim=FRotator(Pitch,Turn,0.);
        Inspection.Azimuth=64.-Turn;
        if(T>5.6 && T<9.2)
        {
            Aim.Yaw=90.;
            Inspection.Azimuth=110.;
        }
        if(T>.43f && T<9.25f)
        {
            ensureAlways(Inspection.Active && Caliber==2);
            const auto& Ref=TargetMesh->GetRefSkeleton();
            auto Forward=[&](FName Name)
            {
                const FQuat Bind=ArmBind[Ref.FindBoneIndex(Name)].GetRotation();
                return PlayerBody->GetSocketQuaternion(Name).RotateVector(Bind.UnrotateVector(FVector::RightVector));
            };
            const FVector Face=Forward("head"),Chest=Forward("spine_04");
            const double AimError=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Face,View->GetForwardVector()),-1.,1.)));
            ensureAlways(AimError<.2);
            for(FName Bone:{FName("hand_l"),FName("hand_r")})
                ensureAlways(PlayerBody->GetSocketTransform(Bone).Equals(Arms->GetSocketTransform(Bone),.01));
            if(Cross(.78f)) ensureAlways(PreviousFacing>2. && PreviousFacing<4.);
            if(Cross(1.26f)) ensureAlways(PreviousFacing< -3.);
            if(Cross(2.12f)) ensureAlways(PreviousFacing>65.);
            if(Cross(2.98f)) ensureAlways(PreviousFacing< -64.);
            UE_LOG(LogTemp,Display,TEXT("Aim pose %.3f %.2f %.2f %.2f %.2f %.2f %.2f %.3f %.1f"),
                T,LastYaw,View->GetComponentRotation().Pitch,PreviousFacing,Chest.Rotation().Yaw,
                Chest.Rotation().Pitch,Face.Rotation().Pitch,AimError,Locomotion.Velocity.Size2D());
        }
        int N=0;
        for(float At:{.49f,.72f,1.17f,1.71f,2.06f,2.48f,2.93f,3.86f,4.46f,4.94f,
            5.98f,6.12f,6.26f,7.08f,7.69f,8.57f,8.71f,8.85f,9.72f,10.51f,11.f})
        {
            if(Cross(At))
            {
                if(T>9.6f)
                {
                    FMinimalViewInfo POV;
                    CalcCamera(Dt,POV);
                    ensureAlways(!Inspection.Active && !Arms->bHiddenInGame);
                    ensureAlways(POV.Location.Equals(View->GetComponentLocation(),.01));
                    ensureAlways(POV.Rotation.Equals(View->GetComponentRotation(),.01));
                    ensureAlways(FMath::IsNearlyEqual(POV.FOV,View->FieldOfView,.01f));
                }
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("BodyAim%d.png"),N),true,false);
            }
            ++N;
        }
        if(T>11.2f) PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    Key(.1f,EKeys::Three);
    Key(.35f,EKeys::K);
    Key(.8f,EKeys::D,.85f);
    Key(.83f,EKeys::LeftMouseButton,.05f);
    Key(1.65f,EKeys::A,.85f);
    Key(1.25f,EKeys::J);
    Key(1.95f,EKeys::MouseScrollUp);
    Key(1.82f,EKeys::J);
    if(Cross(2.f)) Inspection.Azimuth=76.;
    Key(2.58f,EKeys::W,.6f);
    Key(2.58f,EKeys::LeftShift,.6f);
    Key(3.3f,EKeys::RightMouseButton,.85f);
    Key(3.68f,EKeys::K);
    Key(4.24f,EKeys::K);
    Key(4.5f,EKeys::V);
    if(Cross(4.44f)) Inspection.Azimuth=-42.;
    Key(5.15f,EKeys::K);
    Key(6.65f,EKeys::K);
    Key(6.95f,EKeys::C);
    Key(7.65f,EKeys::P);
    Key(8.75f,EKeys::K);
    Key(9.13f,EKeys::K);
    Key(9.45f,EKeys::F5);
    Key(9.8f,EKeys::K);
    Key(10.1f,EKeys::X);
    Key(10.4f,EKeys::Z);
    int Index=0;
    for(float At:{.29f,.68f,1.12f,1.55f,2.2f,2.98f,3.56f,4.f,4.96f,5.48f,7.5f,8.61f,9.f,9.68f,10.32f,10.68f})
    {
        if(Cross(At))
        {
            const bool External=(Index>=1 && Index<=6) || Index==8 || Index==10 || Index==11;
            const bool Raw=Index==3;
            ensureAlways(Inspection.Active==External && Inspection.Raw==Raw);
            ensureAlways(Arms->bHiddenInGame==(External && !Raw));
            ensureAlways(Bay==(Index==14?8:7));
            const FTransform Gun=Weapon->GetComponentTransform();
            const FTransform Eye=View->GetComponentTransform();
            FMinimalViewInfo POV;
            CalcCamera(Dt,POV);
            ensureAlways(Gun.Equals(Weapon->GetComponentTransform()) && Eye.Equals(View->GetComponentTransform()));
            const double Gap=FVector::Distance(POV.Location,Eye.GetLocation());
            if(External)
            {
                ensureAlways(Gap>40. && POV.FOV>=71.99f && POV.FOV<110.f);
                if(!Raw) for(FName Hand:{FName("hand_l"),FName("hand_r")})
                    ensureAlways(FVector::Dist(PlayerBody->GetSocketLocation(Hand),Arms->GetSocketLocation(Hand))<.2);
            }
            else
            {
                ensureAlways(Gap<.01 && POV.Rotation.Equals(View->GetComponentRotation(),.01));
                ensureAlways(FMath::IsNearlyEqual(POV.FOV,View->FieldOfView,.01f));
            }
            if(Index==2) ensureAlways(Shots==1 && Caliber==2);
            if(Index==4) ensureAlways(Inspection.Distance==297.);
            if(Index==5) ensureAlways(Locomotion.Velocity.Size2D()>420.);
            if(Index==7) ensureAlways(Sight>.9f && Caliber==2);
            if(Index==9) ensureAlways(ReloadAge>0 && Caliber==2);
            UE_LOG(LogTemp,Display,TEXT("Character view %d bay=%d external=%d raw=%d gap=%.1f fov=%.1f speed=%.1f"),
                Index,Bay,Inspection.Active,Inspection.Raw,Gap,POV.FOV,Locomotion.Velocity.Size2D());
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("CharacterView%d.png"),Index),true,false);
        }
        ++Index;
    }
    if(T>10.95f) PC->ConsoleCommand(TEXT("quit"));
}
