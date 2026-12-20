#pragma once
#include "CaptureTracks.h"

// Each input take starts at the first movement after neutral. Use the
// character's existing response clock so another hit can interrupt it.
struct FRangePerformance
{
    double V[21]={};
    double Weight=0;
    template<int N>
    void Sample(const RangeTakes::FSample (&Track)[N],double Position)
    {
        const double Frame=FMath::Clamp(Position,0.,1.)*(N-1);
        const int A=FMath::Min(N-2,FMath::FloorToInt(Frame));
        for(int I=0;I<21;++I)
            V[I]=FMath::Lerp(double(Track[A].V[I]),double(Track[A+1].V[I]),Frame-A)*.1;
    }
    explicit FRangePerformance(const FRangeMotion& M)
    {
        using namespace RangeTakes;
        const bool Head=M.Zone==ERangeZone::Head;
        const double End=Head?(M.Drop?M.Deadline:.76):M.Drop?FMath::Max(.78,double(M.Deadline)):1.6;
        const double P=M.Time/End;
        switch(M.Zone)
        {
            case ERangeZone::Chest: Sample(ChestShot,P); break;
            case ERangeZone::Belly: Sample(GutShot,P); break;
            case ERangeZone::Head: Sample(Headshot,P); break;
            case ERangeZone::Arm: if(M.Side>0) Sample(LeftArm,P); else Sample(RightArm,P); break;
            case ERangeZone::Leg: if(M.Side>0) Sample(LeftLegShot,P); else Sample(RightLegShot,P); break;
        }
        // Leave the first impulse to the joint springs and physical animation.
        Weight=.74*FMath::SmoothStep(.06,Head?.15:.23,double(M.Time))*
            (M.Drop?1.:1.-FMath::SmoothStep(Head?.58:1.26,Head?1.15:1.79,double(M.Time)));
    }

    template<class RigType>
    void Arms(RigType& Rig,const FRangeFunction& Status,bool Low) const
    {
        for(int K=0;K<2;++K)
        {
            const int J=7+K*7;
            const auto Hand=Rig.Bone(K?"hand_r":"hand_l");
            const auto Shoulder=Rig.Bone(K?"upperarm_r":"upperarm_l");
            if(!Shoulder.IsValid() || !Hand.IsValid()) continue;
            const double Grip=K?Status.RightArm:Status.LeftArm;
            const double Alpha=Weight*FMath::SmoothStep(.18,.72,V[J+6]*.01)*
                (Grip<Status.MinimumGrip?.28:Low?.5:.93);
            if(Alpha<.01) continue;
            const FVector Delta=FVector(V[J],V[J+1],V[J+2]).GetClampedToMaxSize(56.);
            const FVector Bend(V[J+3],V[J+4],V[J+5]);
            const FVector Pole=Bend.GetSafeNormal()+FVector(K?-.52:.52,-.42,-.28);
            const FQuat Rest=Rig.P[Hand].GetRotation();
            Rig.Reach(Hand,Rig.At(Shoulder)+Delta,Pole,Alpha,false);
            // Keep a hanging wrist neutral until the hand crosses the body.
            const double Fold=FMath::SmoothStep(3.,20.,Delta.X*(K?1.:-1.));
            Rig.P[Hand].SetRotation(FQuat::Slerp(Rest,Rig.P[Hand].GetRotation(),Fold));
        }
    }
};

