#include "RangeMovement.h"
#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void ARangeShooter::ResetMovement()
{
    Locomotion=FRangeMovement();
    View->SetRelativeLocation(FVector::ZeroVector);
}

void ARangeShooter::MovePlayer(FVector Input,bool Jog,float Dt)
{
    if(Dt<=0) return;
    const FVector Target=FRangeMovement::Desired(Input,Jog,Zoom,Aim.Yaw);
    if(Target.IsZero() && Locomotion.Velocity.IsNearlyZero() &&
       Locomotion.Weight<.0001 && Locomotion.Load.IsNearlyZero() && FMath::Abs(Locomotion.Focus-double(Zoom))<.0001) return;
    // The pawn owns the room meshes. Ignoring the pawn here would skip the walls.
    FCollisionQueryParams Query(SCENE_QUERY_STAT(RangeWalk),false);
    const FCollisionShape Shape=FCollisionShape::MakeCapsule(38,84);
    const FVector Start=GetActorLocation();
    FVector At=Start;
    const FVector Previous=Locomotion.Velocity;
    const double Duration=FMath::Min(double(Dt),.1);
    const int Count=FMath::Max(1,FMath::CeilToInt(Duration*120.-.0001));
    const double StepTime=Duration/Count;
    double Distance=0;
    for(int Index=0;Index<Count;++Index)
    {
        // Project intent as well as velocity. Otherwise holding forward
        // against cover consumes most of the acceleration for a sidestep.
        const FVector Wall=Locomotion.WallNormal;
        Locomotion.WallNormal=FVector::ZeroVector;
        const bool Pressing=FVector::DotProduct(Target,Wall)<0.;
        FVector Delta=Locomotion.Advance(Pressing?FVector::VectorPlaneProject(Target,Wall):Target,StepTime);
        if(Pressing)
        {
            FHitResult Contact;
            const FVector Center=At-FVector(0,0,77);
            if(GetWorld()->SweepSingleByChannel(Contact,Center,Center-Wall*.65,FQuat::Identity,ECC_Visibility,Shape,Query))
                Locomotion.WallNormal=Contact.Normal.GetSafeNormal2D();
        }
        const FVector Before=At;
        for(int Pass=0;Pass<2 && !Delta.IsNearlyZero();++Pass)
        {
            FHitResult Hit;
            const FVector Center=At-FVector(0,0,77);
            if(!GetWorld()->SweepSingleByChannel(Hit,Center,Center+Delta,FQuat::Identity,ECC_Visibility,Shape,Query))
            {
                At+=Delta;
                break;
            }
            const FVector Normal=Hit.Normal.GetSafeNormal2D();
            if(Normal.IsNearlyZero()){Locomotion.Velocity=FVector::ZeroVector;break;}
            Locomotion.WallNormal=Normal;
            if(Hit.bStartPenetrating)
                At+=Normal*FMath::Min(4.,double(Hit.PenetrationDepth)+.1);
            else At+=Delta*Hit.Time+Normal*.18;
            Delta=FVector::VectorPlaneProject(Delta*(1.-Hit.Time),Normal);
            Locomotion.Velocity-=Normal*FMath::Min(0.,FVector::DotProduct(Locomotion.Velocity,Normal));
        }
        // The rear of the firing hall is open.
        if(At.X< -254.){At.X=-254.;Locomotion.Velocity.X=FMath::Max(0.,Locomotion.Velocity.X);}
        Distance+=(At-Before).Size();
    }
    if(!At.Equals(Start)) SetActorLocation(At);
    Locomotion.Present(Previous,Distance,Aim.Yaw,Zoom,Duration);
    View->SetRelativeLocation(Locomotion.EyeOffset);
}

// The same movement and collision path used by the keyboard, with repeatable input.
void ARangeShooter::CheckMovement(float Dt)
{
    if(TestTime==0) { EnterBay(7);Aim=FRotator::ZeroRotator; }
    const float T=TestTime+.5f*Dt;
    auto Cross=[&](float At){return T>=At && T-Dt<At;};
    FVector Input=FVector::ZeroVector;
    if(T<.5f) Input.X=1;
    else if(T>=.8f && T<1.3f) Input.Y=-1;
    else if(T>=1.3f && T<1.8f) Input.Y=1;
    else if(T>=2.f && T<3.4f) Input.X=1;
    else if(T>=3.4f && T<3.7f) Input=FVector(1,1,0);
    else if(T>=3.7f && T<4.4f) Input.X=-1;
    // Square up to the first low barrier. Hold against it before sliding right.
    if(Cross(2.f)){ResetMovement();SetActorLocation(FVector(0,0,163));Aim=FRotator(0,-10,0);}
    if(Cross(4.5f)){EnterBay(1);Aim=FRotator(0,90,0);}
    if(T>=4.5f && T<5.1f) Input.X=1;
    Zoom=T>=5.1f;
    if(Zoom) Input.X=1;
    MovePlayer(Input,T>=4.5f,Dt);
    TestTime+=Dt;
    for(float Event:{.1f,.2f,.5f,.7f,1.3f,1.4f,1.6f,2.f,3.4f,3.7f,4.4f,4.5f,5.1f,5.6f})
        if(TestTime+.0001f>=Event && TestTime-Dt+.0001f<Event)
            UE_LOG(LogTemp,Display,TEXT("Movement %.2f x=%.2f y=%.2f vx=%.2f vy=%.2f"),Event,
                GetActorLocation().X,GetActorLocation().Y,Locomotion.Velocity.X,Locomotion.Velocity.Y);
    if(Cross(.7f)) ensureAlwaysMsgf(Locomotion.Velocity.IsNearlyZero() && FMath::Abs(GetActorLocation().X-133.87)<1.,TEXT("Walking stop drift"));
    if(Cross(1.6f)) ensureAlwaysMsgf(Locomotion.Velocity.Y>240.,TEXT("Reversal took too long"));
    if(Cross(3.4f)) ensureAlwaysMsgf(FMath::Abs(GetActorLocation().Size2D()-218.)<2.,TEXT("Cover penetration or premature stop"));
    if(Cross(3.7f)) ensureAlwaysMsgf(GetActorLocation().Y> -11.,TEXT("Blocked lateral movement"));
    if(Cross(5.6f)) ensureAlwaysMsgf(FMath::Abs(Locomotion.Velocity.Y-148.2)<1.,TEXT("Aimed speed mismatch"));
    if(TestTime>5.7f) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
}
