#include "RangeMovement.h"
#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void ARangeShooter::ResetMovement()
{
    Locomotion=FRangeMovement();
    Gait=FPlayerStep();
    View->SetRelativeLocation(FVector::ZeroVector);
}

void ARangeShooter::MovePlayer(FVector Input,bool Jog,float Dt)
{
    if(Dt<=0) return;
    auto& M=Locomotion;
    const double Duration=FMath::Min(double(Dt),.1);
    const double Wanted=M.DropGoal();
    const double Time=FMath::Min(M.DropDuration,M.DropTime+Duration);
    const double U=M.DropDuration>0?Time/M.DropDuration:1.;
    const double Next=FMath::Clamp(FMath::CubicInterp(M.DropStart,M.StartRate*M.DropDuration,Wanted,0.,U),0.,FRangeMovement::CrouchDepth);
    // The sweep bottom stays 2 cm above the range floor in every stance.
    auto Half=[](double Depth){return 84.-59.*Depth/124.;};
    auto ShapeAt=[&](double Depth){return FCollisionShape::MakeCapsule(FMath::Min(38.,Half(Depth)),Half(Depth));};
    FCollisionQueryParams Query(SCENE_QUERY_STAT(RangeWalk),false);
    if(Next>=M.Depth || !GetWorld()->OverlapBlockingTestByChannel(GetActorLocation()+FVector(0,0,Half(Next)-161.),
        FQuat::Identity,ECC_Visibility,ShapeAt(Next),Query))
    {
        M.Depth=Next;
        M.DropTime=Time;
        M.DropRate=U<1.?6.*U*(1.-U)*(Wanted-M.DropStart)/M.DropDuration+M.StartRate*(1.-U)*(1.-3.*U):0.;
    }
    else
    {
        M.DropStart=M.Depth;
        M.StartRate=M.DropRate=M.DropTime=0;
        M.DropDuration=.18+.0058*FMath::Abs(Wanted-M.Depth);
    }
    const double Flat=M.Flat();
    const double Catch=FMath::SmoothStep(56.,108.,M.Depth)*FMath::SmoothStep(0.,78.,FMath::Abs(M.DropRate));
    M.Brace+=(Catch-M.Brace)*(1.-FMath::Exp(-Duration*(Catch>M.Brace?19.:10.)));
    M.Glance=FMath::FInterpConstantTo(M.Glance,M.LookingBack && Flat>.9?1.:0.,Duration,2.35);
    const FVector Desired=FRangeMovement::Desired(Input,Jog && Wanted==0 && M.Depth==0,Zoom,Aim.Yaw);
    const FRotator Heading(0,Aim.Yaw,0);
    const FVector Direction=Desired.GetSafeNormal2D();
    const bool Crawling=Flat>.92 && !Desired.IsNearlyZero();
    // Plan a contact in world space. Preserve it through camera sway and small turns.
    auto Reach=[&](FVector At)
    {
        const FVector Local=Heading.UnrotateVector(Direction);
        return At+Heading.RotateVector(FVector(33.+17.*Local.X,-17.+10.*Local.Y,-159.));
    };
    if(Crawling && !M.HasPlant)
    {
        M.CrawlPhase=0;
        M.PlantPoint=Reach(GetActorLocation());
        M.HandYaw=M.PlantYaw=Aim.Yaw;
        M.HasPlant=true;
    }
    if(!Crawling && M.Pull<.001) M.HasPlant=false;
    // Release early on a hard turn instead of pulling the arm through the torso.
    if(Crawling && M.Stroke()<M.ContactEnd)
    {
        const FVector Relative=Heading.UnrotateVector(M.PlantPoint-GetActorLocation());
        if(Relative.X<4. || Relative.X>55. || Relative.Y>9. || Relative.Y< -43.)
            M.CrawlPhase=2.*PI*M.ContactEnd;
    }
    const FVector Target=Desired*FMath::Lerp(1.-.51*M.Low(),.235,Flat);
    if(Target.IsZero() && Locomotion.Velocity.IsNearlyZero() &&
       M.HipLag.IsNearlyZero() && M.Pull<.0001 && Locomotion.Weight<.0001 && Locomotion.Load.IsNearlyZero() && FMath::Abs(Locomotion.Focus-double(Zoom))<.0001) return;
    // The pawn owns the room meshes. Ignoring the pawn here would skip the walls.
    const FCollisionShape Shape=ShapeAt(M.Depth);
    const FVector Offset(0,0,161.-Half(M.Depth));
    const FVector Start=GetActorLocation();
    FVector At=Start;
    const FVector Previous=Locomotion.Velocity;
    const int Count=FMath::Max(1,FMath::CeilToInt(Duration*120.-.0001));
    const double StepTime=Duration/Count;
    double Distance=0;
    const FVector Right=FRotator(0,Aim.Yaw,0).RotateVector(FVector::RightVector);
    for(int Index=0;Index<Count;++Index)
    {
        // Project intent as well as velocity. Otherwise holding forward
        // against cover consumes most of the acceleration for a sidestep.
        const FVector Wall=Locomotion.WallNormal;
        Locomotion.WallNormal=FVector::ZeroVector;
        const double Phase=M.Stroke();
        const double Force=FMath::Sin(PI*FMath::Min(1.,Phase/M.ContactEnd));
        const double Drive=(.1+1.92*FMath::Square(Force))*FMath::Lerp(.15,1.,M.Pull);
        const FVector Intent=Target*FMath::Lerp(1.,Drive,Flat);
        const bool Pressing=FVector::DotProduct(Intent,Wall)<0.;
        FVector Delta=Locomotion.Advance(Pressing?FVector::VectorPlaneProject(Intent,Wall):Intent,StepTime,Right);
        if(Pressing)
        {
            FHitResult Contact;
            const FVector Center=At-Offset;
            if(GetWorld()->SweepSingleByChannel(Contact,Center,Center-Wall*.65,FQuat::Identity,ECC_Visibility,Shape,Query))
                Locomotion.WallNormal=Contact.Normal.GetSafeNormal2D();
        }
        const FVector Before=At;
        for(int Pass=0;Pass<2 && !Delta.IsNearlyZero();++Pass)
        {
            FHitResult Hit;
            const FVector Center=At-Offset;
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
        const double Travel=(At-Before).Size();
        Distance+=Travel;
        if(Crawling && Travel>.0001)
        {
            M.CrawlPhase+=2.*PI*StepTime/.82;
            if(M.Stroke()>=1.)
            {
                M.CrawlPhase-=2.*PI;
                M.PlantPoint=Reach(At);
                M.PlantYaw=Aim.Yaw;
            }
        }
    }
    if(!At.Equals(Start)) SetActorLocation(At);
    Locomotion.Present(Previous,Distance,Aim.Yaw,Zoom,Duration);
    if(M.HasPlant)
    {
        const double Swing=M.Recovery();
        const double Lift=FMath::Sin(PI*Swing);
        M.CrawlHand=FMath::Lerp(M.PlantPoint,Reach(At),Swing)+Heading.RotateVector(FVector(0,-5,10)*Lift);
        M.HandYaw=M.PlantYaw+FRotator::NormalizeAxis(Aim.Yaw-M.PlantYaw)*Swing;
    }
    M.Pull=FMath::FInterpConstantTo(M.Pull,Crawling && Distance>.001?1.:0.,Duration,7.);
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
    UpdatePlayerBody(Dt);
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
