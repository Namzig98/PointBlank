#pragma once
#include "CoreMinimal.h"
#include "RangeFunction.generated.h"

USTRUCT(BlueprintType)
struct POINTBLANKRANGE_API FRangeFunction
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) float LeftArm=1;
    UPROPERTY(BlueprintReadOnly) float RightArm=1;
    UPROPERTY(BlueprintReadOnly) float LeftLeg=1;
    UPROPERTY(BlueprintReadOnly) float RightLeg=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float MinimumGrip=.28f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float LimbLoss=.44f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float StepBelow=.70f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float LightLimbLoss=.23f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float MediumLimbLoss=.32f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float KneelBelow=.50f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float RiseMinimum=.35f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float SupportMinimum=.55f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float StandWait=3.15f;
    UPROPERTY(BlueprintReadOnly) int32 Hand=-1;
    float Limp() const {return FMath::Clamp((1.f-FMath::Min(LeftLeg,RightLeg))/.62f,0.f,1.f);}
    float Favor() const {return FMath::Clamp((LeftLeg-RightLeg)/.62f,-1.f,1.f);}
    float Grip() const {return Hand==0?0.f:Hand>0?LeftArm:RightArm;}
    // Defaults are gameplay tuning. Keep the original LimbLoss as the
    // heavy profile and scale other profiles with the range power control.
    float ArmStrain() const
    {
        return .55f*(1-RightArm)+.25f*(1-LeftArm)+.20f*(1-Grip())+(Hand>0?.20f:0.f);
    }
    float LegStrain() const {return 1.f-.5f*(LeftLeg+RightLeg);}
    float RaiseRate() const {return 2.25f/(1.f+1.25f*ArmStrain()+.55f*LegStrain());}
    float CaliberLoss(int32 Caliber) const
    {
        return Caliber==0?LightLimbLoss:Caliber==1?MediumLimbLoss:LimbLoss;
    }
    bool Damaged(bool Arm,bool Left,float Loss)
    {
        float& Value=Arm?(Left?LeftArm:RightArm):(Left?LeftLeg:RightLeg);
        Value=FMath::Clamp(Value-Loss,0.f,1.f);
        if(Arm && Grip()<MinimumGrip)
            Hand=RightArm>=MinimumGrip?-1:LeftArm>=MinimumGrip?1:0;
        return !Arm && LeftLeg<.32f && RightLeg<.32f;
    }
    float Interval() const {return .76f+ArmStrain()*1.18f+LegStrain()*.42f;}
    float Sway() const {return .4f+ArmStrain()*6.2f+LegStrain()*2.1f;}
};




