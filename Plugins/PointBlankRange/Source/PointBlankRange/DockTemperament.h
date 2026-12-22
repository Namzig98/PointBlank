#pragma once
#include "CoreMinimal.h"

// Authority only. This changes choices and timing, never sight, aim or damage.
struct FGuardTemperament
{
private:
    enum class EType : uint8 { Nervous, Hothead, Protective, Cautious };
    struct FTraits
    {
        const TCHAR* Label;
        float CalmNerve, Delay, Rest, Flank, Shelter, Patrol;
        int Shots;
    };
    EType Type=EType::Cautious;
    float Stress=0;
    bool bShaken=false;

    const FTraits& Traits() const
    {
        //                         nerve  delay  rest   flank  cover  patrol  shots
        static constexpr FTraits Profiles[]={
            {TEXT("Nervous"),      .34f, .34f, 1.90f, .04f, .43f,  .10f, 2},
            {TEXT("Hothead"),      .88f, .00f, 1.35f, .12f, .87f,  .35f, 4},
            {TEXT("Protective"),   .74f, .11f, 1.55f, .09f, .68f,  .65f, 3},
            {TEXT("Cautious"),     .54f, .22f, 1.70f, .19f, .54f, 1.05f, 2}
        };
        return Profiles[uint8(Type)];
    }

    void UpdateNerve()
    {
        Nerve=Traits().CalmNerve*(1.f-.72f*Stress);
        // Hysteresis keeps a guard from changing plans on every passing round.
        bShaken=Stress>=(bShaken?.23f:.56f);
    }

public:
    float Nerve=.54f;

    void Init(int32 Seed,int32 Post)
    {
        // All guards on a shift use one seed. Adjacent posts cannot all roll
        // the same disposition, even in the seven-guard solo roster.
        EType Group[]={EType::Nervous,EType::Hothead,EType::Protective,EType::Cautious};
        FRandomStream Draw(Seed^(Post/4));
        for (int32 I=3;I>0;--I) Swap(Group[I],Group[Draw.RandRange(0,I)]);
        Type=Group[Post&3];
        Stress=0;
        UpdateNerve();
    }

    const TCHAR* Name() const { return Traits().Label; }
    const TCHAR* ContactLine() const
    {
        if (bShaken) return TEXT("I can't hold them!");
        switch (Type)
        {
        case EType::Nervous: return TEXT("They've got guns!");
        case EType::Hothead: return TEXT("I see you!");
        case EType::Protective: return TEXT("Get back! I got this!");
        default: return TEXT("Hey! Over here!");
        }
    }
    float StressLevel() const { return Stress; }
    bool Shaken() const { return bShaken; }
    bool Protective() const { return Type==EType::Protective && !bShaken; }

    // Called once for each newly witnessed nearby casualty.
    void WitnessLoss()
    {
        Stress=FMath::Min(1.f,Stress+1.f-.42f*Traits().CalmNerve);
        UpdateNerve();
    }

    void Tick(float Dt,float Pressure)
    {
        // A single distant miss barely registers. Repeated close passes
        // wear down even a hothead. Recover only after pressure subsides.
        const float Calm=Traits().CalmNerve;
        const float Rate=Pressure>.25f ? (Pressure-.25f)*(1.1f-.55f*Calm) :
            Pressure<.1f ? -(.095f+.08f*Calm) : 0.f;
        Stress=FMath::Clamp(Stress+Dt*Rate,0.f,1.f);
        UpdateNerve();
    }

    float Hesitation() const { return Traits().Delay+.30f*Stress; }
    int Burst() const { return bShaken ? FMath::Max(1,Traits().Shots-2) : Traits().Shots; }
    float Pause() const { return Traits().Rest+.62f*Stress; }
    float FlankChance() const { return bShaken ? 0.f : Traits().Flank; }
    float ShelterThreshold() const { return FMath::Max(.30f,Traits().Shelter-.24f*Stress); }
    float PatrolPause() const { return Traits().Patrol; }
};
