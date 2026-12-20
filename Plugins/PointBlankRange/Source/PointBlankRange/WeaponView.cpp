#include "PointBlankRange.h"
#include "Components/PoseableMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"

namespace
{
FLinearColor Finish(FString Slot)
{
    if(Slot.Contains("WalnutDark")) return {.18f,.057f,.022f};
    if(Slot.Contains("Walnut")) return {.38f,.135f,.046f};
    if(Slot.Contains("Earth")) return {.28f,.195f,.112f};
    if(Slot.Contains("Olive")) return {.145f,.175f,.093f};
    if(Slot.Contains("Smoke")) return {.081f,.055f,.035f};
    if(Slot.Contains("Amber")) return {1,.24f,.012f};
    if(Slot.Contains("Ivory")) return {.94f,.96f,.79f};
    if(Slot.Contains("Steel")) return {.23f,.27f,.31f};
    if(Slot.Contains("Slide")) return {.235f,.28f,.34f};
    if(Slot.Contains("Rubber") || Slot.Contains("Graphite")) return {.021f,.024f,.029f};
    return {.064f,.075f,.092f};
}
}

void ARangeShooter::Select(int32 Id)
{
    if(Id==Caliber && Weapon->GetStaticMesh()) return;
    Caliber=Id;
    ReloadAge=-1;
    Sight=SightRate=0;
    const FString Model=Id==0?TEXT("Pistol"):Id==1?TEXT("Carbine"):TEXT("Rifle");
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto Equip=[&](UStaticMeshComponent* Component,const FString& Part)
    {
        const FString Name="SM_"+Model+Part;
        const FString Path="/Game/RangeWeapons/"+Name+"."+Name;
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
        Component->EmptyOverrideMaterials();
        Component->SetStaticMesh(Mesh);
        if(!Mesh) return;
        for(int32 I=0;I<Mesh->GetStaticMaterials().Num();++I)
        {
            auto* Tint=UMaterialInstanceDynamic::Create(Paint,Component);
            Tint->SetVectorParameterValue("Color",Finish(Mesh->GetStaticMaterials()[I].MaterialSlotName.ToString()));
            Component->SetMaterial(I,Tint);
        }
    };
    Equip(Weapon,"Body");
    Equip(Magazine,"Mag");
    if(!Id) Equip(Slide,"SlideSight");
    else Slide->SetStaticMesh(nullptr);
    PoseWeapon(0);
}

void ARangeShooter::StartReload(bool Preview)
{
    if(ReloadAge<0 && (Preview || Ammo[Caliber]<Capacity())){ReloadAge=0;Zoom=false;}
}

void ARangeShooter::PoseWeapon(float Dt)
{
    // Compress the entire view rig around the optical center near the floor.
    // All grip coordinates, projected sight positions and reload keys stay in sync.
    const double NearFloor=FMath::SmoothStep(0.,58.,-Aim.Pitch+10.);
    const double Scale=1.-Locomotion.Flat()*(.17+.47*NearFloor);
    Weapon->GetAttachParent()->SetRelativeScale3D(FVector(Scale));
    Arms->SetVisibility(Locomotion.Glance<.54);
    const bool Pistol=Caliber==0, Carbine=Caliber==1;
    const bool Aiming=Zoom && ReloadAge<0;
    // Preserve the outgoing velocity even if aim is released mid-raise.
    const double Goal=Aiming?1.:0.;
    const double Omega=Aiming?(Pistol?31.:26.):32.;
    const double Error=Sight-Goal, Damp=FMath::Exp(-Omega*Dt);
    const double C=SightRate+Omega*Error;
    Sight=Goal+(Error+C*Dt)*Damp;
    SightRate=(SightRate-Omega*C*Dt)*Damp;
    if(FMath::Abs(Sight-Goal)<.0005 && FMath::Abs(SightRate)<.02){Sight=Goal;SightRate=0;}
    const double Ads=FMath::Clamp(double(Sight),0.,1.);
    const double Raise=4.*Ads*(1.-Ads);
    View->SetFieldOfView(FMath::Lerp(84.,Pistol?60.:55.,Ads));
    double T=0;
    if(ReloadAge>=0)
    {
        ReloadAge+=Dt;
        T=FMath::Min(1.,double(ReloadAge/ReloadDuration()));
        if(T>=1.){Ammo[Caliber]=Capacity();ReloadAge=-1;}
    }
    auto Ease=[T](double A,double B){return FMath::SmoothStep(A,B,T);};
    const double Lift=Ease(0,.24)*(1.-Ease(.73,1));
    const double Seat=Ease(.63,.71)*(1.-Ease(.71,.79));
    const FVector Hip=Pistol?FVector(51,12,-14):Carbine?FVector(47,14,-12.9):FVector(48,12,-12);
    const FVector Eye=Pistol?FVector(54,0,-7.22):FVector(48,0,-7.5);
    const FVector Service=Pistol?FVector(44,6,4):FVector(52,6,3);
    const double Down=FMath::SmoothStep(48.,86.,-Aim.Pitch)*(1.-Ads)*(1.-Lift);
    const double Crawl=FMath::Lerp(Locomotion.Pull,1.,Locomotion.Brace)*(1.-Ads)*(1.-Lift);
    const FVector Carry(-5.+3.*FMath::Cos(Locomotion.CrawlPhase),4.,-3.+1.8*FMath::Sin(Locomotion.CrawlPhase));
    const FVector Base=FMath::Lerp(FMath::Lerp(Hip,Eye,Ads),Service,Lift)+FVector(1.45*Raise,.75*Raise,Seat*.72+.66*Raise)+FVector(1.,8.,3.)*Down+Carry*Crawl;
    const FRotator ServiceRotation=FRotator(Pistol?-4:-5,Pistol?-18:-22,23)*Lift;
    const FRotator HipRotation=FRotator(-2.8,-7,-4)*(Carbine?1.-Lift:0.);
    const FRotator Cant=ServiceRotation+FRotator(-1.65,.6,-3.1)*Raise+HipRotation*(1.-Ads)
        +FRotator(-5.,3.,-9.)*(Locomotion.Brace*(1.-Ads)*(1.-Lift));
    // Use actual blended running strides. The input edge precedes Fire in Tick.
    const auto* PC=Cast<APlayerController>(GetController());
    const bool Trigger=PC && (PC->IsInputKeyDown(EKeys::LeftMouseButton) || PC->WasInputKeyJustPressed(EKeys::LeftMouseButton));
    const double Run=Aiming || Trigger || SinceShot<.24 || T>0 ? 0. : Gait.Sprint;
    Gait.LowReady+=(Run-Gait.LowReady)*(1.-FMath::Exp(-Dt*(Run>Gait.LowReady?13.:29.)));
    if(T>0 || Dt==0.) Gait.LowReady=0.;
    // External carry has a longer travel than the viewmodel. Preserve its
    // velocity on reversals and keep it current across camera toggles.
    const double Response=Trigger || SinceShot<.24?40.:Aiming?21.:17.;
    // Track the underlying sprint during a reload. Character view blends
    // over it, so releasing the magazine returns straight to the live carry.
    const bool HeldAim=PC && PC->IsInputKeyDown(EKeys::RightMouseButton);
    const double CarryGoal=T>0 && !HeldAim && !Trigger && SinceShot>=.24?Gait.Sprint:Run;
    const double Delta=Gait.Carry-CarryGoal, Rate=Gait.CarryRate+Response*Delta;
    const double Decay=FMath::Exp(-Response*Dt);
    Gait.Carry=CarryGoal+(Delta+Rate*Dt)*Decay;
    Gait.CarryRate=(Gait.CarryRate-Response*Rate*Dt)*Decay;
    if(Dt==0.) Gait.Carry=Gait.CarryRate=0.;
    const double Lower=Gait.LowReady*(1.-Ads)*(1.-FMath::SmoothStep(15.,47.,-Aim.Pitch));
    const double Swing=Gait.ShoulderSwing;
    const FVector Tuck(-3.,-5.+2.*Swing,(Pistol?-6.:Carbine?-9.:-8.)+Swing*Swing);
    const FRotator Rest(Pistol?-17.:Carbine?-12.:-14.,(Pistol?-4.:Carbine?-18.:-25.)+6.*Swing,-9.+4.*Swing);
    const FVector Sway=Locomotion.WeaponOffset*(1.-Ads);
    FVector Origin=Base+Tuck*Lower+Sway;
    FQuat Pose=(Cant+Rest*Lower).Quaternion();
    // Keep the separate character pose and the authored sight, service
    // and sprint endpoints. Rotate around the bore so sway moves both hands
    // while the projected barrel line continues through the reticle.
    const double HipWeight=(1.-Ads)*(1.-Lift)*(1.-Lower);
    if(!Pistol && (!Inspection.Active || Inspection.Raw) && HipWeight>0.)
    {
        const FHitResult Hit=CrosshairTrace();
        // Avoid swinging the gun sideways when the eye is against cover.
        const double Depth=Hit.bBlockingHit?FMath::Max(180.,double(Hit.Distance)):3000.;
        const FVector Bore(0.,0.,Carbine?2.:4.24);
        const FVector Pivot=FVector(Hip.X,8.,-6.5)+FVector(1.,8.,3.)*Down+Sway;
        const FQuat Aligned=(FVector(Depth,0.,0.)-Pivot).Rotation().Quaternion();
        Origin=FMath::Lerp(Origin,Pivot-Aligned.RotateVector(Bore),HipWeight);
        Pose=FQuat::Slerp(Pose,Aligned,HipWeight);
    }
    const FQuat Rot=Recoil->WeaponOffset.GetRotation()*Pose;
    Weapon->SetRelativeLocationAndRotation(Origin+Recoil->WeaponOffset.GetLocation(),Rot);
    Weapon->GetAttachParent()->SetRelativeLocationAndRotation(FVector::ZeroVector,FQuat::Identity);
    // The pistol latch exposes the base before the fingers close. On
    // insertion, keep the grip low until the final push into the well.
    const double Latch=Pistol?.35*Ease(.095,.18)*(1.-Ease(.715,.785)):0.;
    const double Out=Latch+(1.-Latch)*Ease(.268,.403)*(1.-Ease(.53,.715));
    const double Away=Ease(.34,.46)*(1.-Ease(.48,.595));
    const FVector Extract=Pistol?FVector(-4.1,0,-12):FVector(0,0,-16);
    // Move the spent magazine below the view, then bring up the replacement.
    const FTransform ReloadReference(ServiceRotation+HipRotation,FMath::Lerp(Hip,Service,Lift)+FVector(0,0,Seat*.72));
    // The baked hand follows weapon sway even at the bottom of the arc.
    // Keep its magazine in that same frame through the exchange.
    const FTransform& PocketFrame=FirstPersonReloads[Caliber]?ReloadReference:Weapon->GetRelativeTransform();
    const FVector Pocket=PocketFrame.InverseTransformPosition(FVector(27,-23,-44));
    // The replacement approaches from farther left, straightening before contact.
    const double Fresh=Ease(.46,.48);
    const FVector Exit=FVector(-1,-4,0);
    const FVector Retrieve=PocketFrame.InverseTransformVectorNoScale(FVector(4,-6,1.5));
    const double Arc=4.*Away*(1.-Away);
    const double Rock=!Pistol?-12.*Ease(.246,.34)*(1.-Ease(.59,.71)):0.;
    Magazine->SetRelativeLocationAndRotation(FMath::Lerp(Extract*Out,Pocket,Away)+(Exit+Retrieve*Fresh)*Arc,
        FRotator(Rock,(-13+Fresh*22)*Away,(19-Fresh*24)*Away));
    Magazine->SetVisibility(T<.458 || T>.477);
    const double Rack=Ease(.785,.855)*(1.-Ease(.855,.914));
    const double Kick=1.-FMath::SmoothStep(.024,.105,double(SinceShot));
    Slide->SetRelativeLocation(FVector(-2.8*FMath::Max(Rack,Kick),0,0));
    PoseHands(T,ReloadReference);
#if WITH_EDITOR
    if(TestStage && Pistol && T>0 && FirstPersonReloads[0] && FParse::Param(FCommandLine::Get(),TEXT("GripTrace")))
    {
        extern void TracePistolGrip(const ARangeShooter& Shooter,double Phase);
        TracePistolGrip(*this,T);
    }
#endif
    Flash->SetRelativeLocation(Weapon->GetRelativeLocation()+Rot.RotateVector(Pistol?FVector(13,0,5.7):FVector(44,0,Carbine?2.:4.)));
}

void ARangeShooter::CheckWeapons(float Dt)
{
    if(TestTime==0)
    {
        int32 TestBay=1;
        FParse::Value(FCommandLine::Get(),TEXT("RangeBay="),TestBay);
        EnterBay(FMath::Clamp(TestBay,1,9));
        Select(TestStage-1);
#if WITH_EDITOR
        if(FParse::Param(FCommandLine::Get(),TEXT("BakeFPPistol")))
        {
            extern bool BakeFPPistol(ARangeShooter& Shooter);
            const bool Saved=BakeFPPistol(*this);
            UE_LOG(LogTemp,Display,TEXT("FP pistol bake saved=%d"),Saved);
            CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
            return;
        }
#endif
    }
    TestTime+=Dt;
    auto Cross=[&](float At){return TestTime>=At && TestTime-Dt<At;};
    const bool Hands=FParse::Param(FCommandLine::Get(),TEXT("HandsCheck"));
    Zoom=TestTime>.55f && TestTime<1.38f;
    if(TestStage==1 && FParse::Param(FCommandLine::Get(),TEXT("MovingReloadCheck")))
    {
        if(TestTime>=1.38f && TestTime<1.52f) Zoom=true;
        if(TestTime>=1.52f) Locomotion.WeaponOffset=FVector(-1.5,1.75,-.8)*FMath::Sin((TestTime-1.52f)*8.);
    }
    if(Hands && TestTime>.625f && TestTime<.70f) Zoom=false;
    if(Cross(1.24f)) Fire();
    if(Cross(1.52f)) StartReload();
    if(Cross(1.9f)){Fire();ensureAlways(Ammo[Caliber]==Capacity()-1);}
    PoseWeapon(Dt);
    if(Hands && Cross(1.16f)) ensureAlways(Sight>.999f && FMath::Abs(Weapon->GetRelativeLocation().Y)<.05);
    const float End=1.52f+ReloadDuration();
    if(FParse::Param(FCommandLine::Get(),TEXT("HandsCheck")))
        for(int Phase:{5,10,15,21,26,34,39,45,50,55,60,64,71,76,82,86,91,96})
            if(Cross(1.52f+.01f*Phase*ReloadDuration()))
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Grip%d_%d.png"),Caliber,Phase),true,false);
    for(float At:{.47f,1.16f,1.52f+.28f*ReloadDuration(),End+.22f})
        if(Cross(At))
        {
            UE_LOG(LogTemp,Display,TEXT("WeaponView slot=%d t=%.2f sight=%.2f rounds=%d"),Caliber,At,Sight,Ammo[Caliber]);
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Gun%d_%d.png"),Caliber,At<.5?0:At<1.3?1:At<End?2:3),true,false);
        }
    if(TestTime>End+.4f)
    {
        ensureAlways(Ammo[Caliber]==Capacity() && Magazine->GetRelativeLocation().IsNearlyZero());
        TestTime=0;
        if(++TestStage>3) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
    }
}
