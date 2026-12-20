#include "PointBlankRange.h"
#include "HandFits.h"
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
    for(int I=0;Fabric && I<Arms->GetNumMaterials();++I)
    {
        auto* M=UMaterialInstanceDynamic::Create(Fabric,Arms);
        M->SetVectorParameterValue("Color",I?FLinearColor(.007f,.009f,.012f):FLinearColor(.014f,.018f,.023f));
        Arms->SetMaterial(I,M);
    }
    const auto& Skeleton=Mesh->GetRefSkeleton();
    ArmBind=Skeleton.GetRefBonePose();
    for(int I=1;I<ArmBind.Num();++I) ArmBind[I]*=ArmBind[Skeleton.GetParentIndex(I)];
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

void ARangeShooter::PoseHands(double T)
{
    if(ArmBind.IsEmpty() || !Arms->GetSkinnedAsset()) return;
    const auto& Skeleton=Arms->GetSkinnedAsset()->GetRefSkeleton();
    auto& Local=Arms->BoneSpaceTransforms;
    if(Local.Num()!=ArmBind.Num()) return;
    const bool Pistol=Caliber==0, Top=Caliber==1;
    const FTransform Gun=Weapon->GetRelativeTransform();
    auto Ease=[T](double A,double B){return FMath::SmoothStep(A,B,T);};
    const double Reach=Ease(.025,Top?.215:.185)*(1.-Ease(Top?.745:.77,.955));
    const double Exchange=Ease(.436,.46)*(1.-Ease(.48,.50));
    const double Arc=4.*Reach*(1.-Reach);
    const auto& Main=RangeGrips::Firing[Caliber];
    const auto& Rest=RangeGrips::Support[Caliber];
    const auto& AmmoGrip=RangeGrips::Magazine[Caliber];
    const FGripPose Firing=FGripPose::Make(Main).ToView(Gun);
    FGripPose OffHand=FGripPose::Make(Rest).ToView(Gun);
    const FGripPose Contact=FGripPose::Make(AmmoGrip).ToView(Magazine->GetRelativeTransform()*Gun);
    // Leave the fore-end before rotating the palm and approach the
    // replacement from the side. Both ends ease into a firm contact.
    const double Return=Ease(.715,.745);
    const double Wrap=FMath::SmoothStep(.05,.92,Reach);
    const FVector Sweep=FVector(-5.,-15.,FMath::Lerp(-17.,17.,Wrap));
    const FVector Clear=Top?Gun.TransformVectorNoScale(Sweep):Pistol?FVector(-1,-7,-6):FVector(-3,-9,-8);
    OffHand.Knuckle=FMath::Lerp(OffHand.Knuckle,Contact.Knuckle,Reach)+
        (Clear+Return*FVector(2,-1,1))*Arc;
    // The compact's loading port sits above the receiver. Clear its lip
    // before rolling the wrist over the magazine, in both directions.
    const double Over=Top?Ease(.132,.172)*(1.-Ease(.184,.215)):0.;
    const double Peel=Top?Ease(.715,.765)*(1.-Ease(.78,.86)):Ease(.715,.785)*(1.-Ease(.8,.875));
    const double Lift=Ease(.005,.045)*(1.-Ease(.055,.11))+Ease(.855,.899)*(1.-Ease(.916,.955));
    const FVector Unseat=Top?FVector(0,0,6.5):FVector(0,-4.5,Pistol?-6.5:-2.5);
    const FVector Detach=Pistol?FVector(0,-1.7,-.4):FVector(0,1.2,-4.);
    OffHand.Knuckle+=Gun.TransformVectorNoScale(Peel*Unseat+Lift*Detach+FVector(0,.85*Over,5.4*Over));
    const double Turn=Ease(.066,.189)*(1.-Ease(.782,.912));
    OffHand.Frame=FQuat::Slerp(OffHand.Frame,Contact.Frame,Turn);

    const FTransform ToMesh=Arms->GetRelativeTransform().Inverse();
    // Open the thumb away from the well before wrapping the magazine.
    const double Spread=Top?0.:Ease(.085,.145)*(1.-Ease(.79,.855));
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
        const double GloveScale=.87;
        const FVector End=Goal.Knuckle-Change.RotateVector(Palm)*GloveScale;
        const double A=(Pos(Elbow)-Pos(Upper)).Size(),B=(Pos(Wrist)-Pos(Elbow)).Size();
        FVector Shoulder=ToMesh.TransformPosition(FVector(-5,Side*17.,-21));
        const FVector Dir=(End-Shoulder).GetSafeNormal();
        const double D=FMath::Clamp((End-Shoulder).Size(),FMath::Abs(A-B)+.5,A+B-1.);
        Shoulder=End-Dir*D;
        const double Along=(D*D+A*A-B*B)/(2.*D);
        // Steer the elbow toward the neutral forearm line. When the
        // resulting bend is still excessive the shoulder follows through.
        const FVector Neutral=Change.RotateVector((Pos(Wrist)-Pos(Elbow)).GetSafeNormal());
        const FVector Outward=ToMesh.TransformVectorNoScale({-.22,Side*.63,-1});
        const FVector Pole=FVector::VectorPlaneProject(Outward-Neutral*.72,Dir).GetSafeNormal();
        FVector Joint=Shoulder+Dir*Along+Pole*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
        const FVector LowDir=(End-Joint).GetSafeNormal();
        const double FlexAngle=FMath::Acos(FMath::Clamp(FVector::DotProduct(LowDir,Neutral),-1.,1.));
        const double Relax=FMath::DegreesToRadians(33.);
        if(FlexAngle>Relax)
        {
            const double Excess=FlexAngle-Relax;
            const double Correction=Excess*FMath::SmoothStep(0.,.22,Excess)*.82;
            const FQuat Swing=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(LowDir,Neutral),Correction/FlexAngle);
            Joint=End-Swing.RotateVector(LowDir)*B;
            Shoulder=Joint+(Shoulder-Joint).GetSafeNormal()*A;
        }
        const FQuat TopQ=FQuat::FindBetweenNormals((Pos(Elbow)-Pos(Upper)).GetSafeNormal(),(Joint-Shoulder).GetSafeNormal())*ArmBind[Upper].GetRotation();
        const FQuat LowQ=FQuat::FindBetweenNormals(Change.RotateVector((Pos(Wrist)-Pos(Elbow)).GetSafeNormal()),(End-Joint).GetSafeNormal())*Change*ArmBind[Elbow].GetRotation();
        const FTransform TopPose(TopQ,Shoulder),LowPose(LowQ,Joint),HandPose(Change*ArmBind[Wrist].GetRotation(),End,FVector(GloveScale));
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
            const double Lag=(Thumb?1:Finger)*.006;
            const double Release=!Left?0.:Top?Ease(.015+Lag,.067+Lag)*(1.-Ease(.128+Lag,.196+Lag))+
                Exchange*.17+Ease(.739+Lag,.789+Lag)*(1.-Ease(.87+Lag,.95+Lag)):
                Ease(.015+Lag,.075+Lag)*(1.-Ease(.17+Lag,.237+Lag))+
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
                const double Open=Thumb?(Top?69.:25.+53.*Spread):10.+Link*12.;
                const double Bend=FMath::Lerp(FMath::Lerp(From[J],To[J],Turn),Open,Release)+
                    (Trigger?Pull*(Link?6.:1.5):0.);
                const double Pitch=FMath::Lerp(FMath::Lerp(From[J+1],To[J+1],Turn),Thumb?(Top?65.:36.-48.*Spread):0.,Release);
                const double Angle=FMath::DegreesToRadians(Bend);
                const double Elevation=FMath::DegreesToRadians(Pitch);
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
    Arms->MarkRefreshTransformDirty();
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
