#include "DockImpactFX.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"

void FDockImpactFX::Prepare(UWorld& World)
{
    if (Ready || World.GetNetMode()==NM_DedicatedServer || !World.GetGameState()) return;
    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Disc=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    UStaticMesh* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Matte=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PointBlank/Effects/M_PB_Impact.M_PB_Impact"));
    if (!Cube || !Disc || !Ball || !Matte) return;
    const FLinearColor Colors[Count]={
        {.26f,.21f,.15f},{.009f,.007f,.006f}, {.44f,.38f,.31f},
        {.56f,.27f,.09f},{.23f,.048f,.014f},{15.f,5.2f,.62f,.91f},
        {.49f,.44f,.36f,.13f},{20.f,10.f,2.1f,.78f}
    };
    for (int I=0;I<Count;++I)
    {
        auto* Group=NewObject<UInstancedStaticMeshComponent>(World.GetGameState(),NAME_None,RF_Transient);
        Group->SetMobility(EComponentMobility::Movable);
        Group->SetStaticMesh(I<=Pit?Disc:I>=Dust?Ball:Cube);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetGenerateOverlapEvents(false);
        Group->SetCanEverAffectNavigation(false);
        Group->SetCastShadow(false);
        Group->SetCullDistances(6000,7800);
        auto* Mat=UMaterialInstanceDynamic::Create(I>=Spark && Glow?Glow:Matte,Group);
        Mat->SetVectorParameterValue(TEXT("Color"),Colors[I]);
        if (I>=Spark) Mat->SetScalarParameterValue(TEXT("Density"),Colors[I].A);
        Group->SetMaterial(0,Mat);
        Group->RegisterComponent();
        Pools[I].Mesh=Group;
    }
    Ready=true;
}

void FDockImpactFX::Emit(UWorld& World,FVector Point,FVector Normal,EDockSurface Surface,uint8 Slot)
{
    Prepare(World);
    if (!Ready) return;
    const bool Soft=Surface==EDockSurface::Body;
    const bool Hot=Surface==EDockSurface::Metal;
    const bool Timber=Surface==EDockSurface::Wood;
    const double Energy=Slot==0?.82:Slot==1?1.:1.2;
    Normal=Normal.GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);
    FVector U,V;
    Normal.FindBestAxisVectors(U,V);
    if (!Soft)
    {
        // A shallow chipped rim and a recessed-looking dark centre. Recycle
        // the oldest pair at capacity instead of growing a decal list.
        const FQuat Rotation=FRotationMatrix::MakeFromZ(Normal).ToQuat()*FQuat(FVector::UpVector,Random.FRand()*PI);
        const double Width=Energy*Random.FRandRange(4.f,5.4f);
        for (int I=Rim;I<=Pit;++I)
        {
            FPool& Pool=Pools[I];
            auto* Group=Pool.Mesh.Get();
            if (!Group) continue;
            const double W=Width*(I==Rim?1.:.67);
            const FTransform T(Rotation,Point+Normal*(I==Rim?.20:.36),
                FVector(W,W*(Timber?.65:.85),.14)/100.);
            if (Pool.Cursor<Group->GetInstanceCount()) Group->UpdateInstanceTransform(Pool.Cursor,T,true,true,true);
            else Group->AddInstance(T,true);
            Pool.Cursor=(Pool.Cursor+1)%128;
        }
    }
    auto Spawn=[&](ELayer Kind,FVector Velocity,FVector Size,float Life,float Gravity)
    {
        FPool& Pool=Pools[Kind];
        auto* Group=Pool.Mesh.Get();
        if (!Group) return;
        const int Limit=Kind==Flash?6:Kind==Dust?18:Kind==Spark?48:24;
        const int Id=Pool.Cursor;
        Pool.Cursor=(Id+1)%Limit;
        if (Id>=Pool.Particles.Num()) Pool.Particles.AddDefaulted();
        Pool.Particles[Id]={Point+Normal*1.3,Velocity,Size*Energy,Life,Gravity,float(Random.FRandRange(-18.f,18.f))};
        const FTransform T(Velocity.Rotation(),Point+Normal*1.3,Size*(Energy*.01));
        if (Id>=Group->GetInstanceCount()) Group->AddInstance(T,true);
        else Group->UpdateInstanceTransform(Id,T,true,false,true);
    };
    if (Hot) Spawn(Flash,Normal*36,FVector(9),.065f,0);
    const int Pieces=Soft?5:Hot?9:6;
    for (int I=0;I<Pieces;++I)
    {
        const double Angle=(I+Random.FRand())*2.*PI/Pieces;
        const FVector Tangent=U*FMath::Cos(Angle)+V*FMath::Sin(Angle);
        const FVector Velocity=(Tangent*Random.FRandRange(.36f,1.f)+Normal*Random.FRandRange(.28f,.77f))*
            ((Hot?970.:Soft?245.:415.)*Energy*Random.FRandRange(.58f,1.f));
        if (Hot) Spawn(Spark,Velocity,FVector(Random.FRandRange(8.f,18.f),.68,.68),Random.FRandRange(.11f,.28f),880);
        else if (Soft) Spawn(Cloth,Velocity,FVector(3.1,1.4,.91),Random.FRandRange(.09f,.19f),700);
        else Spawn(Timber?Splinter:Stone,Velocity,
            FVector(Timber?5.6:2.7,1.6,1.1)*Random.FRandRange(.57f,1.32f),Random.FRandRange(.19f,.39f),980);
        if (!Hot && I<(Soft?1:3))
            Spawn(Dust,Velocity*.17+FVector(0,0,20),FVector(Soft?8.:12.),Soft?.15f:.36f,0);
    }
}

void FDockImpactFX::Tick(float Dt)
{
    if (!Ready) return;
    // Integrate analytically. No gameplay physics bodies or scene queries.
    for (int I=Stone;I<Count;++I)
    {
        FPool& Pool=Pools[I];
        auto* Group=Pool.Mesh.Get();
        if (!Group) continue;
        bool Dirty=false;
        for (int Id=0;Id<Pool.Particles.Num();++Id)
        {
            FParticle& P=Pool.Particles[Id];
            if (P.Age>=P.Life) continue;
            const double T=P.Age=FMath::Min(P.Life,P.Age+Dt);
            const double A=T/P.Life;
            const FVector G(0,0,-P.Gravity);
            const FVector Position=P.Start+(P.Velocity+G*(.5*T))*T;
            FQuat Orientation=(P.Velocity+G*T).Rotation().Quaternion();
            if (I<Spark) Orientation*=FQuat(FVector::RightVector,T*P.Spin);
            const double Scale=I==Dust?(1.+A*2.)*(1.-FMath::SmoothStep(.43,1.,A)):
                I==Flash?1.-A:1.-FMath::SmoothStep(.44,1.,A);
            Group->UpdateInstanceTransform(Id,FTransform(Orientation,Position,P.Size*(Scale*.01)),true,false,true);
            Dirty=true;
        }
        if (Dirty) Group->MarkRenderInstancesDirty();
    }
}
