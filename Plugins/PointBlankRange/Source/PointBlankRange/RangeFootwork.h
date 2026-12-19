#pragma once

// Ground contacts are stored in world space. Only a swinging foot may move
// its anchor. The animation thread consumes the copied mesh frame.
struct FRangeFeet
{
    FTransform Frame=FTransform::Identity;
    FVector Foot[2]={}, Start, Goal;
    double Heading[2]={}, StartYaw=0, GoalYaw=0;
    FQuat Sole[2]={FQuat::Identity,FQuat::Identity};
    int Swing=-1, Next=0;
    double Phase=0, Duration=.2, Rise=0, Weight=0, Load=0, Advance=0;
    bool Active=false, Calibrated=false;
    double Support=1, Limp=0, Favor=0, Sink=0;

    FVector AtRest(int I,double Yaw) const
    {
        return FRotator(0,Yaw,0).RotateVector(FVector(I?-16:16,I?-5:5,8.3));
    }

    void Update(ARangeDummy& D,double Dt)
    {
        Frame=D.Body->GetComponentTransform();
        const bool Walking=D.Motion.Time<0 && !D.Stance.Knee && !D.Stance.Grounded && D.RunSpeed>1;
        const double Ease=1.-FMath::Exp(-Dt*10.);
        Limp+=((Walking?D.Function.Limp():0.)-Limp)*Ease;
        Favor+=((Walking?D.Function.Favor():0.)-Favor)*Ease;
        // Load is positive while standing on the left foot. Flex the weak
        // knee during its short contact and shift back to the sound side.
        Sink+=(FMath::Max(0.,-Load*Favor)-Sink)*(1.-FMath::Exp(-Dt*21.));
        Support=D.Motion.Drop?1.-.86*FMath::SmoothStep(.72,1.,double(D.Motion.Time/D.Motion.Deadline)):1.;
        if(D.Motion.EntrySpeed>0 && !D.Motion.Drop && D.Motion.Time>1.25f)
            Support*=1.-FMath::SmoothStep(1.25,1.73,double(D.Motion.Time));
        if(D.SupportAge>=0) Support=FMath::Lerp(Support,1.,FMath::SmoothStep(0.,.32,double(D.SupportAge)));
        if(D.SupportAge>=0 && D.CanRise)
            Support*=1.-FMath::SmoothStep(.84,1.,double(D.SupportAge/D.SupportDuration));
        const FVector Here=Frame.GetLocation();
        const double Yaw=Frame.Rotator().Yaw;
        const bool Eligible=D.Catching || (D.NeedCover && !D.Motion.Drop && !D.Stance.Grounded &&
            !D.Stance.Knee && D.Stance.Stable() && (D.SinceImpact>1.76f || D.Moving || D.Hiding || D.Relocate>0));
        // Blend from the actual stride to the catch step instead of
        // resetting both ankles to idle on the frame of impact.
        if(!D.Catching && Active && D.Motion.Time>=0 && D.Motion.Time<.18f && !D.Stance.Grounded && !D.Stance.Knee)
        {
            Weight=FMath::Min(Weight,1.-D.Motion.Time/.18);
            return;
        }
        if(!Eligible && Active && D.Stance.GiveWay>0 && D.Stance.Age<.27f)
        {
            // Keep the failing foot planted while the opposite foot catches up.
            Support=1.-FMath::SmoothStep(.04,.27,double(D.Stance.Age));
            const int FreeFoot=D.Stance.Side>0?1:0;
            const double Alpha=FMath::SmoothStep(0.,.20,double(D.Stance.Age));
            Foot[FreeFoot]=FMath::Lerp(Foot[FreeFoot],Here+AtRest(FreeFoot,Yaw),Alpha);
            Swing=-1;
            return;
        }
        if(!Eligible)
        {
            Active=false;
            Swing=-1;
            Weight=Load=0;
            return;
        }
        if(!Active)
        {
            for(int I=0;I<2;++I)
            {
                Foot[I]=Here+AtRest(I,Yaw);
                Heading[I]=Yaw;
            }
            Active=true;
        }
        Weight=FMath::Min(1.,Weight+Dt*6.);
        const bool Side=D.Relocate>0 && D.Relocate<1 && !D.Moving;
        const bool Running=D.RunSpeed>1;
        const double Spin=FMath::Clamp(double(D.TurnRate),-285.,285.);
        if(Swing<0)
        {
            Advance=0;
            int Pick=Next;
            FVector Landing=Here;
            double Angle=Yaw;
            if(D.Catching)
            {
                const FVector Drift=D.StaggerVelocity;
                const double L=FVector::Dist2D(Foot[0],Here+AtRest(0,Yaw));
                const double R=FVector::Dist2D(Foot[1],Here+AtRest(1,Yaw));
                const bool Braked=D.Motion.EntrySpeed>0 && Drift.Size2D()<46. && D.SupportAge<0;
                if((Braked && FMath::Max(L,R)<29.) || (FMath::Max(L,R)<6 && Drift.Size2D()<29.))
                {
                    Load=FMath::FInterpTo(Load,0.,Dt,9.);
                    return;
                }
                const double Across=Frame.InverseTransformVectorNoScale(Drift).X;
                if(FMath::Abs(L-R)>6) Pick=L>R?0:1;
                else if(FMath::Abs(Across)>25) Pick=Across>0?0:1;
                Duration=FMath::Clamp(.29-Drift.Size2D()*.00078,.155,.28);
                Rise=D.Motion.Zone==ERangeZone::Leg?6:10;
                if(Braked)
                {
                    Pick=L>R?0:1;
                    Duration=.19;
                    Rise=5.;
                }
                const bool Stride=D.Motion.EntrySpeed>0 && Drift.Size2D()>52.;
                if(Stride)
                {
                    Pick=Next;
                    Duration=FMath::Clamp(.238-Drift.Size2D()*.00025,.155,.22);
                    const bool Hurt=D.Motion.Zone==ERangeZone::Leg && ((Pick==0)==(D.Motion.Side>0));
                    Rise=Hurt?4.:14.;
                }
                const FVector Step=(Drift*Duration*1.28).GetClampedToMaxSize(Stride?65.:33.);
                if(D.PathClear(Here,Here+Step)) Landing+=Step;
            }
            else if(Side)
            {
                const FVector Line=D.PeekSpot-D.CrawlGoal;
                const int Pairs=FMath::CeilToInt(Line.Size2D()/32.);
                const double T=(D.Retreating?1.-D.Relocate:D.Relocate)*Pairs;
                const int Segment=FMath::Clamp(int(T),0,Pairs-1);
                const FVector Travel=D.Retreating?-Line:Line;
                const int Lead=Frame.InverseTransformVectorNoScale(Travel).X>0?0:1;
                Pick=FMath::Frac(T)<.5?Lead:1-Lead;
                Landing=(D.Retreating?D.PeekSpot:D.CrawlGoal)+Travel*(double(Segment+1)/Pairs);
                const double PairTime=D.SidestepTime();
                Duration=FMath::Max(.12,(.5-FMath::Fmod(T,.5))*PairTime);
                if(FVector::Dist2D(Foot[Pick],Landing+AtRest(Pick,Angle))<1.) return;
                Rise=7;
            }
            else if(Running)
            {
                // Let the injured foot swing longer so the stronger leg
                // carries the body for most of the stride.
                const double WeakSwing=(Pick?1.:-1.)*Favor;
                Duration=.183+.093*Limp+.094*WeakSwing;
                const FVector To=(D.HasBend?D.BendPoint:D.CrawlGoal)-Here;
                const double Reach=FMath::Min(To.Size2D(),FMath::Max(24.-15.*Limp,D.RunSpeed*Duration*(1.48-.23*Limp-.18*WeakSwing)));
                Landing=Here+To.GetSafeNormal2D()*Reach;
                Angle=To.Rotation().Yaw-90.;
                Rise=FMath::Max(3.,14.-7.*Limp-5.*WeakSwing);
            }
            else
            {
                const double L=FVector::Dist2D(Foot[0],Here+AtRest(0,Yaw));
                const double R=FVector::Dist2D(Foot[1],Here+AtRest(1,Yaw));
                if(FMath::Abs(Spin)<24 && FMath::Max(L,R)<5.)
                {
                    Load=FMath::FInterpTo(Load,0.,Dt,12.);
                    return;
                }
                if(FMath::Abs(Spin)<24 || FMath::Abs(L-R)>8) Pick=L>R?0:1;
                Angle=Yaw+Spin*.15;
                Duration=.15;
                Rise=6;
            }
            Swing=Pick;
            Next=1-Swing;
            Start=Foot[Swing];
            StartYaw=Heading[Swing];
            GoalYaw=Angle;
            Goal=Landing+AtRest(Pick,Angle);
            Phase=0;
        }
        Phase=FMath::Min(1.,Phase+Dt/Duration);
        const double T=FMath::SmoothStep(.01,.99,Phase);
        const double Lift=FMath::Square(FMath::Sin(PI*T));
        Foot[Swing]=FMath::Lerp(Start,Goal,T)+FVector(0,0,Rise*Lift);
        Heading[Swing]=StartYaw+FMath::FindDeltaAngleDegrees(StartYaw,GoalYaw)*T;
        Load=FMath::FInterpTo(Load,(Swing?1.:-1.)*FMath::Sin(PI*Phase),Dt,24.);
        Advance=Lift;
        if(Phase>=1.-1.e-5) Swing=-1;
    }

    template<class RigType>
    void Solve(RigType& Rig)
    {
        const auto Hip=Rig.Bone("pelvis");
        const auto L=Rig.Bone("foot_l"), R=Rig.Bone("foot_r");
        if(!Hip.IsValid() || !L.IsValid() || !R.IsValid()) return;
        if(!Calibrated)
        {
            Sole[0]=Rig.World(L).GetRotation();
            Sole[1]=Rig.World(R).GetRotation();
            Calibrated=true;
        }
        if(!Active) return;
        const double Alpha=FMath::SmoothStep(0.,1.,Weight)*Support;
        const FVector Local[]={Frame.InverseTransformPosition(Foot[0]),Frame.InverseTransformPosition(Foot[1])};
        const FVector Mid=(Local[0]+Local[1])*.5;
        FVector Shift(FMath::Clamp(Mid.X*.46,-8.,8.)+Load*4.,FMath::Clamp(Mid.Y*.3,-5.,5.),-3.+Advance*1.8);
        Shift.X+=Favor*4.5+Load*Limp*1.5;
        Shift.Z-=Limp*2.;
        // Add the buckle after reach correction so long steps cannot mask it.
        // Lower the pelvis just enough for both legs to reach their contacts.
        for(int I=0;I<2;++I)
        {
            const auto End=I?R:L;
            const auto Shin=Rig.P.GetParentBoneIndex(End),Thigh=Rig.P.GetParentBoneIndex(Shin);
            const FVector A=Rig.At(Thigh),B=Rig.At(Shin);
            const double Length=(A-B).Size()+(B-Rig.At(End)).Size()-.65;
            const double Height=FMath::Sqrt(FMath::Max(0.,Length*Length-FVector::DistSquared2D(A+Shift,Local[I])));
            Shift.Z=FMath::Min(Shift.Z,Height+Local[I].Z-A.Z);
        }
        Shift.Z=FMath::Max(-15.,Shift.Z)-Sink*9.;
        Rig.P[Hip].AddToTranslation(Rig.World(Rig.P.GetParentBoneIndex(Hip)).InverseTransformVectorNoScale(Shift*Alpha));
        for(int I=0;I<2;++I)
        {
            const auto End=I?R:L;
            const double Twist=FMath::FindDeltaAngleDegrees(Frame.Rotator().Yaw,Heading[I]);
            const FQuat Rot=FRotator(0,Twist,0).Quaternion();
            Rig.Reach(End,Local[I],FRotator(0,Twist*.46,0).RotateVector(FVector(I?-.15:.15,1,0)),Alpha,true);
            const double Drag=FMath::Max(0.,(I?1.:-1.)*Favor);
            const double Toe=I==Swing?-12.*FMath::Sin(Phase*2*PI)*(1.-Drag*.75)-6.*Drag*Advance:0.;
            const FQuat Target=Rot*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Toe))*Sole[I];
            Rig.Orient(End,FQuat::Slerp(Rig.World(End).GetRotation(),Target,Alpha));
        }
    }
};












