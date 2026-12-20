#include "PointBlankRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "PhysicsEngine/BodyInstance.h"

namespace
{
const FName WristNames[]={"hand_l","hand_r"};
const FName ShoulderNames[]={"upperarm_l","upperarm_r"};
}

void ARangeDummy::PrepareBrace(float Dt)
{
    const float Remaining=Motion.Deadline-Motion.Time;
    if(Remaining>.56f || Stance.Grounded) return;
    const FVector Chest=Body->GetSocketLocation("spine_05");
    const FVector Pelvis=Body->GetSocketLocation("pelvis");
    const FVector Forward=-GetActorForwardVector();
    const FVector Tilt=(Chest-Pelvis).GetClampedToMaxSize2D(35.);
    const FVector Estimate=(Tilt*4.+StaggerVelocity+Forward*32.).GetSafeNormal2D();
    if(FallDirection.IsNearlyZero()) FallDirection=Estimate.IsNearlyZero()?Forward:Estimate;
    else FallDirection=FMath::Lerp(FallDirection,Estimate,1.-FMath::Exp(-Dt*9.)).GetSafeNormal2D();
    ScanIn-=Dt;
    const bool Scan=ScanIn<=0;
    if(Scan) ScanIn=.063f;
    FCollisionQueryParams Q(NAME_None,false,this);
    if(Scan) for(TActorIterator<ARangeDummy> It(GetWorld());It;++It) Q.AddIgnoredActor(*It);
    for(int I=0;I<2;++I)
    {
        auto& B=Brace[I];
        const float Ability=I?Function.RightArm:Function.LeftArm;
        if(Ability<Function.MinimumGrip){B.Weight=0;B.Released=true;continue;}
        const FVector Shoulder=Body->GetSocketLocation(ShoulderNames[I]);
        const FVector Out=GetActorRightVector()*(I?-1.:1.);
        const double Alignment=FVector::DotProduct(Out,FallDirection);
        const FVector Reach=(FallDirection+Out*.38).GetSafeNormal2D();
        if(B.Cover && (!B.Surface.IsValid() || FVector::Dist(Shoulder,B.Target)>79 ||
           FVector::DotProduct(B.Target-Shoulder,FallDirection)<-20))
        {
            B.Cover=false;
            B.Edge=false;
            B.Weight*=.5f;
        }
        if(!B.Cover && Scan && Alignment>-.6)
        {
            double Best=-1.e6;
            for(double Yaw:{0.,-26.,26.,-50.,50.})
            {
                const FVector Ray=FRotator(0,Yaw,0).RotateVector(Reach);
                if(FVector::DotProduct(Ray,FallDirection)<.2 || FVector::DotProduct(Ray,Out)<-.58) continue;
                FHitResult Wall;
                const FVector Start=Shoulder-FVector(0,0,39);
                if(!GetWorld()->LineTraceSingleByChannel(Wall,Start,Start+Ray*72,ECC_Visibility,Q) || Wall.bStartPenetrating ||
                    FMath::Abs(Wall.ImpactNormal.Z)>.45 || !Wall.GetComponent()) continue;
                const FVector N=Wall.ImpactNormal;
                FHitResult Top;
                const FVector Over=Wall.ImpactPoint-N*5;
                const bool Edge=GetWorld()->LineTraceSingleByChannel(Top,Over+FVector(0,0,47),Over-FVector(0,0,23),ECC_Visibility,Q)
                    && !Top.bStartPenetrating && Top.Distance>1 && Top.GetComponent()==Wall.GetComponent() && Top.ImpactNormal.Z>.8;
                const FVector Goal=Edge?Top.ImpactPoint+N*7+FVector(0,0,6):Wall.ImpactPoint+N*8+FVector(0,0,20);
                // Reject cross-body reaches that would drag an elbow through the face.
                if(FVector::DotProduct(Goal-Shoulder,Out)<-15.) continue;
                if(I==1 && Brace[0].Cover && FVector::Dist(Goal,Brace[0].Target)<24.) continue;
                const double Length=FVector::Dist(Shoulder,Goal);
                if(Length>66 || Length<17 || GetWorld()->LineTraceTestByChannel(Shoulder,Goal,ECC_Visibility,Q)) continue;
                const double Score=(Edge?26.:0.)+32*FVector::DotProduct(Ray,FallDirection)-FMath::Abs(Length-46.);
                if(Score<=Best) continue;
                Best=Score;
                B.Cover=true;
                B.Edge=Edge;
                B.Target=Goal;
                B.Normal=Edge?FVector::UpVector:N;
                B.Surface=Wall.GetComponent();
            }
        }
        if(!B.Cover)
        {
            // Reach into the fall before the floor is within arm's length.
            const FVector Landing=Shoulder+Reach*76;
            FHitResult Floor;
            if(Scan && GetWorld()->LineTraceSingleByChannel(Floor,Landing,Landing-FVector(0,0,210),ECC_Visibility,Q) && !Floor.bStartPenetrating && Floor.ImpactNormal.Z>.7)
                B.Target.Z=Floor.ImpactPoint.Z+6;
            B.Target.X=Landing.X;
            B.Target.Y=Landing.Y;
            B.Normal=FVector::UpVector;
        }
        const float ReachDelay=Alignment<-.22?.115f:0.f;
        const float StartTime=FMath::Min(.54f,Motion.Deadline*.83f)-ReachDelay;
        const float Progress=FMath::SmoothStep(0.f,FMath::Max(.13f,StartTime*.83f),StartTime-Remaining);
        const float Strength=FMath::Clamp(Ability*1.45f,.42f,1.f);
        B.Weight=FMath::FInterpConstantTo(B.Weight,Progress*Strength*(B.Cover?1.f:Alignment<-.55?.62f:.98f),Dt,6.f);
    }
}

void ARangeDummy::BlendFall(float Dt)
{
    const float Old=FallAge;
    FallAge+=Dt;
    const bool Check=FParse::Param(FCommandLine::Get(),TEXT("RangeCheck"));
    if(Motion.Zone==ERangeZone::Head)
    {
        if(Old==0)
        {
            Body->SetAllBodiesPhysicsBlendWeight(1);
            if(Motion.Critical==ERangeCritical::Head)
            {
                Body->SetEnablePhysicsBlending(true);
                if(Dt==0) Body->WakeAllRigidBodies();
            }
        }
        return;
    }
    if(Old<.28f)
    {
        // Fade the outgoing motion into the live simulation.
        // The pelvis follows momentum first, the spine and hands trail it.
        const float Core=FMath::SmoothStep(0.f,.17f,FallAge);
        const float Torso=FMath::SmoothStep(0.f,.22f,FallAge);
        const float Arms=FMath::SmoothStep(.025f,.26f,FallAge);
        Body->SetAllBodiesPhysicsBlendWeight(.17f+.83f*Core);
        Body->SetAllBodiesBelowPhysicsBlendWeight("spine_01",.12f+.88f*Torso);
        for(FName S:ShoulderNames) Body->SetAllBodiesBelowPhysicsBlendWeight(S,.1f+.9f*Arms);
        if(FallAge>=.26f) Body->SetAllBodiesPhysicsBlendWeight(1);
    }
    if(Check && FallAge>=.15f && Old<.15f)
        UE_LOG(LogTemp,Display,TEXT("Fall follow pelvis=%s vel=%s"),*Body->GetSocketLocation("pelvis").ToCompactString(),*Body->GetPhysicsLinearVelocity("pelvis").ToCompactString());
    for(int I=0;I<2;++I)
    {
        auto& B=Brace[I];
        const FName Hand=WristNames[I];
        const float Grip=I?Function.RightArm:Function.LeftArm;
        if(B.Released || B.Weight<.1f || Grip<Function.MinimumGrip || !Body->IsSimulatingPhysics(Hand)) continue;
        const auto* PalmBody=Body->GetBodyInstance(Hand);
        if(!PalmBody) continue;
        const FVector Palm=PalmBody->GetCOMPosition();
        const FVector Shoulder=Body->GetBoneLocation(ShoulderNames[I]);
        const FVector Velocity=Body->GetPhysicsLinearVelocity(Hand);
        const double Error=FVector::Dist(Palm,B.Target);
        if(Check && Dt==0)
            UE_LOG(LogTemp,Display,TEXT("Brace %s cover=%d edge=%d weight=%.2f error=%.1f target=%s"),*Hand.ToString(),B.Cover,B.Edge,B.Weight,Error,*B.Target.ToCompactString());
        if(B.Cover && (!B.Surface.IsValid() || FVector::Dist(Shoulder,B.Target)>77 || (B.Hold>=0 && Error>27)))
        {
            B.Released=true;
            continue;
        }
        if(B.Hold<0 && (B.Cover?Error<13.:Palm.Z<B.Target.Z+9))
        {
            B.Hold=FallAge;
            if(Check) UE_LOG(LogTemp,Display,TEXT("Brace contact %s cover=%d age=%.3f error=%.1f"),*Hand.ToString(),B.Cover,FallAge,Error);
        }
        const float Duration=(B.Edge?.36f:B.Cover?.24f:.16f)*Grip;
        const float Age=FallAge-B.Hold;
        if((B.Hold>=0 && Age>Duration) || FallAge>.64f)
        {
            B.Released=true;
            continue;
        }
        if(Dt<=0) continue;
        if(B.Hold>=0)
        {
            // Brief compliant load. A wall can resist pressure, only an edge
            // can sustain a short pull. Never weld the ragdoll to the prop.
            FVector Force=(B.Target-Palm)*730.-Velocity*34.;
            if(!B.Edge)
            {
                const double Push=FMath::Max(0.,FVector::DotProduct(Force,B.Normal));
                Force=B.Normal*Push+FVector::VectorPlaneProject(Force,B.Normal).GetClampedToMaxSize(Push*.48);
            }
            const double Fade=1.-FMath::SmoothStep(.35,1.,double(Age/Duration));
            Body->AddForce(Force.GetClampedToMaxSize(16500.)*(Fade*Grip),Hand,true);
        }
        else if(FallAge<.32f)
        {
            const FVector Goal=Shoulder+(B.Target-Shoulder).GetClampedToMaxSize(56.);
            const FVector Relative=Velocity-Body->GetPhysicsLinearVelocity(ShoulderNames[I]);
            const FVector Effort=((Goal-Palm)*335.-Relative*17.).GetClampedToMaxSize(4600.)*B.Weight;
            Body->AddForce(Effort,Hand,true);
            Body->AddForce(-Effort*.32,ShoulderNames[I],true);
        }
    }
}




