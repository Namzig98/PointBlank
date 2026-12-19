#include "PointBlankRange.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

void ARangeShooter::SetupHands()
{
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
    if(!Mesh) return;
    Arms->SetSkinnedAssetAndUpdate(Mesh,true);
    Arms->SetRelativeLocationAndRotation(FVector(-23,0,-164),FRotator(0,-90,0));
    auto* Fabric=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    for(int I=0;I<Arms->GetNumMaterials();++I)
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
    double Close;
    static FGripPose Make(FVector P,FVector Fingers,FVector Index,double Grip)
    {
        return {P,FRotationMatrix::MakeFromXZ(Fingers,Index).ToQuat(),Grip};
    }
    FGripPose ToView(const FTransform& Space) const
    {
        return {Space.TransformPosition(Knuckle),Space.GetRotation()*Frame,Close};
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
    const double Reach=Ease(.025,.215)*(1.-Ease(.745,.955));
    const double Exchange=Ease(.415,.46)*(1.-Ease(.48,.515));
    const double Release=Ease(.0,.085)*(1.-Ease(.14,.215))+Exchange+Ease(.72,.78)*(1.-Ease(.885,.97));
    const double Arc=4.*Reach*(1.-Reach);
    const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;
    const FGripPose Firing=FGripPose::Make(Pistol?FVector(-3.4,1.95,-1.85):Top?FVector(6.1,2.9,-1.8):FVector(-19.35,1.85,-1.35),
        FVector(1,-.24,.04),FVector(.19,0,1),.98).ToView(Gun);
    FGripPose OffHand=Pistol?FGripPose::Make({-3.2,-3.1,-2.45},{1,.18,.1},Z,.81):
        FGripPose::Make(Top?FVector(15,1.3,-5.45):FVector(5.8,.42,.0),{.39,1,.12},{1,-.39,.12},Top?.60:.87);
    OffHand=OffHand.ToView(Gun);
    const FGripPose Contact=(Top?FGripPose::Make({1,1.9,8.35},{.45,1,-.14},-X,.67):
        FGripPose::Make(Pistol?FVector(-8.1,-1.58,-8.5):FVector(-8.6,-1.62,-9.5),{.64,.09,1},{-1,0,.4},.79))
        .ToView(Magazine->GetRelativeTransform()*Gun);
    OffHand.Knuckle=FMath::Lerp(OffHand.Knuckle,Contact.Knuckle,Reach)+FVector(-3.,Top?-14.:-6.,Top?1.:-5.)*Arc;
    OffHand.Frame=FQuat::Slerp(OffHand.Frame,Contact.Frame,Reach);
    OffHand.Close=FMath::Lerp(OffHand.Close,Contact.Close,Reach)*(1.-.8*Release);

    const FTransform ToMesh=Arms->GetRelativeTransform().Inverse();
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
        const FVector Pole=FVector::VectorPlaneProject(ToMesh.TransformVectorNoScale({-.22,Side*.63,-1}),Dir).GetSafeNormal();
        const FVector Joint=Shoulder+Dir*Along+Pole*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
        const FQuat TopQ=FQuat::FindBetweenNormals((Pos(Elbow)-Pos(Upper)).GetSafeNormal(),(Joint-Shoulder).GetSafeNormal())*ArmBind[Upper].GetRotation();
        const FQuat LowQ=FQuat::FindBetweenNormals(Change.RotateVector((Pos(Wrist)-Pos(Elbow)).GetSafeNormal()),(End-Joint).GetSafeNormal())*Change*ArmBind[Elbow].GetRotation();
        const FTransform TopPose(TopQ,Shoulder),LowPose(LowQ,Joint),HandPose(Change*ArmBind[Wrist].GetRotation(),End,FVector(GloveScale));
        Local[Upper]=TopPose.GetRelativeTransform(ArmBind[Skeleton.GetParentIndex(Upper)]);
        Local[Elbow]=LowPose.GetRelativeTransform(TopPose);
        Local[Wrist]=HandPose.GetRelativeTransform(LowPose);
        // Curve each phalanx in the palm plane. The index rests nearer the trigger.
        int Finger=0;
        for(const TCHAR* Stem:{TEXT("index_01"),TEXT("middle_01"),TEXT("ring_01"),TEXT("pinky_01"),TEXT("thumb_01")})
        {
            const int Start=Bone(Stem);
            if(Start<0) continue;
            const bool Thumb=Finger==4;
            const bool Trigger=!Left && Finger==0;
            const double Pull=1.-FMath::SmoothStep(.02,.13,double(SinceShot));
            FQuat ParentChange=Change;
            for(int Link=0;Link<3;++Link)
            {
                const int I=Start+Link;
                if(!Local.IsValidIndex(I) || (Link && Skeleton.GetParentIndex(I)!=I-1)) break;
                const FVector Natural=Link<2?Pos(I+1)-Pos(I):Pos(I)-Pos(I-1);
                const double Curl=Link==0?65.:Link==1?128.:170.;
                const double Bend=Trigger?(Link==0?6.:Link==1?53.:106.)+Pull*11.:Curl*Goal.Close;
                const double Angle=FMath::DegreesToRadians(Bend);
                FVector Target(FMath::Cos(Angle),-Side*FMath::Sin(Angle),Trigger?.04:-.04);
                if(Thumb)
                {
                    const FVector Base(.36,-Side*.94,.04),Tip(1.,Side*.08,-.16);
                    Target=FMath::Lerp(FVector(.72,-Side*.48,.4),Link?Tip:Base,Goal.Close);
                    if(Left && !Pistol)
                        Target=FMath::Lerp(Target,Link?FVector(.48,-.08,.98):FVector(.58,.68,.5),1.-Reach);
                }
                // Bind fingers already have a partial curl. Align their
                // directions in the palm frame to avoid adding it twice.
                const FQuat Align=FQuat::FindBetweenNormals(ParentChange.RotateVector(Natural.GetSafeNormal()),
                    Goal.Frame.RotateVector(Target.GetSafeNormal()));
                const FQuat Parent=ParentChange*ArmBind[Skeleton.GetParentIndex(I)].GetRotation();
                ParentChange=Align*ParentChange;
                Local[I].SetRotation((Parent.Inverse()*ParentChange*ArmBind[I].GetRotation()).GetNormalized());
            }
            ++Finger;
        }
    }
    Arms->MarkRefreshTransformDirty();
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("HandsCheck")))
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
