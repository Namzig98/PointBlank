#include "PointBlankRange.h"
#include "CombatLab.h"
#include "Engine/World.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"

void ARangeDummy::BeginPlay()
{
    Super::BeginPlay();
    FootRolls.GenerateNewSeed();
    Body->SetAnimInstanceClass(URangePose::StaticClass());
    Body->AddTickPrerequisiteActor(this);
    Body->RegisterOnBoneTransformsFinalizedDelegate(
        FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateUObject(this,&ARangeDummy::PlaceGun));
    Reaction->bFollowThroughPose=true;
}
void ARangeDummy::Fallback(FCaliberHitPayload Hit){}
void ARangeDummy::Stumble(FCaliberHitPayload Hit){Motion.Strength=FMath::Min(1.45f,Motion.Strength+.12f);}

FString ARangeDummy::Respond(const FHitResult& Hit,int32 Id,bool Armor,bool ForceDrop,bool Auto,ERangePart Part)
{
    using P=ERangePart;
    if(Part==P::Count) Part=RegionAt(Hit);
    const auto& Region=FRegionProfile::Get(Part);
    const FVector Local=Body->GetComponentTransform().InverseTransformPosition(Hit.ImpactPoint);
    const bool PalmHit=Part==P::HandL || Part==P::HandR;
    const bool Arm=Region.Arm(),Leg=Region.Leg();
    const ERangeCritical Zone=Region.Critical;
    const bool Head=Zone==ERangeCritical::Head;
    const bool Neck=Zone==ERangeCritical::Neck;
    const bool Heart=Zone==ERangeCritical::Heart;
    const bool Spine=Zone==ERangeCritical::Spine;
    const bool Special=(Auto || ForceDrop) && Zone!=ERangeCritical::None;
    const bool Belly=Region.Zone==ERangeZone::Belly,Chest=Region.Zone==ERangeZone::Chest;
    const TCHAR* Label=Region.Name;
    if(Dead) return Label;
    Armor=Armor && Region.Protected();
    const float Force=Id==0?.68f:Id==1?1.f:1.22f;
    const bool Left=(int32(Part)%2)==0;
    const int32 OldHand=Function.Hand;
    const auto* Profile=UCombatCalibers::Resolve(Reaction->Calibers,Id);
    const auto* Base=UCombatCalibers::Resolve(nullptr,Id);
    const float Power=Profile && Base && Base->Impulse>0?Profile->Impulse/Base->Impulse:1.f;
    const FVector Ray=(Hit.ImpactPoint-Hit.TraceStart).GetSafeNormal();
    const float Contact=Hit.ImpactNormal.IsNearlyZero()?1.f:.72f+.28f*FMath::Clamp(float(-Ray.Dot(Hit.ImpactNormal)),0.f,1.f);
    const float Energy=Power*Contact;
    const float Loss=Injuries.Record(Part,Function.CaliberLoss(Id)*Energy*(Armor?.45f:1.f));
    const float Damage=Force*Energy*Region.Kick;
    ImpactJoint(Hit,Region,Force*Energy*(Armor?.55f:1.f));
    bool LostSupport=false;
    if(Arm || Leg) LostSupport=Function.Damaged(Arm,Left,Loss);
    else Load+=Loss*Force*(Head?3.f:1.f)/FMath::Max(.01f,Function.CaliberLoss(Id));
    if(Part==P::Pelvis)
    {
        // A pelvic injury compromises support on both sides.
        Function.LeftLeg=FMath::Max(0.f,Function.LeftLeg-Loss*(Local.X>=0?.78f:.36f));
        Function.RightLeg=FMath::Max(0.f,Function.RightLeg-Loss*(Local.X<0?.78f:.36f));
        LostSupport=FMath::Max(Function.LeftLeg,Function.RightLeg)<.32f;
    }
    if(Part==P::UpperArmL || Part==P::UpperArmR || Part==P::ShoulderL || Part==P::ShoulderR)
    {
        (Left?WeakLeft:WeakRight)=true;
        const int32 SideHit=Left?1:-1;
        const float Other=Left?Function.RightArm:Function.LeftArm;
        if(OldHand==SideHit && Other>=Function.MinimumGrip && Other>Function.Grip())
            Function.Hand=-SideHit;
    }
    if(PalmHit && OldHand && !DroppedGun)
    {
        if(!Sidearm->IsVisible() || GunStamp<0)
        {
            Sidearm->SetWorldLocation(Body->GetSocketLocation(OldHand>0?"hand_l":"hand_r"));
            GunSpeed=FVector::ZeroVector;
        }
        ReleaseGun();
    }
    else if(Arm && OldHand!=Function.Hand && !DroppedGun)
    {
        if(Transfer>=0 && Transfer<.75f && Function.Hand==GivingHand) Transfer=-1;
        else ChangeGrip(OldHand);
    }
    if(DroppedGun || DeadLeg() || (Leg && FMath::Min(Function.LeftLeg,Function.RightLeg)<=.001f))
    {
        EscapeFrom=Hit.TraceStart;
        Think=0;
        Hiding=Moving=false;
    }
    // Sample movement before the injury interrupts the sprint or sidestep.
    const FTransform MeshFrame=Body->GetComponentTransform();
    const FVector Incoming=MeshFrame.InverseTransformVectorNoScale(Hit.ImpactPoint-Hit.TraceStart);
    const FVector Travel=Motion.Time>=0?StaggerVelocity:RunVelocity;
    if((Head || Spine) && Special && Reaction->State!=ECombatReaction::Collapsed)
    {
        // Release from the current stride, even in the middle of a catch.
        const FVector Carry=SupportAge>=0?FVector::ZeroVector:
            Travel+MeshFrame.TransformVectorNoScale(FVector(LateralSpeed,0,0));
        Motion=FRangeMotion();
        Motion.Zone=ERangeZone::Head;
        Motion.Critical=Zone;
        Dead=Head;
        Motion.Drop=true;
        Motion.Time=0;
        Motion.EntrySpeed=Carry.Size2D();
        Motion.Bone=Hit.BoneName;
        StaggerVelocity=Carry;
        RunHeading=Carry.GetSafeNormal2D();
        TravelDistance=RunSpeed=LateralSpeed=0;
        CatchSteps=0;
        SupportAge=-1;
        SupportHand=INDEX_NONE;
        Moving=Catching=Engaged=false;
        if(!DroppedGun) Sidearm->SetVisibility(false);
        Muzzle->SetIntensity(0);
        for(auto& B:Brace) B=FRangeBrace();
        // Keep each limb's recent swing on an immediate release. Refresh
        // the sockets without differentiating the same frame twice.
        const bool HasHistory=FallSamples.Num()>0;
        SampleFall(0.f);
        for(auto& Pair:FallSamples)
        {
            auto& S=Pair.Value;
            const double Height=S.Last.GetLocation().Z-GetActorLocation().Z;
            const double Free=FMath::SmoothStep(8.,65.,Height);
            const FVector BaseDrift=Carry*(.32+.68*Free);
            const FVector Swing=HasHistory?(S.Linear-BaseDrift).GetClampedToMaxSize(155.):FVector::ZeroVector;
            S.Linear=BaseDrift+Swing*.68-FVector(0,0,86.*Free);
            S.Angular=S.Angular.GetClampedToMaxSize(6.5);
            // Unlock the knees without propelling the body along the shot.
            if(Pair.Key=="calf_l" || Pair.Key=="calf_r")
                S.Linear-=GetActorForwardVector()*85.;
        }
        ReleaseFall();
        // Immediate critical falls replace flinch velocities at handoff.
        // Carry a bounded contact impulse into the newly dynamic body.
        if(Profile && Body->IsSimulatingPhysics(Hit.BoneName))
            Body->AddImpulseAtLocation(Ray*FMath::Min(380.,Profile->Impulse*Region.Kick*Contact*(Armor?.19:.38)),Hit.ImpactPoint,Hit.BoneName);
        SinceImpact=0;
        return Label;
    }
    const bool Running=(RunSpeed>0 || (bExternalOrders && Moving) || (Motion.Time>=0 && Motion.EntrySpeed>0)) &&
        Travel.Size2D()>110. && !Stance.Knee && !Stance.Grounded;
    const FVector Velocity=Running?MeshFrame.InverseTransformVectorNoScale(Travel):FVector(LateralSpeed,RunSpeed,0);
    const bool Loaded=Leg && PlantedSide==(Left?1:-1);
    const float Remaining=Left?Function.LeftLeg:Function.RightLeg;
    // Guards catch a nonlethal leg hit on the knee. A range trip hands
    // off permanently to Chaos and cannot transition into an injured gait.
    const bool Trip=!bExternalOrders && Running && Leg && (Remaining<.5f || (Loaded && Remaining<Function.StepBelow && Travel.Size2D()>180.));
    const double Side=(Arm || Leg)?(Left?1.:-1.):(Local.X>=0?1.:-1.);
    if(Motion.Time<0) Motion.Sway=FImpactSway();
    if(bExternalOrders && SinceImpact>.34f && !Motion.Drop) Motion.Sway.CatchStep=FVector::ZeroVector;
    Motion.Sway.Add(Incoming,Local,Velocity,Side,Damage*(Armor?.74:1.)*CombatLab::Gain(GetWorld(),CombatLab::Flinch),
        Arm,Leg,Belly,Head,Stance.Knee || Stance.Grounded,bExternalOrders);
    // Score torso contacts independently of limb hits and missed rounds.
    // Keep the original animation clock so another round never delays a fall.
    const bool Torso=Chest || Belly;
    const bool Chain=Torso && TorsoGap<=.34f;
    if(Torso)
    {
        if(!Chain){BurstLoad=0;TorsoHits=0;}
        ++TorsoHits;
        TorsoGap=0;
        BurstLoad+=Damage*(Belly?.78f:1.f)*(Armor?.46f:1.f);
    }
    const bool Repeat=Motion.Time>=0 && (SinceImpact<=.34f || Motion.Drop);
    if(Repeat && !bExternalOrders)
    {
        const FVector Dir=Incoming.GetSafeNormal();
        const double Scale=FMath::Clamp(double(Damage)*(Armor && Torso?.52:1.),.15,1.7);
        const double Twist=FMath::Clamp(Local.X/16.,-1.,1.);
        Motion.Sway.Flinch.Kick(FVector(-Dir.Y*330.,Dir.X*255.+Side*75.,-Twist*250.)*Scale,510.);
    }
    const bool Overwhelmed=Chain && BurstLoad>=1.85f && (Auto || ForceDrop || Motion.Drop);
    if(Overwhelmed)
    {
        const float DelayToFall=BurstLoad>=3.45f?.045f:BurstLoad>=2.65f?.095f:.23f;
        CollapseIn=CollapseIn<0?DelayToFall:FMath::Min(CollapseIn,DelayToFall);
        Motion.Sway.SagSpeed=FMath::Max(Motion.Sway.SagSpeed,90.);
        CatchDemand=10;
        for(auto& Hand:Brace) Hand.Released=true;
        if(Motion.Time>=0) Motion.Drop=true;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("BurstCheck")))
        UE_LOG(LogTemp,Display,TEXT("Burst hit %s contacts=%d load=%.2f countdown=%.3f jolt=%.1f"),Label,TorsoHits,BurstLoad,CollapseIn,Motion.Sway.Flinch.Speed.Size());
    if(Motion.Critical!=ERangeCritical::None)
    {
        SinceImpact=0;
        return Label;
    }
    StableTravel=0;
    WeightTransfer=0;
    BuckleDrift=FVector::ZeroVector;
    Stance.GiveWay=0;
    InterruptRise();
    const bool FromKnee=Stance.Knee && (Stance.Lower>.1f || Stance.DragWeight>0);
    // Delay a forced recovery kneel until the runner has braked.
    if(Leg && !Stance.Grounded && !(Running && (ForceDrop || Trip))) LegImpact(Left);
    if(Part==P::Pelvis && !Stance.Grounded) LegImpact(Local.X>=0);
    if(LostSupport && !Stance.Grounded && !ForceDrop)
    {
        if(FromKnee)
        {
            const double Height=Body->GetSocketLocation("pelvis").Z-GetActorLocation().Z;
            const double Gravity=FMath::Max(100.,-double(GetWorld()->GetGravityZ()));
            Stance.LandingTime=FMath::Clamp(FMath::Sqrt(2.*FMath::Max(1.,Height-11.)/Gravity)+.075,.32,.51);
            const FVector Course=(CrawlGoal-GetActorLocation()).GetSafeNormal2D();
            Stance.FallCarry=Course*(Stance.DragWeight*70.)-GetActorForwardVector()*25.;
        }
        Stance.Grounded=true;
        Stance.Settle=1.4f;
        Stance.Age=0;
        Stance.RiseTime=-1;
        Stance.RiseEffort=0;
    }
    const float ArmPause=1.18f+.86f*Function.ArmStrain()+(OldHand!=Function.Hand?.49f:0.f);
    Delay=FMath::Max(Delay,Arm?ArmPause:Leg?Stance.Settle:1.7f);
    if(Arm) Ready=FMath::Min(Ready,OldHand!=Function.Hand?0.f:.42f*FMath::Max(0.f,1.f-Function.ArmStrain()));
    LastCenter=Body->GetSkeletalCenterOfMass();
    const bool Fatal=Overwhelmed || Special || ForceDrop || (Auto && (Load>=1.f || Trip ||
        (Running && Belly && Damage>=1.17f && !Armor && Travel.Size2D()>210.)));
    if(Motion.Time<0 || !Motion.Drop) CatchDemand=0;
    if(Fatal || Motion.Drop)
        CatchDemand=ForceDrop || Head?10.f:FMath::Max(CatchDemand,Load*Power);
    // A burst can interrupt recovery but cannot postpone a committed fall.
    if(Special)
    {
        SupportAge=-1;
        SupportHand=INDEX_NONE;
        CatchDemand=10;
        Engaged=false;
        if(!DroppedGun) Sidearm->SetVisibility(false);
        Muzzle->SetIntensity(0);
        for(auto& B:Brace) B=FRangeBrace();
    }
    if((!Special || Overwhelmed) && Motion.Time>=0 && (Motion.Drop || SinceImpact<.34f))
    {
        if(SupportAge>=0)
        {
            CatchDemand=10;
            SinceImpact=0;
            return Label;
        }
        if(Special)
        {
            Motion.Critical=Zone;
            Motion.GuardSide=Function.LeftArm>=Function.MinimumGrip?1:Function.RightArm>=Function.MinimumGrip?-1:0;
        }
        Motion.Drop|=Fatal;
        if(Motion.Drop) Motion.Deadline=FMath::Min(Motion.Deadline,Motion.Time+(Head?.09f:.57f));
        SinceImpact=0;
        return Label;
    }
    // Preserve the velocity of the last stride, including a preceding stumble.
    if(Motion.Time<0) StaggerVelocity=MeshFrame.TransformVectorNoScale(Velocity);
    Motion.EntrySpeed=Running?float(Travel.Size2D()):0.f;
    Motion.LoadedLeg=Loaded;
    RunHeading=Running?Travel.GetSafeNormal2D():FVector::ZeroVector;
    CarryBlocked=false;
    CatchSteps=0;
    ImpactFrame=MeshFrame.GetRotation();
    ImpactHeading=Incoming.GetSafeNormal2D();
    TravelDistance=TravelYaw=0;
    FallSamples.Reset();
    Motion.Time=0;
    Motion.Zone=Region.Zone;
    Motion.Side=(Arm||Leg)?(Left?1:-1):(Local.X>=0?1:-1);
    Motion.CatchOffset=FVector::ZeroVector;
    Motion.Twist=FMath::FRandRange(.84f,1.16f);
    Motion.Strength=FMath::Clamp(Damage,.18f,1.5f);
    Motion.Bone=Hit.BoneName;
    Motion.LocalContact=Body->GetSocketTransform(Hit.BoneName).InverseTransformPosition(Hit.ImpactPoint);
    Motion.Drop=Fatal;
    Motion.Critical=Special?Zone:ERangeCritical::None;
    Motion.GuardSide=Special?(Function.LeftArm>=Function.MinimumGrip?1:Function.RightArm>=Function.MinimumGrip?-1:0):0;
    Motion.Deadline=Running?(Head?.32f:Leg?(Loaded?.46f:.65f):Belly?.73f:.85f):(Head?.43f:Leg?.79f:Belly?1.48f:1.24f)*FMath::FRandRange(.94f,1.06f);
    SinceImpact=0;
    if(Special) Motion.Deadline=Heart?1.5f:.66f;
    if(FParse::Param(FCommandLine::Get(),TEXT("RangeCheck")))
        UE_LOG(LogTemp,Display,TEXT("Pose %s z=%.1f side=%.0f leftX=%.1f drop=%d"),Label,Local.Z,Motion.Side,Body->GetSocketTransform("hand_l",RTS_Component).GetLocation().X,Fatal);
    return Label;
}

void ARangeDummy::Tick(float Delta)
{
    Super::Tick(Delta);
    if(FParse::Param(FCommandLine::Get(),TEXT("ContactCheck")))
    {
        const bool Low=Stance.Grounded;
        const FVector L=Body->GetSocketLocation(Low?"hand_l":"foot_l");
        const FVector R=Body->GetSocketLocation(Low?"hand_r":"foot_r");
        const FVector Root=GetActorLocation();
        UE_LOG(LogTemp,Display,TEXT("Contact %s %d %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f"),
            *GetName(),int(Low),Root.X,Root.Y,GetActorRotation().Yaw,L.X,L.Y,L.Z,R.X,R.Y,R.Z,Stance.Cycle,Stance.Roll,LateralSpeed);
    }
    if(Reaction->State==ECombatReaction::Collapsed)
    {
        if(FallAge>=0 && FallAge<(Motion.Critical==ERangeCritical::Neck?5.f:.85f))
        {
            BlendFall(Delta);
            if(Motion.Critical==ERangeCritical::Neck) HoldNeck(Delta);
        }
        // Once the fall handoff is complete, Chaos owns the corpse.
        // Keep the mesh and its collision live but stop AI and animation work.
        if(Dead && FallAge>=.85f)
        {
            Body->bPauseAnims=true;
            ScheduleRestCheck();
            SetActorTickEnabled(false);
        }
        return;
    }
    TorsoGap+=Delta;
    Injuries.Advance(Delta);
    Catching=false;
    // Track active bodies before an unexpected collapse, including a
    // planted sidestep, a prone pull, or a change of grip.
    if(Motion.Time>=0 || RunSpeed>1 || FMath::Abs(LateralSpeed)>1 || Stance.Grounded ||
        Moving || Transfer>=0 || FMath::Abs(TurnRate)>1)
        SampleFall(Delta);
    else if(FallSamples.Num()) FallSamples.Reset();
    if(Motion.Drop && Motion.Time>=0)
    {
        if(CollapseIn>=0 && (CollapseIn-=Delta)<=0)
        {
            ReleaseFall();
            return;
        }
        if(Motion.Time>=Motion.Deadline)
        {
            if(SupportAge>=0 || TrySupport()) AdvanceSupport(Delta);
            else ReleaseFall();
            return;
        }
    }
    SinceImpact+=Delta;
    if(!bExternalOrders && Bay!=2 && !DeadLeg() && (!DroppedGun || Stance.Grounded)) UpdateThreat(Delta);
    CheckFooting(Delta);
    AdvanceStance(Delta);
    if(!bExternalOrders)
    {
        if(DeadLeg() || (DroppedGun && !Stance.Grounded)) RunAway(Delta);
        else if(Bay==2) Shuttle(Delta);
        else if((Bay>=6 && Bay<=8) || Stance.Grounded) RunToCover(Delta);
    }
    const bool Drag=DeadLeg() && Moving && !Motion.Drop;
    Stance.DragWeight=FMath::FInterpConstantTo(Stance.DragWeight,Drag?1.f:0.f,Delta,2.25f);
    if(Stance.DragWeight==0) Stance.DragPhase=0;
    UpdateGrip(Delta);
    if(!bExternalOrders) UpdateReturnFire(Delta);
    if((Motion.Time>=0 && Motion.Time<.31f) || Stance.Age<.31f) UpdateBalance(Delta);
    if(SinceImpact>1.1f) Load=FMath::Max(0.f,Load-Delta*.55f);
    if(Motion.Time<0 || Reaction->State==ECombatReaction::Collapsed) return;
    if((DroppedGun || (NeedCover && Bay>=6 && Bay<=8)) && (Moving || Hiding || Relocate>0) && !Motion.Drop && !Stance.Grounded)
        StaggerVelocity=RunVelocity;
    else AdvanceStagger(Delta);
    Motion.Sway.Advance(Delta);
    Motion.Time+=Delta;
    if(Motion.Drop && Motion.Critical==ERangeCritical::None && CollapseIn<0) PrepareBrace(Delta);
    else if(Motion.EntrySpeed>0 && Motion.Zone==ERangeZone::Leg && !Stance.Grounded &&
        Motion.Time>=.82f && Motion.Time-Delta<.82f &&
        (Motion.Side>0?Function.LeftLeg:Function.RightLeg)<Function.KneelBelow)
        LegImpact(Motion.Side>0);
    if(Motion.Time>=.78f && Motion.Time-Delta<.78f && FParse::Param(FCommandLine::Get(),TEXT("RangeCheck")))
    {
        const float HandSide=Motion.Zone==ERangeZone::Arm?-Motion.Side:Motion.Zone==ERangeZone::Leg?Motion.Side:Motion.Zone==ERangeZone::Belly?-1.f:1.f;
        const FVector Hand=Body->GetSocketLocation(HandSide>0?"hand_l":"hand_r");
        const FVector Contact=Body->GetSocketTransform(Motion.Bone).TransformPosition(Motion.LocalContact);
        UE_LOG(LogTemp,Display,TEXT("Reach distance %.2f cm, pelvis %.1f"),FVector::Distance(Hand,Contact),Body->GetSocketLocation("pelvis").Z);
    }
    if(!Motion.Drop && Motion.Time>=1.85f && SinceImpact>=1.65f) Motion.Time=-1;
}




























