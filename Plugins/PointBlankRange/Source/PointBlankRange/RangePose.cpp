#include "PointBlankRange.h"
#include "DockGuard.h"
#include "Algo/Find.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Components/SkeletalMeshComponent.h"
#include "RangeFootwork.h"
#include "RangePerformance.h"

// All coordinates below are Manny component space (+Y forward, +Z up).
namespace
{
using Index=FCompactPoseBoneIndex;

// Sample only on the game thread for clip selection. Evaluation consumes the
// proxy copy and layers the existing weapon, injury and balance poses over it.
struct FNightGait
{
    UAnimSequence* Clips[16]={};
    double Weights[16]={};
    double Phase=0;
    FVector TravelAxis=FVector::ZeroVector;
    double Shorten=0;
    bool Enabled=false;

    void Update(const ADockGuard* Guard,double Dt)
    {
        Enabled=Guard && Guard->NightCycles.Num()==16;
        if (!Enabled) return;
        const FVector Local=Guard->GetActorRotation().UnrotateVector(-Guard->RunVelocity);
        const double Speed=Local.Size2D();
        const double Octant=FMath::Fmod(8.+FMath::Atan2(Local.Y,Local.X)*(4./PI),8.);
        const int First=FMath::FloorToInt(Octant);
        const double Fraction=Octant-First;
        const double Running=FMath::SmoothStep(185.,265.,Speed);
        const double Amount=FMath::SmoothStep(0.,105.,Speed);
        const double Response=1.-FMath::Exp(-Dt*21.);
        // Adjacent angles share a clock. A diagonal never slows either clip
        // to the velocity of a single axis or erases the forward component.
        // Use a brisk cadence and shorten the long running stride separately.
        // The unscaled clip overshoots ground travel during weight bearing.
        if (Speed>1) TravelAxis=Guard->Body->GetComponentTransform().InverseTransformVectorNoScale(Guard->RunVelocity).GetSafeNormal2D();
        Shorten=FMath::Lerp(Shorten,.28*Running,Response);
        double CycleDistance=0;
        for (int I=0;I<16;++I)
        {
            Clips[I]=Guard->NightCycles[I];
            const int Sector=I%8;
            const double Direction=Sector==First?1.-Fraction:Sector==(First+1)%8?Fraction:0.;
            const double Target=Direction*(I<8?1.-Running:Running);
            CycleDistance+=Target*Clips[I]->GetPlayLength()*(I<8?155.:420.);
            Weights[I]=FMath::Lerp(Weights[I],Target*Amount,Response);
            if (Weights[I]<.001) Weights[I]=0;
        }
        Phase=FMath::Fmod(Phase+Dt*Speed/FMath::Max(1.,CycleDistance),1.);
#if !UE_BUILD_SHIPPING
        if (Guard->Post==1 && Speed>1 && FParse::Param(FCommandLine::Get(),TEXT("NightAwareness")))
            UE_LOG(LogTemp,Display,TEXT("NS01 gait speed=%.1f jog=%.2f sector=%.2f phase=%.3f rate=%.2f"),Speed,Running,Octant,Phase,
                Speed*Clips[First+(Running>.5?8:0)]->GetPlayLength()/FMath::Max(1.,CycleDistance));
#endif
    }

    void Apply(FPoseContext& Out) const
    {
        double Total=1.;
        for (double W:Weights) Total-=W;
        Total=FMath::Max(0.,Total);
        FCompactPose PreviousPose;
        FAnimationPoseData Data(Out);
        for (int I=0;I<16;++I)
        {
            if (Weights[I]<=0) continue;
            PreviousPose.CopyBonesFrom(Out.Pose);
            Clips[I]->GetAnimationPose(Data,FAnimExtractContext(Phase*Clips[I]->GetPlayLength()));
            Total+=Weights[I];
            for (auto Bone:Out.Pose.ForEachBoneIndex())
            {
                FTransform Mixed;
                Mixed.Blend(PreviousPose[Bone],Out.Pose[Bone],Weights[I]/Total);
                Out.Pose[Bone]=Mixed;
            }
        }
    }
};
struct FBodyPose
{
    FCompactPose& P;
    Index Bone(FName Name) const
    {
        const auto& B=P.GetBoneContainer();
        return B.MakeCompactPoseIndex(FMeshPoseBoneIndex(B.GetPoseBoneIndexForBoneName(Name)));
    }
    FTransform World(Index I) const
    {
        FTransform Out=FTransform::Identity;
        for(;I.IsValid();I=P.GetParentBoneIndex(I)) Out*=P[I];
        return Out;
    }
    FVector At(Index I) const {return World(I).GetTranslation();}
    void Orient(Index I,FQuat Q)
    {
        P[I].SetRotation((World(P.GetParentBoneIndex(I)).GetRotation().Inverse()*Q).GetNormalized());
    }
    void Bend(FName Name,FVector Axis,double Angle)
    {
        Index I=Bone(Name);
        if(I.IsValid()) Orient(I,FQuat(Axis,FMath::DegreesToRadians(Angle))*World(I).GetRotation());
    }
    // Analytic two-link solve. Preserve lengths and fade rotations in local space.
    void Reach(Index End,FVector Goal,FVector Pole,double Weight,bool Plant,bool Aiming=false)
    {
        if(!End.IsValid() || Weight<=0) return;
        const Index Mid=P.GetParentBoneIndex(End),Top=P.GetParentBoneIndex(Mid);
        const FVector A=At(Top),B=At(Mid),C=At(End);
        const double U=(B-A).Size(),V=(C-B).Size();
        if(U<1 || V<1) return;
        const FVector Dir=(Goal-A).GetSafeNormal();
        const double D=FMath::Clamp((Goal-A).Size(),FMath::Abs(U-V)+.2,U+V-.05);
        const double Along=(D*D+U*U-V*V)/(2*D);
        const FVector Axis=FVector::VectorPlaneProject(Pole,Dir).GetSafeNormal();
        const FVector Joint=A+Dir*Along+Axis*FMath::Sqrt(FMath::Max(0.,U*U-Along*Along));
        const FQuat OldTop=P[Top].GetRotation(),OldMid=P[Mid].GetRotation(),OldEnd=P[End].GetRotation();
        const FQuat Initial=World(End).GetRotation();
        Orient(Top,FQuat::FindBetweenNormals((B-A).GetSafeNormal(),(Joint-A).GetSafeNormal())*World(Top).GetRotation());
        Orient(Mid,FQuat::FindBetweenNormals((At(End)-At(Mid)).GetSafeNormal(),(A+Dir*D-Joint).GetSafeNormal())*World(Mid).GetRotation());
        if(Plant) Orient(End,Initial);
        else
        {
            const Index Finger=Bone(End==Bone("hand_l")?"middle_01_l":"middle_01_r");
            if(Finger.IsValid())
            {
                const FVector Across=Aiming?FVector::RightVector:FVector(-FMath::Sign(A.X),-.08,.17).GetSafeNormal();
                Orient(End,FQuat::FindBetweenNormals((At(Finger)-At(End)).GetSafeNormal(),Across)*World(End).GetRotation());
            }
        }
        P[Top].SetRotation(FQuat::Slerp(OldTop,P[Top].GetRotation(),Weight));
        P[Mid].SetRotation(FQuat::Slerp(OldMid,P[Mid].GetRotation(),Weight));
        P[End].SetRotation(FQuat::Slerp(OldEnd,P[End].GetRotation(),Weight));
    }

    static FVector StrongFoot(const FRangeStance& B)
    {
        const double Step=FMath::SmoothStep(.58,.98,double(B.DragPhase));
        return FVector(-B.Side*16.,14.+43.*(Step-B.DragProgress(B.DragPhase)),8.4+FMath::Sin(PI*Step)*10.);
    }
    void Support(const FRangeStance& B)
    {
        if(!B.Side) return;
        const Index Pelvis=Bone("pelvis"),L=Bone("foot_l"),R=Bone("foot_r");
        if(!Pelvis.IsValid() || !L.IsValid() || !R.IsValid()) return;
        const double Side=B.Side, Low=B.Lower;
        const Index Back=Side>0?L:R, Front=Side>0?R:L;
        const Index Knee=P.GetParentBoneIndex(Back), Hip=P.GetParentBoneIndex(Knee);
        const FVector Origin=At(Hip);
        const double Thigh=FVector::Dist(Origin,At(Knee));
        const double Shin=FVector::Dist(At(Knee),At(Back));
        FVector Trail=At(Back),Plant=At(Front);
        Trail+=(FVector(Side*9,-18,0)+B.Correction)*B.Step+FVector(0,0,8*B.Lift);
        // Place the knee above the pad and solve backwards for pelvis height and ankle.
        // The supporting foot takes a short step first, then holds through the descent.
        const double Lead=FMath::SmoothStep(0.,.52,Low);
        Plant=FMath::Lerp(Plant,FVector(-Side*17,14,Plant.Z),Lead);
        Plant.Z+=6*FMath::Sin(PI*Lead);
        const FVector ShinPole(Side*5,12,-FMath::Sqrt(FMath::Max(1.,Thigh*Thigh-169)));
        const FVector LowHip(Side*6,-29,6.5-ShinPole.Z);
        const FVector KneeGoal=LowHip+ShinPole;
        const FVector Heel=KneeGoal+FVector(0,-FMath::Sqrt(FMath::Max(1.,Shin*Shin-169)),13);
        Trail=FMath::Lerp(Trail,Heel,Low);
        Trail.Z+=9*FMath::Sin(PI*Low);
        FVector Shift=FMath::Lerp(FVector(B.Bias,-B.Dip*.42,-B.Dip),LowHip-Origin,Low);
        const double Drag=B.DragWeight;
        if(Drag>0.)
        {
            const double Phase=B.DragPhase;
            const double Step=FMath::SmoothStep(.58,.98,Phase);
            const double Lift=FMath::Sin(PI*Step);
            const double Pulse=FMath::Sin(2.*PI*(Phase-.18));
            const FVector Seat(-Side*11.,-5.,72.+Pulse*4.5+Lift*4.);
            Shift=FMath::Lerp(Shift,Seat-At(Pelvis),Drag);
            Plant=FMath::Lerp(Plant,StrongFoot(B),Drag);
            Trail=FMath::Lerp(Trail,FVector(Side*11.,-48.-Pulse*5.,15.5),Drag);
            Bend("spine_01",FVector::RightVector,-Side*Drag*(6.+Pulse*3.));
            Bend("spine_02",FVector::ForwardVector,-Drag*(5.+Pulse*5.));
            Bend("neck_01",FVector::ForwardVector,Drag*(3.+Pulse*3.));
            Bend("upperarm_l",FVector::ForwardVector,Side*Pulse*Drag*12.);
            Bend("upperarm_r",FVector::ForwardVector,-Side*Pulse*Drag*12.);
        }
        P[Pelvis].AddToTranslation(World(P.GetParentBoneIndex(Pelvis)).InverseTransformVectorNoScale(Shift));
        Reach(Front,Plant,FVector(-Side*.22,1,0),1,true);
        Reach(Back,Trail,FMath::Lerp(FVector(Side*.1,1,0),ShinPole.GetSafeNormal(),Low*(1.-Drag)),1,true);
        Bend(Side>0?"foot_l":"foot_r",FVector::ForwardVector,(-56.+20.*Drag)*Low);
        Bend("spine_01",FVector::RightVector,FMath::Lerp(double(B.Bias)*.8,-Side*5.,Low));
        Bend("spine_02",FVector::ForwardVector,-9*Low);
        Bend("neck_01",FVector::ForwardVector,7*Low);
        Bend("spine_01",FVector::ForwardVector,-B.RiseEffort*15.);
        Bend("spine_03",FVector::ForwardVector,-B.RiseEffort*10.);
        Bend("neck_01",FVector::ForwardVector,14.*B.RiseEffort);
        if(B.GiveWay>0)
        {
            const double T=B.Age;
            const double Fold=FMath::SmoothStep(0.,.19,T)*(1.-FMath::SmoothStep(.26,.91,T))*B.GiveWay;
            const double Catch=FMath::SmoothStep(.06,.29,T)*(1.-FMath::SmoothStep(.37,1.05,T))*B.GiveWay;
            Bend("spine_01",FVector::ForwardVector,-Fold*21.);
            Bend("spine_03",FVector::RightVector,Side*(14.*Fold-18.*Catch));
            Bend("neck_01",FVector::ForwardVector,Catch*12.);
            Bend("upperarm_l",FVector::RightVector,-Catch*39.);
            Bend("upperarm_r",FVector::RightVector,Catch*39.);
            Bend(Side>0?"upperarm_r":"upperarm_l",FVector::ForwardVector,Catch*32.);
        }
    }

    // Use the actual thigh and calf lengths. Bend the knee toward the floor
    // only as far as the contact plane allows, then open it to its own side.
    void TrailLegs(const FRangeStance& B,const FRangeFeet& Feet,double Lag,const FTransform* StartFeet)
    {
        const double A=B.FloorBlend, T=B.Roll;
        for(int S:{-1,1})
        {
            const Index Foot=Bone(S>0?"foot_l":"foot_r");
            if(!Foot.IsValid()) continue;
            const Index Knee=P.GetParentBoneIndex(Foot),Thigh=P.GetParentBoneIndex(Knee);
            const FVector Hip=At(Thigh);
            const double U=(Hip-At(Knee)).Size(), V=(At(Knee)-At(Foot)).Size();
            const FVector Down(0,0,-1);
            // A small resting bend, independent of the pulling arm. Resolve
            // vertical travel first so a low hip cannot fold a knee sideways.
            const double Height=FMath::Lerp(19.,6.5,T);
            const double Length=U+V-(S>0?.75:1.3);
            const double Horizontal=FMath::Sqrt(FMath::Max(1.,Length*Length-FMath::Square(Hip.Z-Height)));
            const double Relax=1.-FMath::Square(1.-T);
            const FVector Back=FVector(S*(5.+T*3.),-85.,0).GetSafeNormal();
            const FVector Trail=FRotator(0,Lag,0).RotateVector(Back)*FMath::Lerp(38.,Horizontal,Relax);
            FVector Target(Hip.X+Trail.X,Hip.Y+Trail.Y,Height);
            const int I=S>0?0:1;
            const bool Catch=StartFeet && B.LandingTime>0 && A<1.;
            const double Fold=Catch?FMath::SmoothStep(.06,.99,T):A;
            const FVector Start=Catch?Feet.Frame.InverseTransformPosition(StartFeet[I].GetLocation()):At(Foot);
            Target=FMath::Lerp(Start,Target,Fold);
            Target.Z=FMath::Max(Target.Z,6.5+10.*FMath::Sin(PI*Fold));
            const FVector Dir=(Target-Hip).GetSafeNormal();
            const double D=FMath::Clamp((Target-Hip).Size(),1.,U+V-.06);
            const double Along=(U*U-V*V+D*D)/(2.*D);
            const double H=FMath::Sqrt(FMath::Max(.001,U*U-Along*Along));
            const FVector Normal=FVector::VectorPlaneProject(Down,Dir).GetSafeNormal();
            const FVector Out=FVector::CrossProduct(Dir,Down).GetSafeNormal()*double(S);
            const double Depth=FMath::Clamp((Hip.Z+Along*Dir.Z-6.)/FMath::Max(.01,-Normal.Z*H),-.55,1.);
            const FVector Pole=Normal*Depth+Out*FMath::Sqrt(1.-Depth*Depth);
            const double AimKnee=Catch?(B.Side==S?1.:FMath::SmoothStep(.27,.67,Fold)):FMath::SmoothStep(.18,.75,A);
            Reach(Foot,Target,FMath::Lerp(FVector(S*.22,1,0),Pole,AimKnee),Catch?1.:A,true);
            const FQuat Relaxed=FRotator(0,Lag-S*12.*T,0).Quaternion()*
                FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-63.-84.*T))*Feet.Sole[S>0?0:1];
            const FQuat Old=Catch?Feet.Frame.GetRotation().Inverse()*StartFeet[I].GetRotation():World(Foot).GetRotation();
            Orient(Foot,FQuat::Slerp(Old,Relaxed,Fold));
        }
    }

    void PullOnElbow(const FRangeStance& B,int I)
    {
        const double W=B.PalmWeight[I];
        if(W<.001) return;
        const double S=I?-1.:1.;
        const Index Elbow=Bone(I?"lowerarm_r":"lowerarm_l"), Hand=Bone(I?"hand_r":"hand_l");
        if(!Elbow.IsValid() || !Hand.IsValid()) return;
        // The clavicle and upper arm place the elbow. The forearm then
        // swings about that contact without changing either bone length.
        const FQuat Wrist=World(Hand).GetRotation();
        Reach(Elbow,B.ElbowGoal[I],FVector(S,-.22,.72),W,true);
        const FVector Axis=(At(Hand)-At(Elbow)).GetSafeNormal();
        const FVector Desired=(B.PalmGoal[I]-At(Elbow)).GetSafeNormal();
        const FQuat Turn=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(Axis,Desired),W);
        Orient(Elbow,Turn*World(Elbow).GetRotation());
        Orient(Hand,Wrist);
    }

    void CloseGrip(int S,Index Wrist,double Close)
    {
        if(!Wrist.IsValid()) return;
        // Curl around the grip, leaving the trigger finger straighter.
        const Index First=Bone(S>0?"index_01_l":"index_01_r");
        const Index Last=Bone(S>0?"pinky_01_l":"pinky_01_r");
        if(!First.IsValid() || !Last.IsValid()) return;
        const FVector Row=(At(First)-At(Last)).GetSafeNormal();
        if(Row.IsNearlyZero()) return;
        const FQuat Align=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(Row,FVector::UpVector),Close);
        Orient(Wrist,Align*World(Wrist).GetRotation());
        const FVector Axis=Align.RotateVector(Row)*double(S);
        auto Curl=[&](FName A,FName B,FName C,double Amount)
        {
            Bend(A,Axis,33.*Amount);
            Bend(B,Axis,53.*Amount);
            Bend(C,Axis,25.*Amount);
        };
        if(S>0)
        {
            Curl("index_01_l","index_02_l","index_03_l",Close*.38);
            Curl("middle_01_l","middle_02_l","middle_03_l",Close);
            Curl("ring_01_l","ring_02_l","ring_03_l",Close);
            Curl("pinky_01_l","pinky_02_l","pinky_03_l",Close);
        }
        else
        {
            Curl("index_01_r","index_02_r","index_03_r",Close*.38);
            Curl("middle_01_r","middle_02_r","middle_03_r",Close);
            Curl("ring_01_r","ring_02_r","ring_03_r",Close);
            Curl("pinky_01_r","pinky_02_r","pinky_03_r",Close);
        }
    }

    void Prone(const FRangeStance& B,const FRangeFunction& F)
    {
        const Index Pelvis=Bone("pelvis");
        if(!Pelvis.IsValid()) return;
        const double T=B.Roll, Up=B.Peek;
        const double Side=B.Side>0?1.:-1.;
        const double Turn=FMath::Sin(T*PI);
        const bool Both=F.LeftArm>=F.MinimumGrip && F.RightArm>=F.MinimumGrip;
        const double Wave=FMath::Sin(PI*B.PullDistance(B.Cycle,Both));
        const double Effort=B.StrokeWeight*Wave*Wave;
        const double Rock=Both?-B.StrokeWeight*Wave:Effort*(F.LeftArm>=F.MinimumGrip?1.:-1.);
        const double Lead=FMath::Clamp(double(B.GroundYawRate)/83.,-1.,1.);
        const double Drag=-Lead*9.+Rock*1.5;
        const double Settle=FMath::Sin(PI*FMath::SmoothStep(.52,1.,T));
        const FVector Center(Side*Turn*5+Rock*4.+Lead*3.,-9.*(1.-T)-Effort*2.5,
            11.+(1.-T)*37.+Effort*1.8-Settle*3.-B.LandingLoad*3.);
        P[Pelvis].AddToTranslation(World(P.GetParentBoneIndex(Pelvis)).InverseTransformVectorNoScale(Center-At(Pelvis)));
        // Turn the torso onto its side before bringing the sternum down.
        Bend("pelvis",FVector::ForwardVector,-29.-62.*T);
        Bend("pelvis",FVector::RightVector,Side*Turn*23+Rock*3);
        Bend("pelvis",FVector::UpVector,Drag);
        Bend("spine_01",FVector::ForwardVector,6+Up*25+Effort*7-B.LandingLoad*9);
        Bend("spine_02",FVector::UpVector,-Drag*.85+Lead*7.);
        Bend("spine_02",FVector::ForwardVector,3+Up*15);
        Bend("spine_03",FVector::ForwardVector,3+Up*9);
        Bend("spine_03",FVector::UpVector,-Rock*8.+Lead*5.);
        Bend("neck_01",FVector::UpVector,Lead*6.);
        Bend("neck_01",FVector::ForwardVector,30*T-10*Up+B.LandingLoad*6);
        Bend("head",FVector::ForwardVector,33*T-21*Up);
        for(int S:{-1,1})
        {
            const bool Left=S>0;
            const Index Palm=Bone(Left?"hand_l":"hand_r");
            const bool Usable=(Left?F.LeftArm:F.RightArm)>=F.MinimumGrip;
            FVector Hand(S*(Usable?27:32)+Side*Turn*6,Usable?49.+T*29.-Up*19:31.,5.+(1.-T)*25.);
            if(!Usable) Hand=FVector(S*32.,-9.,6.+(1.-T)*23.);
            if(Usable && B.PalmWeight[Left?0:1]>0)
                Hand=FMath::Lerp(Hand,B.PalmGoal[Left?0:1],double(B.PalmWeight[Left?0:1]));
            Reach(Palm,Hand,FVector(S,-.55,.12),1,false,true);
        }
    }

    void React(const FRangeMotion& M,const FRangeFunction& Status,bool Kneeling,double Fight)
    {
        const auto Pelvis=Bone("pelvis"),L=Bone("foot_l"),R=Bone("foot_r");
        if(!Pelvis.IsValid() || !L.IsValid() || !R.IsValid()) return;
        const double T=M.Time,S=M.Side;
        FRangePerformance Take(M);
        // Let the support side absorb the hit without pulling a live gun
        // into the wound. Preserve the impulse and trailing wrist motion.
        Take.Weight*=1.-.65*Fight;
        const double W=Take.Weight*(Kneeling?.55:1.);
        auto Ramp=[T](double A,double B){return FMath::SmoothStep(A,B,T);};
        const bool Leg=M.Zone==ERangeZone::Leg,Arm=M.Zone==ERangeZone::Arm,
            Belly=M.Zone==ERangeZone::Belly,Head=M.Zone==ERangeZone::Head;
        const double End=M.Drop?1.:1.-Ramp(1.02,1.85);
        const auto& Momentum=M.Sway;
        const double Fade=M.Drop?1.:1.-Ramp(1.52,1.85);
        const FVector Counter=Momentum.Balance.Offset*Fade;
        const FVector Torso=(Momentum.Trunk.Offset+Momentum.Flinch.Offset)*Fade+Counter;
        const FVector Hip=Momentum.Hips.Offset*Fade+FVector(Counter.Y*.39,Counter.X*.25,0);
        const FVector Lag=(Momentum.HeadLag.Offset-Momentum.Flinch.Offset*.58)*Fade;
        const FVector Arms=Momentum.ArmLag.Offset*Fade;
        const double Shock=Ramp(0,.075)*(1-Ramp(.09,.31))*M.Strength*.44;
        const double Guard=Ramp(.19,.73)*End*(1.-.58*Fight);
        // Release while the body is still accelerating down and across
        // the support foot, rather than easing to a stop in a squat.
        const double FallStart=M.Deadline*(Head?.23:.66);
        const double Sink=M.Drop?FMath::Square(FMath::Clamp((T-FallStart)/FMath::Max(.045,M.Deadline-FallStart),0.,1.)):0.;
        const bool Catch=Momentum.bGuardResponse && !M.Drop;
        const double Step=Catch ? Ramp(.045,.31)-Ramp(.54,1.02)
                                : Ramp(.085,.49)-(M.Drop?0.:Ramp(1.18,1.79));
        const double Lift=FMath::Sin(PI*Step);
        const double Stagger=Momentum.ReactionScale*(Arm?.53:1.);
        if(!Leg && !Kneeling)
        {
            FVector Left=At(L),Right=At(R);
            const double CatchSide=Catch?FMath::Sign(Momentum.CatchStep.X):S;
            FVector& Swing=(Left.X*CatchSide>Right.X*CatchSide)?Left:Right;
            if(Catch)
            {
                const double Room=Momentum.bAnchorFeet?.28:1.;
                Swing+=(Momentum.CatchStep*Step+FVector(0,0,7*Lift))*Room;
            }
            else Swing+=(FVector(S*6,-25*Stagger,0)+M.CatchOffset*.52+Momentum.Travel*19.)*Step+FVector(0,0,9*Lift);
            const double Depth=Guard*(Belly?12:Arm?4:8)+Sink*(Head?21:17)+Momentum.Sag+Lift*5+Hip.Size2D()*.42;
            FVector Shift(S*(Arm?-3:4)*Guard,-(11*Step+3*Shock)*Stagger,-Depth);
            if(Catch)
            {
                // Load the stepping leg after contact, then unwind while
                // the foot comes home. Compression carries through follow-ups.
                const double Load=Ramp(.12,.34)*(1.-Ramp(.47,.83));
                Shift=Hip+Momentum.CatchStep*(Load*(Momentum.bAnchorFeet?.12:.39));
                Shift.Z+=Momentum.Compression.Offset.Z-Depth;
            }
            else Shift+=Hip+Momentum.Travel*(Step*8.)+FVector(S*7,Head?-5:7,0)*Sink;
            Shift+=FVector(Take.V[5]*.39,0,-Take.V[6]*.67)*W;
            P[Pelvis].AddToTranslation(World(P.GetParentBoneIndex(Pelvis)).InverseTransformVectorNoScale(Shift));
            Reach(L,Left,FVector(.08,1,0),1,true);
            Reach(R,Right,FVector(-.08,1,0),1,true);
        }
        const double Flex=Torso.X+Shock*(Belly?-5:6)-Guard*(Belly?30:Leg?21:Arm?10:15)-Sink*(Head?6:18);
        for(FName Name:{FName("spine_01"),FName("spine_02"),FName("spine_03")})
        {
            Bend(Name,FVector::ForwardVector,(Flex*(1.-.32*W)+Take.V[0]*W*.82)/3);
            Bend(Name,FVector::RightVector,(Torso.Y+S*((Leg?-4:5)*Guard-4*Shock)+Take.V[1]*W*.89+S*Sink*14)/3);
            Bend(Name,FVector::UpVector,(Torso.Z+S*M.Twist*Guard*(Arm?15:7)*(1.-W)+Take.V[2]*W*.53)/3);
        }
        Bend("neck_01",FVector::ForwardVector,(Head?18:6)*Shock-10*Guard+Lag.X);
        Bend("neck_01",FVector::RightVector,Lag.Y);
        Bend("head",FVector::UpVector,Lag.Z);
        // Distal joints trail the ribcage, then swing past as it brakes.
        for(int Sign:{-1,1})
        {
            const bool Lhs=Sign>0;
            const double Loose=Arm && Sign==S?1.18:.8;
            if(Catch)
            {
                // The contacted shoulder yields first, then the free arm
                // swings wide to help balance while the firing hand stays up.
                const double Yield=Sign==S?1.:.38;
                Bend(Lhs?"clavicle_l":"clavicle_r",FVector::UpVector,
                    Yield*(Momentum.Flinch.Offset.Z+Arms.Z*.36));
                if(Sign!=Status.Hand)
                    Bend(Lhs?"upperarm_l":"upperarm_r",FVector::RightVector,
                        -Sign*FMath::Min(15.,Hip.Size2D()*1.15+FMath::Abs(Counter.Y)*.65)*(1.-Fight*.55));
            }
            Bend(Lhs?"upperarm_l":"upperarm_r",FVector::ForwardVector,Loose*(Arms.X+Sign*Arms.Z*.54));
            Bend(Lhs?"upperarm_l":"upperarm_r",FVector::RightVector,Loose*(Arms.Y-Counter.Y*.52-Sign*FMath::Abs(Arms.X)*.5));
            Bend(Lhs?"lowerarm_l":"lowerarm_r",FVector::ForwardVector,Loose*Arms.X*.42);
        }
        Bend("head",FVector::RightVector,-S*Shock*(Head?19:5));
        Bend("neck_01",FVector::ForwardVector,Take.V[3]*W*.75);
        Bend("head",FVector::RightVector,Take.V[4]*W*.68);
        Take.Arms(*this,Status,Kneeling);
        if(Head) return;
        // The chest take uses the left hand, the abdominal take the right.
        double HandSide=Arm?-S:Leg?S:Belly?-1.:1.;
        auto Ability=[&](double Side){return Side>0?Status.LeftArm:Status.RightArm;};
        if(Ability(HandSide)<Status.MinimumGrip)
        {
            if(Arm || Ability(-HandSide)<Status.MinimumGrip) return;
            HandSide=-HandSide;
        }
        const Index Hand=Bone(HandSide>0?"hand_l":"hand_r");
        const Index Other=Bone(HandSide>0?"upperarm_r":"upperarm_l");
        if(Other.IsValid())
        {
            const double Side=At(Other).X>0?1:-1;
            Bend(Side>0?"upperarm_l":"upperarm_r",FVector::RightVector,-Side*(Shock*24+Guard*(Arm?4:17)+FMath::Abs(Counter.Y)*1.25)*(1.-W*.8));
        }
        const Index Hit=Bone(M.Bone);
        if(!Hit.IsValid() || !Hand.IsValid()) return;
        FVector Target=World(Hit).TransformPosition(M.LocalContact);
        Target+=FVector(HandSide*6,3,-1);
        if(Leg) Target=At(Bone(S>0?"thigh_l":"thigh_r"))+FVector(S*4,15,-18);
        const double Start=Momentum.GuardAfter;
        const double Contact=Ramp(Start,Start+(Belly?.36:.47));
        const double ReachAlpha=Contact*(M.Drop?1.:1-Ramp(.89,1.46))*
            FMath::Clamp(.62+Momentum.ReactionScale*.33,.64,.97);
        Target+=FVector(Arms.Y*.62+HandSide*FMath::Sin(PI*Contact)*8.,-Arms.X*.5,Arms.Z*.34);
        Target.Y+=12*FMath::Sin(PI*ReachAlpha);
        const double Confidence=Take.V[HandSide>0?13:20]*.01;
        const double Assist=1.-W*FMath::SmoothStep(.15,.68,Confidence)*(Leg?.55:Arm?.69:.44);
        Reach(Hand,Target,FVector(HandSide*.64,.32,-1),ReachAlpha*Assist*(HandSide==Status.Hand?1.-Fight:1.),false);
    }
};

#include "GuardIntent.inl"

struct FRangeProxy final : FAnimInstanceProxy
{
    explicit FRangeProxy(UAnimInstance* Owner):FAnimInstanceProxy(Owner){}
    FRangeMotion Snapshot,Previous;
    double Fight=0;
    FJointImpact Impacts[6];
    double Supported=-1, Progress=0;
    int ContactHand=-1;
    bool Standing=false;
    FVector HoldPoint[2], HoldNormal[2], TipDirection;
    float HoldWeight[2]={};
    bool EdgeGrip[2]={}, Falling=false;
    TArray<FTransform> HandoffPose, PriorPose;
    double FallTime=0, PoseInterval=0;
    FVector PelvisStart, PelvisVelocity;
    FTransform SimFrame;
    bool PredictHip=false;
    FRangeFunction Function;
    FRangeStance Balance;
    float Ready=0, ShotAge=0;
    double LimpL=0, LimpR=0;
    double Exchange=-1, Slip=0, Tremor=0, Held=0;
    FNightGait NightGait;
    FGuardIntent Intent;
    UAnimSequence* Clip=nullptr;
    UAnimSequence* Jog=nullptr;
    float JogWeight=0;
    double EscapeBlend=0;
    double LegLag=0, LastYaw=0;
    FVector PalmAnchor[2]={}, ElbowAnchor[2]={};
    TArray<FTransform> KneePose;
    FTransform StartFeet[2];
    double LastPhase[2]={-1.,-1.};
    bool DragLocked=false;
    FVector DragAnchor=FVector::ZeroVector;
    FQuat DragSole=FQuat::Identity;
    double Stride=0, SideTime=0, OutgoingPhase=0, StepChange=1;
    UAnimSequence* OutgoingStep=nullptr;
    float SideWeight=0, Bank=0, Alert=0, Lean=0, SpeedBlend=0;
    double Duck=0, ShoulderGuard=0, LookAside=0;
    FRangeFeet Feet;
    float Carry=0,FrameTime=0;
    TArray<FQuat> LastRotation;
    UAnimSequence* Armed=nullptr;
    bool bGangmanGrip=false;
    UAnimSequence* SideStep=nullptr;
    double Clock=0;
    virtual void PreUpdate(UAnimInstance* Instance,float Delta) override
    {
        FAnimInstanceProxy::PreUpdate(Instance,Delta);
        if(auto* Dummy=Cast<ARangeDummy>(Instance->GetOwningActor()))
        {
            if(Dummy->Motion.Time>=0 && Dummy->Motion.Time<Snapshot.Time) Previous=Snapshot;
            if(Dummy->Motion.Time<0 || Dummy->Motion.Time>.16f) Previous.Time=-1;
            Snapshot=Dummy->Motion;
            for(int I=0;I<UE_ARRAY_COUNT(Impacts);++I) Impacts[I]=Dummy->Injuries.Joints[I];
            if(Previous.Time>=0) Previous.Sway=Snapshot.Sway;
            Function=Dummy->Function;
            Balance=Dummy->Stance;
            Ready=FMath::SmoothStep(0.f,1.f,Dummy->Ready);
            Fight=Dummy->bExternalOrders && !Snapshot.Drop && Dummy->Transfer<0 ? Ready : 0.;
            Armed=Dummy->PistolPose;
            bGangmanGrip=Dummy->Body->ComponentHasTag(TEXT("Gangman")) &&
                !Dummy->DroppedGun && Dummy->Transfer<0 && Dummy->Function.Hand<0 &&
                Dummy->Function.ArmStrain()==0;
            Exchange=Dummy->Transfer;
            LimpL=FMath::FInterpTo(LimpL,Dummy->WeakLeft?1.:0.,double(Delta),6.);
            LimpR=FMath::FInterpTo(LimpR,Dummy->WeakRight?1.:0.,double(Delta),6.);
            Slip=Dummy->GripDip;
            Tremor=Dummy->GripShake;
            const bool Drawn=!Dummy->DroppedGun && Function.Hand && !Snapshot.Drop &&
                (Dummy->Bay==3 || Dummy->DeadLeg() || Exchange>=0 || (Dummy->Engaged && Function.ArmStrain()>0));
            Held=FMath::FInterpConstantTo(Held,Drawn?1.:0.,double(Delta),7.);
            FrameTime=Delta;
            const bool Holding=!Dummy->DroppedGun && Dummy->Engaged && !Balance.Grounded && !Balance.Knee && !Snapshot.Drop &&
                Dummy->SinceImpact>Dummy->ResumeTime() && (Dummy->Moving || Dummy->AtCover());
            Carry=FMath::FInterpTo(Carry,Holding?1.f:0.f,Delta,10);
            const float Rotation=FMath::Clamp(Dummy->TurnRate/345.f,-1.f,1.f);
            Bank=FMath::FInterpTo(Bank,Rotation,Delta,9);

            const bool WasFalling=Falling;
            Falling=Dummy->Reaction->State==ECombatReaction::Collapsed;
            if(Falling)
            {
                FallTime=FMath::Max(0.f,Dummy->FallAge)+Delta;
                SimFrame=Dummy->Body->GetComponentTransform();
                if(!WasFalling)
                {
                    PelvisStart=Dummy->Body->GetSocketLocation("pelvis");
                    PelvisVelocity=Dummy->Body->GetPhysicsLinearVelocity("pelvis");
                    PredictHip=true;
                }
                return;
            }
            PoseInterval=Delta;
            const int PriorSwing=Feet.Swing;
            const double PriorPhase=Feet.Phase;
            Feet.Update(*Dummy,Delta);
            const double Yaw=Feet.Frame.Rotator().Yaw;
            const double Change=FMath::FindDeltaAngleDegrees(LastYaw,Yaw);
            LastYaw=Yaw;
            LegLag=Balance.Grounded && Balance.Roll>.2f?
                FMath::Clamp((LegLag-Change)*FMath::Exp(-Delta*5.4),-19.,19.):0.;
            // A hand stays anchored in the world through load. The free
            // hand swings ahead of the shoulder into the next contact.
            const bool Two=Function.LeftArm>=Function.MinimumGrip && Function.RightArm>=Function.MinimumGrip;
            for(int I=0;I<2;++I)
            {
                if(!Balance.Grounded || Balance.StrokeWeight<=0 ||
                    (I?Function.RightArm:Function.LeftArm)<Function.MinimumGrip)
                {
                    LastPhase[I]=-1.;
                    continue;
                }
                const double S=I?-1.:1.;
                const double Phase=Two?FMath::Frac((double(Balance.Cycle)+(I?0.:1.))*.5):FMath::Frac(double(Balance.Cycle));
                const double Ahead=FMath::Clamp(double(Balance.GroundYawRate)*.195,-16.,16.);
                const FRotator Angle(0,Ahead,0);
                const FVector NextElbow=Angle.RotateVector(FVector(S*32.,62.-FMath::Abs(Ahead)*.36,4.));
                const FVector Next=NextElbow+Angle.RotateVector(FVector(-S*7.,26.,1.));
                if(LastPhase[I]<0 || Phase<LastPhase[I])
                {
                    ElbowAnchor[I]=Feet.Frame.TransformPosition(NextElbow);
                    PalmAnchor[I]=Feet.Frame.TransformPosition(Next);
                }
                LastPhase[I]=Phase;
                const FVector Grip=Feet.Frame.InverseTransformPosition(PalmAnchor[I]);
                const FVector Plant=Feet.Frame.InverseTransformPosition(ElbowAnchor[I]);
                const double Swing=FMath::SmoothStep(Two?.49:.60,.99,Phase);
                const double Lift=FMath::Sin(PI*Swing);
                const double Lock=Balance.StrokeWeight*FMath::SmoothStep(.42f,.82f,Balance.Roll)*(1.f-Ready);
                Balance.ElbowGoal[I]=FMath::Lerp(Plant,NextElbow,Swing)+FVector(S*Lift*7.,0,10.*Lift);
                Balance.PalmGoal[I]=FMath::Lerp(Grip,Next,Swing)+FVector(S*Lift*4.,0,7.*Lift);
                Balance.PalmWeight[I]=Lock;
            }
            // Absorb the fall with the forearms before the first pull.
            if(Balance.LandingTime>0 && Balance.GroundTime<Balance.LandingTime+.55f && !Snapshot.Drop)
            {
                const double Phase=Balance.GroundTime/Balance.LandingTime;
                const double Catch=FMath::SmoothStep(.53,1.,Phase)*(1.-FMath::SmoothStep(.16,.50,double(Balance.GroundTime-Balance.LandingTime)));
                for(int I=0;I<2;++I)
                {
                    if((I?Function.RightArm:Function.LeftArm)<Function.MinimumGrip) continue;
                    const double S=I?-1.:1.;
                    const double W=Balance.PalmWeight[I];
                    Balance.ElbowGoal[I]=FMath::Lerp(FVector(S*31.,50.,4.),Balance.ElbowGoal[I],W);
                    Balance.PalmGoal[I]=FMath::Lerp(FVector(S*23.,76.,5.),Balance.PalmGoal[I],W);
                    Balance.PalmWeight[I]=FMath::Max(W,Catch);
                }
            }
            // Lock the good foot in world space until the next swing, even
            // when a corner changes the heading during the loaded step.
            const bool PlantDrag=Balance.DragWeight>.98f && Balance.DragPhase<.58f &&
                !Balance.Grounded && !Snapshot.Drop && Dummy->Moving;
            if(PlantDrag && !DragLocked)
            {
                DragAnchor=Feet.Frame.TransformPosition(FBodyPose::StrongFoot(Balance));
                DragSole=Feet.Frame.GetRotation();
            }
            DragLocked=PlantDrag;
            Dummy->LimpLoad=Feet.Active?float(Feet.Sink):0.f;
            // The stance foot is opposite the moving foot until touchdown.
            if(Feet.Active)
            {
                const int Swing=Feet.Swing>=0?Feet.Swing:Feet.Next;
                Dummy->PlantedSide=Swing==0?-1:1;
                if(Feet.Swing>=0 && Feet.Phase>=.25 && (PriorSwing!=Feet.Swing || PriorPhase<.25))
                    Dummy->WeightTransfer=Dummy->PlantedSide;
                if(PriorSwing>=0 && Feet.Swing<0 && Dummy->Catching && Snapshot.EntrySpeed>0)
                    ++Dummy->CatchSteps;
            }
            else Dummy->PlantedSide=0;
            Supported=Dummy->SupportAge;
            ContactHand=Dummy->SupportHand;
            Standing=Dummy->CanRise;
            Progress=Supported>=0?Supported/Dummy->SupportDuration:0.;
            TipDirection=Feet.Frame.InverseTransformVectorNoScale(Dummy->FallDirection);
            for(int I=0;I<2;++I)
            {
                const auto& Brace=Dummy->Brace[I];
                HoldWeight[I]=Snapshot.Drop?Brace.Weight:0;
                if(Supported>=0)
                {
                    if(I!=ContactHand) HoldWeight[I]*=1.-FMath::SmoothStep(.02,.47,Supported);
                    else if(Standing) HoldWeight[I]=1.-FMath::SmoothStep(.59,.9,Progress);
                }
                HoldPoint[I]=Feet.Frame.InverseTransformPosition(Brace.Target);
                HoldNormal[I]=Feet.Frame.InverseTransformVectorNoScale(Brace.Normal);
                EdgeGrip[I]=Brace.Cover && Brace.Edge;
            }
            const bool Defensive=Dummy->Bay==7 || Dummy->Bay==8 || Dummy->DroppedGun;
            const bool Mobile=Defensive && !Snapshot.Drop && !Balance.Grounded && !Balance.Knee;
            const double GuardGoal=Mobile?Dummy->FlinchGuard:0.;
            const double Tuck=Mobile && Dummy->Hiding?
                (.36+.47*Dummy->Caution())*(1.-Dummy->Relocate):0.;
            const double DuckGoal=FMath::Max(Tuck,GuardGoal*(Dummy->Moving?.39:.91));
            Duck+=(DuckGoal-Duck)*(1.-FMath::Exp(-Delta*(DuckGoal>Duck?15.:5.5)));
            ShoulderGuard+=(GuardGoal-ShoulderGuard)*(1.-FMath::Exp(-Delta*19.));
            const double Survey=Mobile && Dummy->Hiding && Dummy->Relocate<.12f &&
                Dummy->LastSeen>.55f && Dummy->StayLow<=0?FMath::Sin(Clock*2.4)*12.:0.;
            LookAside+=(Survey-LookAside)*(1.-FMath::Exp(-Delta*5.));
            Alert=FMath::FInterpTo(Alert,Dummy->NeedCover?1.f:0.f,Delta,5);
            const float PeekSide=FMath::Sign(float(FVector::DotProduct(Dummy->PeekSpot-Dummy->CrawlGoal,Dummy->GetActorRightVector())));
            Lean=FMath::FInterpTo(Lean,PeekSide*Dummy->Relocate,Delta,9);
            ShotAge=Dummy->ShotAge;
            Clip=Dummy->Idle;
            const auto* GuardActor=Cast<ADockGuard>(Dummy);
            NightGait.Update(GuardActor,Delta);
            Intent.Update(GuardActor,Delta,Clock,Ready);
            Jog=Dummy->Jog;
            const float Speed=Dummy->LateralSpeed;
            const bool Stepping=FMath::Abs(Speed)>5 && !Dummy->Stance.Grounded;
            StepChange=FMath::Min(1.,StepChange+Delta/.145);
            if(Stepping)
            {
                // The mesh faces the opposite direction to the range actor.
                auto* Next=Speed>0?Dummy->StepLeft.Get():Dummy->StepRight.Get();
                if(Next!=SideStep)
                {
                    // Keep the loaded stride through a sudden reversal.
                    // Foot locks are solved after both clips are mixed.
                    OutgoingStep=SideStep;
                    OutgoingPhase=SideTime;
                    StepChange=SideWeight>.025f?0.:1.;
                    SideTime=0;
                    SideStep=Next;
                }
                SideTime+=Delta*FMath::Abs(Speed)/155.;
            }
            else SideTime+=Delta*SideWeight*.42;
            SideWeight=FMath::FInterpTo(SideWeight,Stepping?FMath::SmoothStep(0.f,115.f,FMath::Abs(Speed)):0.f,Delta,17);
            if(SideWeight<.003f) SideWeight=0;
            JogWeight=Dummy->JogWeight;
            EscapeBlend=FMath::FInterpTo(EscapeBlend,!Dummy->Stance.Knee && !Dummy->Stance.Grounded && !Snapshot.Drop &&
                ((Dummy->DroppedGun && Dummy->Moving) ||
                (Dummy->NeedCover && Snapshot.Time>=0 && (Dummy->Moving || Dummy->Hiding || Dummy->Relocate>0)))?1.:0.,double(Delta),9.);
            SpeedBlend=FMath::FInterpTo(SpeedBlend,Dummy->RunSpeed/300.f,Delta,10);
            Stride+=Delta*FMath::Max(Dummy->RunSpeed/320.f,JogWeight*.38f);
            Clock+=Delta;
        }
    }
    virtual bool Evaluate(FPoseContext& Out) override
    {
        Out.ResetToRefPose();
        if(Falling && HandoffPose.Num()==Out.Pose.GetNumBones())
        {
            // Extrapolate the outgoing joint rotations through the first
            // physics frames instead of holding a still animation at the hips.
            const bool Predict=PriorPose.Num()==HandoffPose.Num() && PoseInterval>.001 && FallTime<.28;
            const double Horizon=.068*(1.-FMath::Exp(-FallTime/.068));
            for(auto I:Out.Pose.ForEachBoneIndex())
            {
                const int N=I.GetInt();
                Out.Pose[I]=HandoffPose[N];
                if(!Predict) continue;
                FQuat Change=HandoffPose[N].GetRotation()*PriorPose[N].GetRotation().Inverse();
                if(Change.W<0) Change=Change*(-1.);
                const FVector Delta=(Change.ToRotationVector()*(Horizon/PoseInterval)).GetClampedToMaxSize(.32);
                Out.Pose[I].SetRotation((FQuat::MakeFromRotationVector(Delta)*HandoffPose[N].GetRotation()).GetNormalized());
            }
            if(Predict && PredictHip)
            {
                FBodyPose Base{Out.Pose};
                const Index Hip=Base.Bone("pelvis");
                if(Hip.IsValid())
                {
                    const double T=FMath::Min(.18,FallTime);
                    const FVector Target=PelvisStart+PelvisVelocity*T-FVector(0,0,490*T*T);
                    const FVector Correction=SimFrame.InverseTransformPosition(Target)-Base.At(Hip);
                    Out.Pose[Hip].AddToTranslation(Base.World(Out.Pose.GetParentBoneIndex(Hip)).InverseTransformVectorNoScale(Correction.GetClampedToMaxSize(85.)));
                }
            }
            return true;
        }
        if(Clip && Clip->GetPlayLength()>0)
        {
            FAnimationPoseData Data(Out);
            Clip->GetAnimationPose(Data,FAnimExtractContext(FMath::Fmod(Clock,double(Clip->GetPlayLength()))));
        }
        if(NightGait.Enabled) NightGait.Apply(Out);
        else if(Jog && JogWeight>0 && Jog->GetPlayLength()>0)
        {
            FCompactPose Idle;
            Idle.CopyBonesFrom(Out.Pose);
            FAnimationPoseData Data(Out);
            Jog->GetAnimationPose(Data,FAnimExtractContext(FMath::Fmod(Stride,double(Jog->GetPlayLength()))));
            for(auto I:Out.Pose.ForEachBoneIndex())
            {
                FTransform Mixed;
                Mixed.Blend(Idle[I],Out.Pose[I],JogWeight);
                Out.Pose[I]=Mixed;
            }
        }
        if(!NightGait.Enabled && SideStep && SideWeight>0 && SideStep->GetPlayLength()>0)
        {
            FCompactPose BeforeStep;
            BeforeStep.CopyBonesFrom(Out.Pose);
            FCompactPose Outgoing;
            const bool Reverse=StepChange<1. && OutgoingStep && OutgoingStep->GetPlayLength()>0;
            FAnimationPoseData SideData(Out);
            if(Reverse)
            {
                OutgoingStep->GetAnimationPose(SideData,FAnimExtractContext(FMath::Fmod(OutgoingPhase,double(OutgoingStep->GetPlayLength()))));
                Outgoing.CopyBonesFrom(Out.Pose);
            }
            SideStep->GetAnimationPose(SideData,FAnimExtractContext(FMath::Fmod(SideTime,double(SideStep->GetPlayLength()))));
            for(auto I:Out.Pose.ForEachBoneIndex())
            {
                FTransform Mixed;
                if(Reverse)
                {
                    FTransform Step;
                    Step.Blend(Outgoing[I],Out.Pose[I],float(FMath::SmoothStep(0.,1.,StepChange)));
                    Out.Pose[I]=Step;
                }
                Mixed.Blend(BeforeStep[I],Out.Pose[I],SideWeight);
                Out.Pose[I]=Mixed;
            }
        }
        // Layer the authored two-handed guard over the moving legs. Keep
        // the procedural one-hand solve for injury, kneeling and prone fire.
        const float Guard=Armed && Function.Hand<0 && !Snapshot.Drop && !Balance.Knee && !Balance.Grounded ?
            Ready*(1.-LimpL)*FMath::SmoothStep(Function.MinimumGrip,1.f,Function.LeftArm):0.f;
        // Keep the authored trigger and thumb pose as the arm lowers on patrol.
        // Injury, transfer and bracing still use the one-hand solver below.
        const bool LowGrip=bGangmanGrip && Armed && !Snapshot.Drop && !Balance.Grounded &&
            !Balance.Knee && Armed->GetPlayLength()>0;
        FQuat GripRotation=FQuat::Identity;
        if(LowGrip || (Guard>0 && Armed->GetPlayLength()>0))
        {
            FCompactPose Base;
            Base.CopyBonesFrom(Out.Pose);
            FAnimationPoseData Data(Out);
            Armed->GetAnimationPose(Data,FAnimExtractContext(FMath::Fmod(Clock,double(Armed->GetPlayLength()))));
            const Index Spine=FBodyPose{Base}.Bone("spine_01");
            const Index Hand=FBodyPose{Base}.Bone("hand_r");
            if(LowGrip && Hand.IsValid())
                GripRotation=FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-32.*(1.-Ready)))*
                    FBodyPose{Out.Pose}.World(Hand).GetRotation();
            for(auto I:Out.Pose.ForEachBoneIndex())
            {
                auto Parent=I;
                while(Parent.IsValid() && Parent!=Spine && !(LowGrip && Parent==Hand))
                    Parent=Base.GetParentBoneIndex(Parent);
                if(LowGrip && Hand.IsValid() && Parent==Hand && I!=Hand) continue;
                FTransform Blend;
                Blend.Blend(Base[I],Out.Pose[I],Parent.IsValid()?Guard:0.f);
                Out.Pose[I]=Blend;
            }
        }
        FCompactPose Flat;
        if(Balance.FloorBlend>0)
        {
            Flat.CopyBonesFrom(Out.Pose);
            FBodyPose{Flat}.Prone(Balance,Function);
        }
        FBodyPose{Out.Pose}.Support(Balance);
        FCompactPose Upright;
        if(Supported>=0) Upright.CopyBonesFrom(Out.Pose);
        FCompactPose Striding;
        const bool BlendRun=EscapeBlend>0 && Snapshot.Time>=0 && !Snapshot.Drop && !Balance.Grounded;
        if(BlendRun) Striding.CopyBonesFrom(Out.Pose);
        if(Snapshot.Time>=0 && Previous.Time>=0)
        {
            FCompactPose Source;
            Source.CopyBonesFrom(Out.Pose);
            FBodyPose{Source}.React(Previous,Function,Balance.Knee!=0,Fight);
            FBodyPose{Out.Pose}.React(Snapshot,Function,Balance.Knee!=0,Fight);
            const float Weight=FMath::SmoothStep(0.f,.16f,Snapshot.Time);
            for(auto I:Out.Pose.ForEachBoneIndex())
            {
                FTransform Result;
                Result.Blend(Source[I],Out.Pose[I],Weight);
                Out.Pose[I]=Result;
            }
        }
        else if(Snapshot.Time>=0) FBodyPose{Out.Pose}.React(Snapshot,Function,Balance.Knee!=0,Fight);
        if(BlendRun) for(auto I:Out.Pose.ForEachBoneIndex())
        {
            FTransform Mixed;
            Mixed.Blend(Out.Pose[I],Striding[I],float(EscapeBlend));
            Out.Pose[I]=Mixed;
        }
        FBodyPose Rig{Out.Pose};
        if (NightGait.Enabled && NightGait.Shorten>.002 && Snapshot.Time<0 && !Balance.Knee && !Balance.Grounded && !Feet.Active)
        {
            // Compress along travel only, leaving stance width, the authored
            // knee bend plane and sole rotation intact. Preserve bone lengths.
            for (FName Name:{FName("foot_l"),FName("foot_r")})
            {
                const Index Ankle=Rig.Bone(Name);
                if (!Ankle.IsValid()) continue;
                const Index Knee=Out.Pose.GetParentBoneIndex(Ankle);
                const Index Hip=Out.Pose.GetParentBoneIndex(Knee);
                const FVector Foot=Rig.At(Ankle),Thigh=Rig.At(Hip);
                const FVector Axis=NightGait.TravelAxis;
                FVector Target=Foot-Axis*((Foot-Thigh).Dot(Axis)*NightGait.Shorten);
                Target.Z-=FMath::Max(0.,Foot.Z-14.)*NightGait.Shorten*.6;
                const FVector Pole=FVector::VectorPlaneProject(Rig.At(Knee)-Thigh,(Foot-Thigh).GetSafeNormal());
                if (Pole.SizeSquared()>.01) Rig.Reach(Ankle,Target,Pole,1.,true);
            }
        }
        if(Supported>=0)
        {
            // Absorb the load, gather the feet, drive up from the legs, then
            // let the shoulder and head unwind a little behind the hips.
            const double T=Supported;
            const double Gather=FMath::SmoothStep(0.,.42,T);
            const double Push=FMath::SmoothStep(.14,.29,Progress)*(1.-FMath::SmoothStep(.29,.42,Progress));
            const double Lift=Standing?FMath::SmoothStep(.31,.86,Progress):.24*Push;
            const double Unwind=Standing?FMath::SmoothStep(.43,.97,Progress):0.;
            const Index Hip=Rig.Bone("pelvis");
            for(auto I:Out.Pose.ForEachBoneIndex())
            {
                const double Return=I==Hip?Lift:Unwind;
                FTransform Mixed;
                Mixed.Blend(Out.Pose[I],Upright[I],float(.42*Gather+(1.-.42*Gather)*Return));
                Out.Pose[I]=Mixed;
            }
            const FVector Toward=(HoldPoint[ContactHand]-Rig.At(Hip)).GetSafeNormal2D();
            const double Yield=Gather*(1.-Lift);
            const double Sag=T*FMath::Exp(-6.*T)*122.;
            const double Effort=FMath::Sin(PI*Lift);
            const double Roll=Gather*(1.-Unwind);
            const double CoverSlip=Standing?0.:FMath::SmoothStep(.26,.44,Progress);
            const FVector Offset=Toward*(3.*Yield-3.*Effort)+
                FVector(0,0,-Sag-9.*Yield-9.*CoverSlip+Yield*1.5*FMath::Sin(7.*T));
            Out.Pose[Hip].AddToTranslation(Rig.World(Out.Pose.GetParentBoneIndex(Hip)).InverseTransformVectorNoScale(Offset));
            Rig.Bend("spine_01",FVector::RightVector,Toward.X*(6.*Roll+3.*Effort));
            Rig.Bend("spine_02",FVector::ForwardVector,-Roll*(6.+Toward.Y*9.)-Effort*5.);
            Rig.Bend("spine_03",FVector::UpVector,-Toward.X*Roll*(6.+2.*FMath::Sin(5.*T)));
            Rig.Bend("neck_01",FVector::RightVector,-Toward.X*Roll*8.);
            Rig.Bend("neck_01",FVector::ForwardVector,Roll*(13.*FMath::SmoothStep(.15,.69,T)-6.)+Effort*8.);
        }
        const double Rest=Snapshot.Time<0?1.:FMath::SmoothStep(.75,1.55,double(Snapshot.Time));
        if(!Snapshot.Drop && Rest>0)
        {
            const double Bias=(Function.RightLeg-Function.LeftLeg)*Rest;
            if(FMath::Abs(Bias)>.01)
            {
                Rig.Bend("spine_01",FVector::RightVector,-Bias*10);
                Rig.Bend("spine_02",FVector::ForwardVector,-FMath::Abs(Bias)*7);
            }
            Rig.Bend("upperarm_l",FVector::RightVector,(1-Function.LeftArm)*Rest*9);
            Rig.Bend("upperarm_r",FVector::RightVector,-(1-Function.RightArm)*Rest*9);
        }
        // Shift weight onto the planted foot before a pivot. Spine and head
        // lead the turn. Ease the offset out as the running clip takes over.
        if(!Snapshot.Drop && !Balance.Grounded && Rest>0 && Alert>.001f)
        {
            // Fade the alert crouch as the running clip takes over.
            const double W=Rest*Alert*(1-Balance.Lower)*(1.-FMath::Max(EscapeBlend,double(JogWeight)));
            const double Breath=FMath::Sin(Clock*2.35+Stride);
            Rig.Bend("spine_01",FVector::RightVector,-Feet.Load*3.2*W);
            Rig.Bend("spine_01",FVector::ForwardVector,W*(-4.5+.8*Breath)*(1-Ready));
            Rig.Bend("spine_02",FVector::RightVector,W*(Bank*4+Lean*5));
            Rig.Bend("spine_03",FVector::UpVector,W*Bank*8);
            Rig.Bend("neck_01",FVector::UpVector,W*(Bank*11+FMath::Sin(Clock*1.61)*3*(1-Ready)));
            Rig.Bend("neck_01",FVector::RightVector,-W*Lean*3);
        }
        // Preserve the outgoing crouch as a fall starts. Duck and the
        // shoulder response decay in PreUpdate once control is lost.
        if(!Balance.Grounded && !Balance.Knee && (Duck>.001 || ShoulderGuard>.001 || FMath::Abs(LookAside)>.01))
        {
            // The head ducks first. The knees absorb the load while the
            // foot solver keeps the sole contacts in world space.
            const Index Hip=Rig.Bone("pelvis");
            const FVector Sink(0,-4.*Duck,-19.*Duck);
            Out.Pose[Hip].AddToTranslation(Rig.World(Out.Pose.GetParentBoneIndex(Hip)).InverseTransformVectorNoScale(Sink));
            Rig.Bend("spine_01",FVector::ForwardVector,-Duck*8.);
            Rig.Bend("spine_03",FVector::ForwardVector,-Duck*8.-ShoulderGuard*5.);
            Rig.Bend("neck_01",FVector::ForwardVector,Duck*10.-ShoulderGuard*14.);
            Rig.Bend("head",FVector::UpVector,LookAside*(1.-Ready));
            Rig.Bend("clavicle_l",FVector::RightVector,-ShoulderGuard*11.);
            Rig.Bend("clavicle_r",FVector::RightVector,ShoulderGuard*11.);
        }
        if(EscapeBlend>.001 && !Snapshot.Drop && !Balance.Grounded)
        {
            const double Lead=Bank*EscapeBlend;
            Rig.Bend("pelvis",FVector::UpVector,Lead*18.);
            Rig.Bend("spine_01",FVector::UpVector,-Lead*19.);
            Rig.Bend("spine_03",FVector::UpVector,-Lead*17.);
            Rig.Bend("neck_01",FVector::UpVector,-Lead*9.);
            // The jog already leans forward. Add only a short push-off, then
            // let the chest open and keep the eyes level through the turn.
            const double Push=EscapeBlend*(1.-FMath::SmoothStep(.15,.85,double(SpeedBlend)));
            Rig.Bend("spine_01",FVector::ForwardVector,-Push*3.);
            Rig.Bend("spine_03",FVector::ForwardVector,2.*EscapeBlend*JogWeight);
            Rig.Bend("neck_01",FVector::ForwardVector,Push*1.5);
            Rig.Bend("spine_02",FVector::RightVector,-Lead*4.);
        }
        if(Feet.Limp>.001 && !Snapshot.Drop && !Balance.Grounded && !Balance.Knee)
        {
            const double LeanSide=Feet.Favor;
            const double BraceLoad=Feet.Sink;
            Rig.Bend("spine_01",FVector::RightVector,LeanSide*10.+Feet.Load*Feet.Limp*4.);
            Rig.Bend("spine_02",FVector::ForwardVector,-Feet.Limp*6.-BraceLoad*7.);
            Rig.Bend("neck_01",FVector::RightVector,-LeanSide*7.);
            Rig.Bend("neck_01",FVector::ForwardVector,Feet.Limp*4.+BraceLoad*3.);
            Rig.Bend("upperarm_l",FVector::RightVector,-Feet.Limp*(8.+Feet.Load*5.)*(1.-Ready));
            Rig.Bend("upperarm_r",FVector::RightVector,Feet.Limp*(8.-Feet.Load*5.)*(1.-Ready));
        }
        if(Intent.Active && !Balance.Grounded && !Balance.Knee && !Snapshot.Drop && Supported<0)
            Intent.Pose(Rig,Rest,Ready,Guard,Feet.Limp);
        // Brace the free hand above the raised thigh once the descent finishes.
        const int32 BraceSide=-Balance.Knee;
        const float Ability=BraceSide>0?Function.LeftArm:Function.RightArm;
        if(Balance.Lower>.1f && !Snapshot.Drop && (BraceSide!=Function.Hand || Balance.Rising()) && Ability>=Function.MinimumGrip)
        {
            const Index FrontKnee=Rig.Bone(BraceSide>0?"calf_l":"calf_r");
            const Index Palm=Rig.Bone(BraceSide>0?"hand_l":"hand_r");
            const double Alpha=Rest*FMath::SmoothStep(.1,.62,double(Balance.Lower))*(BraceSide==Function.Hand?1-Ready:1);
            if(FrontKnee.IsValid() && Palm.IsValid())
                Rig.Reach(Palm,Rig.At(FrontKnee)+FVector(BraceSide*5,-8,10),FVector(BraceSide*.8,-1,.1),Alpha,false);
        }
        if(Balance.FloorBlend>0)
        {
            for(auto I:Out.Pose.ForEachBoneIndex())
            {
                FTransform Result;
                const bool Collapse=Balance.LandingTime>0 && Balance.FloorBlend<1 && KneePose.Num()==Out.Pose.GetNumBones();
                const FTransform& Source=Collapse?KneePose[I.GetInt()]:Out.Pose[I];
                Result.Blend(Source,Flat[I],Balance.FloorBlend);
                Out.Pose[I]=Result;
            }
        }
        const double Kick=FMath::SmoothStep(0.,.038,double(ShotAge))*(1-FMath::SmoothStep(.038,.235,double(ShotAge)));
        if(Guard>0)
        {
            const double Unsteady=Guard*Function.ArmStrain();
            // Bring the smaller bare support palm against the firing hand.
            if(LowGrip)
            {
                const Index Support=Rig.Bone("hand_l");
                if(Support.IsValid())
                    Rig.Reach(Support,Rig.At(Support)+FVector(-2.3,0.,.6),
                        FVector(.75,-.32,-1.),Guard,false,true);
            }
            Rig.Bend("spine_03",FVector::ForwardVector,Guard*Kick*3.5+Unsteady*(Kick*4.+FMath::Cos(Clock*3.3)*3.));
            Rig.Bend("spine_03",FVector::UpVector,Unsteady*FMath::Sin(Clock*4.1)*4.);
            Rig.Bend("neck_01",FVector::ForwardVector,-Guard*Kick*2.4);
        }
        if((LowGrip || Carry>.002f) && Function.Hand && !Snapshot.Drop)
        {
            const double Side=Function.Hand;
            const Index Wrist=Rig.Bone(Side>0?"hand_l":"hand_r");
            const Index Shoulder=Rig.Bone(Side>0?"upperarm_l":"upperarm_r");
            if(Wrist.IsValid() && Shoulder.IsValid())
            {
                FVector Low=Rig.At(Shoulder)+FVector(-Side*6.,31.+4.*SpeedBlend,-24.+FMath::Sin(Clock*3.)*1.6);
                if(Intent.Active && LowGrip)
                    Low+=Intent.CarryOffset*Rest;
                Rig.Reach(Wrist,Low,FVector(.55*Side,-.4,-1),(LowGrip?1.f:Carry)*(1-Ready),false,true);
                if(LowGrip)
                    Rig.Orient(Wrist,FQuat::Slerp(Rig.World(Wrist).GetRotation(),GripRotation,1.-Ready));
                else
                    Rig.Bend(Side>0?"hand_l":"hand_r",FVector::ForwardVector,-33*Carry*(1-Ready));
            }
        }
        if(Ready>0 && Function.Hand && !Snapshot.Drop && Guard<.999f)
        {
            const double Side=Function.Hand;
            const Index Wrist=Rig.Bone(Side>0?"hand_l":"hand_r");
            const Index Shoulder=Rig.Bone(Side>0?"upperarm_l":"upperarm_r");
            if(Wrist.IsValid() && Shoulder.IsValid())
            {

                const double Drift=Function.Sway();
                const FVector Aim=Rig.At(Shoulder)+FVector(-Side*9+Drift*FMath::Sin(Clock*4.1),53-5*Kick,5+Balance.Lower*5+Balance.FloorBlend*6+Balance.Peek*6+6*Kick+Drift*FMath::Cos(Clock*3.3));
                Rig.Reach(Wrist,Aim,FVector(.5*Side,0,-1),Ready*(1-Guard),false,true);
            }
        }
        if(Snapshot.EntrySpeed>0 && Snapshot.Time>=0 && !Balance.Grounded && !Balance.Knee && Supported<0)
        {
            const double T=Snapshot.Time;
            const double Fade=Snapshot.Drop?1.:1.-FMath::SmoothStep(.67,1.34,T);
            const double Weight=FMath::SmoothStep(0.,.18,T)*Fade*FMath::Min(1.,Snapshot.EntrySpeed/275.);
            const double Trip=Snapshot.Drop?FMath::SmoothStep(.3,1.,T/Snapshot.Deadline):0.;
            if(Snapshot.Zone==ERangeZone::Leg)
            {
                const Index Hip=Rig.Bone("pelvis");
                const double Bend=Weight*(Snapshot.Drop?FMath::SmoothStep(.08,.98,T/Snapshot.Deadline):.45*FMath::Sin(PI*FMath::Min(1.,T/.72)));
                const FVector Buckle(5.*Snapshot.Side*Bend,4.*Bend,-(Snapshot.LoadedLeg?21.:16.)*Bend);
                if(Hip.IsValid())
                    Out.Pose[Hip].AddToTranslation(Rig.World(Out.Pose.GetParentBoneIndex(Hip)).InverseTransformVectorNoScale(Buckle));
            }
            const double Pitch=Weight*(Snapshot.Drop?1.:1.-EscapeBlend)*(12.+(Snapshot.Zone==ERangeZone::Leg?24.:8.)*Trip+4.*Feet.Advance);
            Rig.Bend("spine_01",FVector::ForwardVector,-Pitch*.56);
            Rig.Bend("spine_03",FVector::ForwardVector,-Pitch*.44);
            Rig.Bend("spine_02",FVector::RightVector,Weight*Feet.Load*7.);
            Rig.Bend("neck_01",FVector::ForwardVector,Pitch*.46);
            // Swing the free arm outward before the hand takes load.
            for(int I=0;I<2;++I)
            {
                const double Side=I?-1.:1.;
                const double ArmStrength=I?Function.RightArm:Function.LeftArm;
                if(ArmStrength<Function.MinimumGrip) continue;
                const double Swing=Weight*(1.-HoldWeight[I])*(1.-FMath::SmoothStep(.44,1.08,T));
                const Index Shoulder=Rig.Bone(I?"upperarm_r":"upperarm_l");
                if(!Shoulder.IsValid()) continue;
                const FVector Target=Rig.At(Shoulder)+FVector(Side*(29.+Feet.Advance*10.),Side*Feet.Load*37.+10.,-26.+Trip*14.);
                Rig.Reach(Rig.Bone(I?"hand_r":"hand_l"),Target,FVector(Side,-.6,-.3),Swing*ArmStrength*.8,false);
            }
        }
        if(Snapshot.Drop && !Balance.Grounded)
        {
            const double Tip=FMath::Max(HoldWeight[0],HoldWeight[1]);
            Rig.Bend("spine_01",FVector::RightVector,Tip*TipDirection.X*5.);
            Rig.Bend("spine_03",FVector::ForwardVector,-Tip*TipDirection.Y*8.);
            Rig.Bend("neck_01",FVector::ForwardVector,Tip*6.);
            for(int I=0;I<2;++I)
            {
                const double W=HoldWeight[I];
                if(W<=0) continue;
                const Index Hand=Rig.Bone(I?"hand_r":"hand_l");
                const Index Shoulder=Rig.Bone(I?"upperarm_r":"upperarm_l");
                const Index Finger=Rig.Bone(I?"middle_01_r":"middle_01_l");
                if(!Hand.IsValid() || !Shoulder.IsValid()) continue;
                const double S=I?-1.:1.;
                const FVector From=Rig.At(Shoulder);
                const FVector Ext=HoldPoint[I]-From;
                const FVector Goal=From+Ext.GetClampedToMaxSize(55.5);
                Rig.Reach(Hand,Goal,FVector(S*.95,-.55,.15),W,false,true);
                if(Finger.IsValid())
                {
                    const FVector Across=FVector::VectorPlaneProject(Ext,HoldNormal[I]).GetSafeNormal();
                    const FVector Fingers=HoldNormal[I].Z>.6?Across:FVector::UpVector;
                    const FVector Current=(Rig.At(Finger)-Rig.At(Hand)).GetSafeNormal();
                    const FQuat Turn=FQuat::FindBetweenNormals(Current,Fingers);
                    Rig.Orient(Hand,FQuat::Slerp(FQuat::Identity,Turn,W)*Rig.World(Hand).GetRotation());
                    if(EdgeGrip[I]) Rig.Bend(I?"hand_r":"hand_l",FVector::ForwardVector,-24.*W);
                }
            }
        }
        if(Snapshot.GuardSide && !Falling && (Snapshot.Critical==ERangeCritical::Neck || Snapshot.Critical==ERangeCritical::Heart))
        {
            const int S=Snapshot.GuardSide;
            const bool Neck=Snapshot.Critical==ERangeCritical::Neck;
            if(Neck && Snapshot.EntrySpeed<110)
            {
                const double Rock=FMath::SmoothStep(.22,.66,double(Snapshot.Time));
                Rig.Bend("spine_01",FVector::ForwardVector,Rock*18.);
                Rig.Bend("spine_03",FVector::ForwardVector,Rock*14.);
                Rig.Bend("neck_01",FVector::ForwardVector,-Rock*8.);
            }
            const Index Point=Rig.Bone(Neck?"neck_01":"spine_04");
            const Index Hand=Rig.Bone(S>0?"hand_l":"hand_r");
            const double W=FMath::SmoothStep(.055,Neck?.38:.55,double(Snapshot.Time));
            if(Point.IsValid() && Hand.IsValid())
                Rig.Reach(Hand,Rig.At(Point)+FVector(Neck?S*8.:6.+S*5.,Neck?10.:16.,Neck?-3.:10.),FVector(S*.85,.35,-1.),W,false);
        }
        if(!Snapshot.Drop && !Balance.Grounded && Supported<0)
        {
            for(int S:{-1,1})
            {
                if(S==Function.Hand && Held>.01) continue;
                const double Limp=(S>0?LimpL:LimpR)*(Exchange<0?1.:FMath::SmoothStep(.88,1.43,Exchange));
                if(Limp<=.001) continue;
                const Index Shoulder=Rig.Bone(S>0?"upperarm_l":"upperarm_r");
                const FVector Hang=Rig.At(Shoulder)+FVector(S*8.,6.+4.*FMath::Sin(Clock*3.),-57.);
                Rig.Reach(Rig.Bone(S>0?"hand_l":"hand_r"),Hang,FVector(S*.4,-1.,-.1),Limp,false);
                Rig.Bend(S>0?"hand_l":"hand_r",FVector::ForwardVector,-22.*Limp);
            }
        }
        if(Held>0 && !Snapshot.Drop && !Balance.Grounded && Function.Hand)
        {
            const Index Chest=Rig.Bone("spine_04");
            const double Pass=Exchange<0?1.:FMath::SmoothStep(.64,.94,Exchange);
            const double Gather=Exchange<0?0.:FMath::SmoothStep(.22,.64,Exchange)*(1.-FMath::SmoothStep(.95,1.49,Exchange));
            const FVector Mid=Rig.At(Chest)+FVector(-Function.Hand*9.*(1.-Pass),30.,-28.+Pass*10.);
            for(int S:{-1,1})
            {
                const bool Receive=S==Function.Hand;
                const double Owner=Receive?Pass:1.-Pass;
                const Index Wrist=Rig.Bone(S>0?"hand_l":"hand_r");
                const Index Shoulder=Rig.Bone(S>0?"upperarm_l":"upperarm_r");
                if(!Wrist.IsValid() || !Shoulder.IsValid()) continue;
                const FVector Low=Rig.At(Shoulder)+FVector(-S*5.,32.+Tremor*2.,-23.-Slip*13.+Tremor*3.);
                const FVector Aim=Rig.At(Wrist)+FVector(Tremor*2.,-Slip*4.,-Slip*13.+Tremor*3.);
                const double Sag=Exchange<0?0.:FMath::SmoothStep(0.,.28,Exchange)*(1.-Gather);
                const FVector Goal=FMath::Lerp(Low,Aim,double(Ready))+FVector(S*6.,-16.,-14.)*Sag;
                const double Struggle=FMath::Clamp(Slip*1.6+FMath::Abs(Tremor),0.,1.);
                const double Weight=Held*Owner*(1.-Ready+Ready*Struggle);
                Rig.Reach(Wrist,Goal,FVector(.62*S,-.28,-1.),Weight,false,true);
                Rig.Bend(S>0?"hand_l":"hand_r",FVector::ForwardVector,Weight*(-26.*(1.-Ready)-Slip*17.));
                if(Gather>0)
                    Rig.Reach(Wrist,Mid+FVector(S*3.6,0,Receive?-1.:1.),FVector(S*.78,-.36,-1.),Gather,false,true);
                else if(!Receive && LimpL<.1 && Function.Hand<0 && Function.LeftArm>=Function.MinimumGrip && Ready>.5 && Slip>.12)
                {
                    const FVector SupportPoint=Rig.At(Rig.Bone("hand_r"))+FVector(6,0,-3);
                    Rig.Reach(Wrist,SupportPoint,FVector(.75,-.32,-1.),Ready*Struggle,false,true);
                }
                const double Close=Held*FMath::Max(Owner,Gather*.7)*(1.-.3*Slip);
                if(Close>.01) Rig.CloseGrip(S,Wrist,Close);
            }
        }
        // Apply once after pose blending. The subsequent contact solves
        // still own feet, braced wrists and planted crawling elbows.
        for(const auto& J:Impacts)
        {
            const double Angle=J.Angle.Offset.Size();
            if(!J.Bone.IsNone() && Angle>.001) Rig.Bend(J.Bone,J.Angle.Offset/Angle,Angle);
        }
        // Rate-limit abrupt local joint corrections without delaying root
        // motion or softening small changes during planted steps.
        const bool History=LastRotation.Num()==Out.Pose.GetNumBones() && FrameTime>0 && FrameTime<.12f;
        LastRotation.SetNum(Out.Pose.GetNumBones());
        const double Limit=FMath::DegreesToRadians(Snapshot.Time>=0 && Snapshot.Time<.18f?1450.:820.)*FrameTime;
        for(auto I:Out.Pose.ForEachBoneIndex())
        {
            FQuat& Prior=LastRotation[I.GetInt()];
            FQuat Next=Out.Pose[I].GetRotation();
            if(History)
            {
                const double Angle=Prior.AngularDistance(Next);
                const double Ease=Supported>=0?19.:Snapshot.Time>.16?32.:70.;
                const double Alpha=1.-FMath::Exp(-Ease*FrameTime);
                Next=FQuat::Slerp(Prior,Next,FMath::Min(Alpha,Limit/FMath::Max(Angle,1.e-6)));
                Out.Pose[I].SetRotation(Next);
            }
            Prior=Next;
        }
        if(Balance.Grounded && !Snapshot.Drop)
            for(int I=0;I<2;++I)
                Rig.PullOnElbow(Balance,I);
        // During ground fire the free palm still supports the torso. Close
        // only the firing hand, after the crawling elbow solve has finished.
        if(Intent.Active && Balance.Grounded && Function.Hand && !Snapshot.Drop && Exchange<0)
        {
            const double Close=Held*FMath::SmoothStep(.1,.8,double(Balance.Peek));
            if(Close>.01) Rig.CloseGrip(Function.Hand,Rig.Bone(Function.Hand>0?"hand_l":"hand_r"),Close);
        }
        Feet.Solve(Rig);
        if(Balance.FloorBlend>0 && !Snapshot.Drop)
            Rig.TrailLegs(Balance,Feet,LegLag,KneePose.Num()?StartFeet:nullptr);
        if(Balance.DragWeight>0 && !Balance.Grounded && !Snapshot.Drop)
        {
            // Preserve the supporting ankle through the joint rotation filter.
            const bool Left=Balance.Side<0;
            const Index Ankle=Rig.Bone(Left?"foot_l":"foot_r");
            const double Lock=FMath::SmoothStep(.5,1.,double(Balance.DragWeight));
            const FVector Goal=Rig.StrongFoot(Balance);
            const FVector Anchor=Feet.Frame.InverseTransformPosition(DragAnchor);
            const bool Planted=DragLocked && FVector::DistSquared(Goal,Anchor)<18.*18.;
            const FQuat Twist=Planted?Feet.Frame.GetRotation().Inverse()*DragSole:FQuat::Identity;
            Rig.Reach(Ankle,Planted?Anchor:Goal,FVector(-Balance.Side*.22,1,0),Lock,true);
            Rig.Orient(Ankle,FQuat::Slerp(Rig.World(Ankle).GetRotation(),Twist*Feet.Sole[Left?0:1],Lock));
        }
        if(Supported>=0 && HoldWeight[ContactHand]>.01f)
        {
            // Keep the planted wrist on its world anchor through torso filtering.
            const int I=ContactHand;
            const double Lock=FMath::SmoothStep(0.,.16,Supported)*FMath::SmoothStep(.55,1.,double(HoldWeight[I]));
            Rig.Reach(Rig.Bone(I?"hand_r":"hand_l"),HoldPoint[I],FVector(I?-.95:.95,-.55,.15),Lock,true);
        }
        if(!Balance.Grounded && Balance.Knee && !Snapshot.Drop)
        {
            StartFeet[0]=Rig.World(Rig.Bone("foot_l"))*Feet.Frame;
            StartFeet[1]=Rig.World(Rig.Bone("foot_r"))*Feet.Frame;
            KneePose.SetNum(Out.Pose.GetNumBones());
            for(auto I:Out.Pose.ForEachBoneIndex()) KneePose[I.GetInt()]=Out.Pose[I];
        }
        if(!Falling && (Snapshot.Time>=0 || Balance.Grounded || JogWeight>.01f))
        {
            Swap(PriorPose,HandoffPose);
            HandoffPose.SetNum(Out.Pose.GetNumBones());
            for(auto I:Out.Pose.ForEachBoneIndex()) HandoffPose[I.GetInt()]=Out.Pose[I];
        }
        return true;
    }
};
}

FAnimInstanceProxy* URangePose::CreateAnimInstanceProxy(){return new FRangeProxy(this);}
