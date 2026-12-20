#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckLimbs(float Dt)
{
    const bool Arm=TestStage<=3;
    const int Id=(TestStage-1)%3;
    if(TestTime==0)
    {
        if(Bay!=3) EnterBay(3);
        else ResetTargets();
        Select(Id);
        Focus=Targets[0];
        UE_LOG(LogTemp,Display,TEXT("Limb case %d"),TestStage);
    }
    auto* D=Targets[0].Get();
    TestTime+=Dt;
    auto Cross=[&](float At){return TestTime>=At && TestTime-Dt<At;};
    auto& F=D->Function;
    auto& B=D->Stance;
    const int HitsNeeded=Arm?4-Id:Id==0?3:2;
    const float Gap=Arm?3.25f:1.36f;
    const float Last=.65f+Gap*(HitsNeeded-1);
    auto Strike=[&](FName Bone)
    {
        FHitResult H;
        H.TraceStart=View->GetComponentLocation();
        H.BoneName=Bone;
        // Bone origins are the shoulder and knee. Aim mid-segment to keep
        // the original upper-arm and calf calibration cases meaningful.
        const FName EndBone=Bone=="calf_l"?"foot_l":Bone=="calf_r"?"foot_r":Bone=="upperarm_l"?"lowerarm_l":"lowerarm_r";
        H.ImpactPoint=FMath::Lerp(D->Body->GetSocketLocation(Bone),D->Body->GetSocketLocation(EndBone),.5);
        D->NoticeShot(H.TraceStart);
        D->Engaged=true;
        D->Respond(H,Id,false,false,true);
        Result=Bone.ToString().ToUpper();
        ++Shots; ++Hits;
        UE_LOG(LogTemp,Display,TEXT("Limb hit %d.%d arms=%.2f/%.2f legs=%.2f/%.2f hand=%d sway=%.2f pace=%.2f knee=%d ground=%d shotsBack=%d"),
            TestStage,Shots,F.LeftArm,F.RightArm,F.LeftLeg,F.RightLeg,F.Hand,F.Sway(),F.Interval(),B.Knee,B.Grounded,D->Fired);
    };
    for(int I=0;I<HitsNeeded;++I)
    {
        const float At=.65f+Gap*I;
        if(Cross(At)) Strike(Arm?"upperarm_r":"calf_l");
        if(Cross(At+(Arm?2.92f:1.1f)))
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Limb%d_%d.png"),TestStage,I),true,false);
    }
    if(TestStage==3 && (Cross(Last+3.3f) || Cross(Last+3.5f))) Strike("upperarm_l");
    if(TestStage==6 && (Cross(Last+5.7f) || Cross(Last+5.9f))) Strike("calf_r");
    View->SetRelativeRotation(FRotator(-9.,0.,0.));
    View->SetFieldOfView(55);
    if(Cross(Last+5.55f) || Cross(Last+3.2f))
        UE_LOG(LogTemp,Display,TEXT("Limb outcome %d %s hand=%d fired=%d"),TestStage,B.Label(),F.Hand,D->Fired);
    if(TestTime>Last+(TestStage==6?8.3f:TestStage==3?6.9f:Arm?3.24f:5.66f))
    {
        UE_LOG(LogTemp,Display,TEXT("Limb end %d %s hand=%d fired=%d"),TestStage,B.Label(),F.Hand,D->Fired);
        TestTime=0;
        if(++TestStage>6) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
    }
}
