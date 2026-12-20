#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void ARangeShooter::CheckRegions(float Dt)
{
    if(TestTime==0){EnterBay(9);Select(0);}
    TestTime+=Dt;
    auto* D=Targets[0].Get();
    if(TestTime>.38f && TestTime-Dt<=.38f)
        FScreenshotRequest::RequestScreenshot(TEXT("RegionAim.png"),true,false);
    if(TestStage==1 && TestTime>.55f)
    {
        ++TestStage;
        constexpr int Count=int32(ERangePart::Count);
        int Seen[Count]={};
        FHitResult Samples[Count];
        const auto Center=D->Body->GetSocketLocation("pelvis");
        const FVector Up=FVector::UpVector;
        // Real collision queries on the current pose. Never synthesize a
        // region name from the desired aim point.
        for(int Yaw=0;Yaw<360;Yaw+=45)
        {
            const FVector Ray=FRotator(0,Yaw,0).Vector();
            const FVector Across=Up.Cross(Ray);
            for(int X=-60;X<=60;X+=2)
            for(int Z=-100;Z<=100;Z+=2)
            {
                const FVector P=Center+Across*X+Up*Z;
                FHitResult H;
                if(!GetWorld()->LineTraceSingleByChannel(H,P-Ray*150.,P+Ray*150.,ECC_Visibility,FCollisionQueryParams(NAME_None,false)) || H.GetComponent()!=D->Body) continue;
                const int Index=int(D->RegionAt(H));
                if(!Seen[Index]++) Samples[Index]=H;
            }
        }
        int Found=0;
        for(int I=0;I<Count;++I)
        {
            const auto Part=ERangePart(I);
            const auto& Profile=FRegionProfile::Get(Part);
            const FHitResult& H=Samples[I];
            UE_LOG(LogTemp,Display,TEXT("Region scan %s hits=%d bone=%s"),Profile.Name,Seen[I],*H.BoneName.ToString());
            if(!Seen[I]) continue;
            ++Found;
            ensureAlways(D->Body->GetBoneIndex(Profile.Joint)!=INDEX_NONE);
            float Previous=0;
            for(int Id=0;Id<3;++Id)
            {
                FRegionInjuries Model;
                const float Loss=Model.Record(Part,D->Function.CaliberLoss(Id));
                ensureAlways(Loss>Previous && Model.At(Part)==Loss);
                ensureAlways(Model.Record(Part,D->Function.CaliberLoss(Id))>Loss);
                Previous=Loss;
            }
            D->ImpactJoint(H,Profile,1.);
            D->Injuries.Advance(.05);
            for(const auto& J:D->Injuries.Joints)
                ensureAlways(!J.Angle.Offset.ContainsNaN() && J.Angle.Offset.Size()<=17.01);
            D->Injuries=FRegionInjuries();
        }
        UE_LOG(LogTemp,Display,TEXT("Region coverage %d/%d"),Found,Count);
        ensureAlways(Found==Count);
        const FVector AimPoint=D->Body->GetSocketLocation("spine_04");
        View->SetRelativeRotation((AimPoint-View->GetComponentLocation()).Rotation());
        Fire();
        ensureAlways(LastHit);
    }
    if(TestTime>.78f && TestTime-Dt<=.78f) FScreenshotRequest::RequestScreenshot(TEXT("Regions.png"),true,false);
    if(TestTime>1.3f) CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
}
