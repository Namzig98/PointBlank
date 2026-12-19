#include "PointBlankRange.h"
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
    Sight=0;
    const FString Model=Id==0?TEXT("Pistol"):Id==1?TEXT("P90"):TEXT("Rifle");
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

void ARangeShooter::StartReload()
{
    if(ReloadAge<0 && Ammo[Caliber]<Capacity()){ReloadAge=0;Zoom=false;}
}

void ARangeShooter::PoseWeapon(float Dt)
{
    const bool Pistol=Caliber==0, Top=Caliber==1;
    const bool Aiming=Zoom && ReloadAge<0;
    Sight=FMath::FInterpConstantTo(Sight,Aiming?1.f:0.f,Dt,Aiming?(Pistol?6.f:4.7f):6.5f);
    const double Ads=FMath::SmoothStep(0.,1.,double(Sight));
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
    const FVector Hip=Pistol?FVector(42,13,-16):Top?FVector(32,13,-19):FVector(40,12,-14);
    const FVector Eye=Pistol?FVector(43,0,-7.22):Top?FVector(33,0,-12.45):FVector(43,0,-7.5);
    const FVector Service=Pistol?FVector(37,3,-1):Top?FVector(42,3,-12):FVector(51,0,0);
    const FVector Base=FMath::Lerp(FMath::Lerp(Hip,Eye,Ads),Service,Lift)+FVector(0,0,Seat*1.1);
    const FRotator Cant=FRotator(Pistol?6:Top?-9:4,Pistol?-38:Top?-24:-36,Top?42:48)*Lift;
    const FQuat Rot=Recoil->WeaponOffset.GetRotation()*Cant.Quaternion();
    Weapon->SetRelativeLocationAndRotation(Base+Locomotion.WeaponOffset*(1.-Ads)+Recoil->WeaponOffset.GetLocation(),Rot);
    const double Out=Ease(.18,.38)*(1.-Ease(.53,.71));
    const double Away=Ease(.29,.45)*(1.-Ease(.45,.61));
    const FVector Extract=Pistol?FVector(-4,0,-12):Top?FVector(-5,0,8):FVector(0,0,-16);
    Magazine->SetRelativeLocationAndRotation(Extract*Out+FVector(-6,-29,Top?42:-30)*Away,FRotator(0,-13*Away,19*Away));
    Magazine->SetVisibility(T<.439 || T>.462);
    const double Rack=Ease(.72,.81)*(1.-Ease(.81,.87));
    const double Kick=1.-FMath::SmoothStep(.024,.105,double(SinceShot));
    Slide->SetRelativeLocation(FVector(-2.8*FMath::Max(Rack,Kick),0,0));
    Flash->SetRelativeLocation(Weapon->GetRelativeLocation()+Rot.RotateVector(Pistol?FVector(13,0,5.7):Top?FVector(34,0,4):FVector(44,0,4)));
}

void ARangeShooter::CheckWeapons(float Dt)
{
    if(TestTime==0){EnterBay(1);Select(TestStage-1);}
    TestTime+=Dt;
    auto Cross=[&](float At){return TestTime>=At && TestTime-Dt<At;};
    Zoom=TestTime>.55f && TestTime<1.38f;
    if(Cross(1.24f)) Fire();
    if(Cross(1.52f)) StartReload();
    if(Cross(1.9f)){Fire();ensureAlways(Ammo[Caliber]==Capacity()-1);}
    PoseWeapon(Dt);
    const float End=1.52f+ReloadDuration();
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
