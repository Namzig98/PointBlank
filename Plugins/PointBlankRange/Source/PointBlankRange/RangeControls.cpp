#include "PointBlankRange.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Canvas.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void ARangeShooter::ToggleDuel()
{
    Duel=!Duel;
    for(ARangeDummy* D:Targets)
        if(IsValid(D)){D->Engaged=Duel && D->NeedCover; if(!Duel) D->ReportIn=-1;}
}

void ARangeShooter::Tick(float Delta)
{
    Super::Tick(Delta);
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC || !PC->IsLocalController()) return;
    SinceShot+=Delta;
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("PostureCheck"))){CheckPosture(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("PlayerBodyCheck"))){CheckPlayerBody(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("WeaponCheck"))){CheckWeapons(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("MovementCheck"))){CheckMovement(Delta);return;}
    auto Press=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    if(TestStage && (FParse::Param(FCommandLine::Get(),TEXT("DragCheck")) || FParse::Param(FCommandLine::Get(),TEXT("ProneCheck")))){CheckDrag(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("TransferCheck"))){CheckTransfer(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("LimbCheck"))){CheckLimbs(Delta);return;}
    if(TestStage && (FParse::Param(FCommandLine::Get(),TEXT("BurstCheck")) || FParse::Param(FCommandLine::Get(),TEXT("HeadFollowCheck")))){CheckBurst(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("CriticalCheck"))){CheckCritical(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("RegionCheck"))){CheckRegions(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("GroundHitCheck")))
    {
        extern void CheckGroundHits(ARangeShooter&,float);
        CheckGroundHits(*this,Delta);
        return;
    }
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("BuckleCheck"))){CheckBuckle(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("StrideCheck"))){CheckStride(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("BayCheck"))){CheckBays(Delta);return;}
    const bool CheckView=TestStage && FParse::Param(FCommandLine::Get(),TEXT("CharacterViewCheck"));
    if(CheckView) CheckCharacterView(Delta);
    if(!TestStage || CheckView)
    {
        if(Press(EKeys::Tab))
        {
            EndInspection();
            Picker=!Picker;
            ResetMovement();
            Flash->SetIntensity(0);
        }
        if(Press(EKeys::Z)){EnterBay(Bay==1?9:Bay-1);return;}
        if(Press(EKeys::X)){EnterBay(Bay==9?1:Bay+1);return;}
        if(Picker)
        {
            const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
            for(int I=0;I<9;++I) if(Press(Keys[I])){EnterBay(I+1);break;}
            return;
        }
    }
    if(Bay==7 && Press(EKeys::K))
    {
        if(Inspection.Active) EndInspection();
        else Inspection.Active=true;
    }
    if(Inspection.Active && Press(EKeys::J)) Inspection.Raw=!Inspection.Raw;
    const bool CheckReset=TestStage && FParse::Param(FCommandLine::Get(),TEXT("QuickResetCheck"));
    if(CheckReset)
    {
        TestTime+=Delta;
        auto Cross=[&](float At){return TestTime>=At && TestTime-Delta<At;};
        auto Send=[&](FKey Key,EInputEvent Event){
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,Event,Event==IE_Pressed?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        if(Cross(.1f)) Send(EKeys::V,IE_Pressed);
        if(Cross(.2f)){Send(EKeys::V,IE_Released);ensureAlways(ReloadAge>=0);}
        if(Cross(.3f)){Shots=1;Ammo[Caliber]=0;Send(EKeys::F5,IE_Pressed);}
        if(Cross(.4f)) Send(EKeys::F5,IE_Released);
        if(TestTime>.5f)
        {
            ensureAlways(!Shots && Ammo[Caliber]==Capacity() && ReloadAge<0 && Targets.Num()==(Bay==8?3:1));
            TestTime=0;
            if(++TestStage>6) PC->ConsoleCommand(TEXT("quit"));
        }
    }
    if(Press(EKeys::R) || Press(EKeys::V)) StartReload(Press(EKeys::V));
    using EPosture=FRangeMovement::EPosture;
    if(Press(EKeys::C)||Press(EKeys::LeftControl)) Locomotion.Toggle(EPosture::Crouched);
    Zoom=ReloadAge<0 && !Locomotion.LookingBack && Locomotion.Glance==0 && PC->IsInputKeyDown(EKeys::RightMouseButton);
    float DX,DY;
    PC->GetInputMouseDelta(DX,DY);
    if(Inspection.Active)
    {
        if(PC->IsInputKeyDown(EKeys::MiddleMouseButton))
        {
            Inspection.Azimuth=FRotator::NormalizeAxis(Inspection.Azimuth-DX*.34);
            Inspection.Elevation=FMath::Clamp(Inspection.Elevation-DY*.28,-8.,75.);
            DX=DY=0;
        }
        const int Wheel=int(Press(EKeys::MouseScrollDown))-int(Press(EKeys::MouseScrollUp));
        Inspection.Distance=FMath::Clamp(Inspection.Distance+Wheel*28.,145.,475.);
    }
    const float Sens=Zoom?.055f:.12f;
    Aim.Yaw=FRotator::NormalizeAxis(Aim.Yaw+DX*Sens);
    Aim.Pitch=FMath::Clamp(Aim.Pitch+DY*Sens,-89.,89.);
    if(!TestStage || CheckView)
    {
        const int Forward=int(PC->IsInputKeyDown(EKeys::W))-int(PC->IsInputKeyDown(EKeys::S));
        const int Right=int(PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::E))-
            int(PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Q));
        MovePlayer(FVector(Forward,Right,0),PC->IsInputKeyDown(EKeys::LeftShift),Delta);
    }
    if(Press(EKeys::One)) Select(0);
    if(Press(EKeys::Two)) Select(1);
    if(Press(EKeys::Three)) Select(2);
    if(Press(EKeys::T)) ToggleDuel();
    if(Bay==9 && Press(EKeys::B)){ShowBack=!ShowBack;ResetTargets();Aim=StartAim();return;}
    if((Bay==5 || Bay==8) && Press(EKeys::B)) ToggleRail();
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("SupportCheck"))){CheckSupport(Delta);return;}
    if(Press(EKeys::G)) Armor=!Armor;
    if(Press(EKeys::F))
    {
        if(AutoReact){AutoReact=false;Collapse=false;}
        else if(!Collapse) Collapse=true;
        else {AutoReact=true;Collapse=false;}
    }
    if(Press(EKeys::F5))
    {
        EndInspection();
        const double Start=FPlatformTime::Seconds();
        ResetMovement();
        SetActorLocation(FVector(0,0,163));
        ResetTargets();
        Aim=StartAim();
        UE_LOG(LogTemp,Display,TEXT("Quick reset bay=%d targets=%d %.2f ms"),Bay,Targets.Num(),1000.*(FPlatformTime::Seconds()-Start));
    }
    if(Press(EKeys::LeftBracket)||Press(EKeys::RightBracket))
    {
        Power=FMath::Clamp(Power+(Press(EKeys::LeftBracket)?-.1f:.1f),.1f,3.f);
        for(int I=0;I<3;++I)
        {
            auto& P=Recoil->Calibers->Profiles[I];
            P=GetDefault<UCombatCalibers>()->Profiles[I];
            P.Kick*=Power;
            P.Rotation=P.Rotation*Power;
            P.Impulse*=Power;
            P.Twist*=Power;
        }
    }
    View->SetRelativeRotation(Aim+Recoil->CameraOffset);
    UpdatePlayerBody(Delta);
    PoseWeapon(Delta);
    if(Inspection.Active) PresentCharacter();
    if(Locomotion.Glance==0 && (Press(EKeys::LeftMouseButton)||(RangeWeapons::Slots[Caliber].RepeatSeconds>0 && PC->IsInputKeyDown(EKeys::LeftMouseButton) && SinceShot>RangeWeapons::Slots[Caliber].RepeatSeconds))) Fire();
    if(CheckReset || CheckView) return;
    if(Bay==8) Coordinate(Delta);
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("BraceCheck"))){CheckBrace(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("TravelCheck")))
    {
        TestTime+=Delta;
        auto* D=Targets[0].Get();
        auto Shoot=[&](FVector Target){
            Aim=(Target-View->GetComponentLocation()).Rotation();
            View->SetRelativeRotation(Aim);
            Fire();
        };
        AutoReact=false;
        Collapse=true;
        Duel=TestStage==2;
        if(TestTime>=.65f && TestTime-Delta<.65f)
        {
            Select(1);
            if(TestStage==2) Shoot(D->GetActorLocation()+D->GetActorRightVector()*65+FVector(0,0,115));
            else Shoot(D->Body->GetSocketLocation(TestStage==1?"spine_04":TestStage==3?"spine_01":"head"));
        }
        if(TestStage==2 && D->RunSpeed>135 && D->Motion.Time<0 && D->Reaction->State!=ECombatReaction::Collapsed)
            Shoot(D->Body->GetSocketLocation("spine_04"));
        Aim=FRotator(-10.,-25.641,0);
        View->SetFieldOfView(69);
        if(D->FallAge>=0 && D->FallAge<Delta)
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Handoff%d.png"),TestStage),true,false);
        if(D->FallAge>=.21f && D->FallAge-Delta<.21f)
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("After%d.png"),TestStage),true,false);
        if(TestTime>4)
        {
            UE_LOG(LogTemp,Display,TEXT("Landed %d motion=%.1f pelvis=%s"),TestStage,D->TravelDistance,*D->Body->GetSocketLocation("pelvis").ToCompactString());
            if(TestStage>=4){PC->ConsoleCommand(TEXT("quit"));return;}
            ResetTargets();
            TestTime=0;
            ++TestStage;
        }
        return;
    }

    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("TakeCheck")))
    {
        TestTime+=Delta;
        Duel=false;
        AutoReact=TestStage==3;
        const FName Bones[]={"spine_04","spine_01","head","upperarm_l","upperarm_r","calf_l","calf_r"};
        auto* D=Targets[0].Get();
        if(TestTime>=.6f && TestTime-Delta<.6f)
        {
            Select(1);
            Aim=(D->Body->GetSocketLocation(Bones[TestStage-1])-View->GetComponentLocation()).Rotation();
            View->SetRelativeRotation(Aim);
            Fire();
        }
        Aim=FRotator(-7.,-25.641,0);
        View->SetFieldOfView(54);
        for(float T:{.25f,.73f,1.09f})
        {
            if(TestTime<T+.6f || TestTime-Delta>=T+.6f) continue;
            const auto& M=D->Motion;
            UE_LOG(LogTemp,Display,TEXT("Take %d t=%.2f zone=%d side=%.0f pose=%s"),TestStage,T,int(M.Zone),M.Side,*D->Body->GetSocketTransform("head",RTS_Component).GetLocation().ToCompactString());
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Take%d_%d.png"),TestStage,FMath::RoundToInt(T*100)),true,false);
        }
        if(TestTime>2.6f)
        {
            if(TestStage>=7) {PC->ConsoleCommand(TEXT("quit"));return;}
            ResetTargets();
            TestTime=0;
            ++TestStage;
        }
        return;
    }
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("MomentumCheck"))){CheckMomentum(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("PolishCheck"))){CheckPolish(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("SquadCheck"))){CheckSquad(Delta);return;}
    Flash->SetIntensity(SinceShot<.045f?4500:0);
    if(TestStage && (FParse::Param(FCommandLine::Get(),TEXT("EngagementCheck")) || FParse::Param(FCommandLine::Get(),TEXT("SurvivalCheck")))){CheckEngagement(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("ObstacleCheck"))){CheckObstacles(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("DynamicCheck"))){CheckDynamic(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("CrawlCheck"))){CheckCrawl(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("RecoveryCheck"))){CheckRecovery(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("LegCheck"))){CheckLegs(Delta);return;}
    if(TestStage && FParse::Param(FCommandLine::Get(),TEXT("FunctionCheck"))){CheckFunction(Delta);return;}
    if(TestStage && Targets.Num()==3)
    {
        TestTime+=Delta;
        auto Cross=[&](float At){return TestTime>=At && TestTime-Delta<At;};
        if(TestStage==1)
        {
            Aim=FRotator(-2.6,-25.641,0);
            View->SetRelativeRotation(Aim);
            View->SetFieldOfView(60);
            if(TestTime<2.f) return;
            Fire();
            TestTime=0;
            ++TestStage;
            return;
        }
        View->SetFieldOfView(60);
        if(TestStage==2)
        {
            Aim.Pitch=-7.;
            if(Cross(.27f)) FScreenshotRequest::RequestScreenshot(TEXT("Reel.png"),true,false);
            if(Cross(.8f)) FScreenshotRequest::RequestScreenshot(TEXT("Guard.png"),true,false);
            if(Cross(2.12f)) FScreenshotRequest::RequestScreenshot(TEXT("Down.png"),true,false);
        }
        if(TestStage>=4 && TestStage<=6 && Cross(.75f))
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Zone%d.png"),TestStage),true,false);
        if(TestStage==6 && Cross(.96f))
        {
            Aim=(Targets[0]->Body->GetSocketLocation("spine_05")-View->GetComponentLocation()).Rotation();
            View->SetRelativeRotation(Aim);
            Fire();
        }
        if(TestTime<2.32f) return;
        TestTime=0;
        if(TestStage>=7){PC->ConsoleCommand(TEXT("quit"));return;}
        if(TestStage==2) ResetTargets();
        else
        {
            const FName Point=TestStage==3?"upperarm_r":TestStage==4?"calf_l":TestStage==5?"pelvis":"head";
            const FVector Target=Targets[0]->Body->GetSocketLocation(Point);
            Aim=(Target-View->GetComponentLocation()).Rotation();
            View->SetRelativeRotation(Aim);
            AutoReact=(TestStage==6);
            Fire();
        }
        ++TestStage;
    }

}
void ARangeDisplay::DrawHUD()
{
    Super::DrawHUD();
    auto* S=Cast<ARangeShooter>(GetOwningPawn());
    if(!S || !Canvas) return;
    const float W=Canvas->SizeX,H=Canvas->SizeY,X=W*.5f,Y=H*.5f;
    const float K=FMath::Min(W/1280.f,H/720.f);
    const FLinearColor Ink(.009f,.018f,.028f,.9f),Paper(.88f,.94f,1),Amber(1,.41f,.09f),Grey(.5f,.65f,.72f);
    auto Txt=[&](FString Str,float L,float T,float Size,FLinearColor C){
        DrawText(Str,C,L,T,GEngine->GetMediumFont(),K*Size,false);
    };
    if(S->Inspection.Active)
    {
        DrawRect(Ink,24*K,24*K,370*K,60*K);
        DrawRect(Amber,24*K,24*K,4*K,60*K);
        Txt(S->Inspection.Raw?TEXT("LOCAL   /   RAW FIRST-PERSON MESHES"):TEXT("LOCAL   /   CHARACTER VIEW"),42*K,33*K,1.f,Amber);
        Txt(FString::Printf(TEXT("07   SOLO COVER      %.0f cm/s"),S->Locomotion.Velocity.Size2D()),42*K,56*K,.95f,Paper);
        DrawRect(Ink,0,H-44*K,W,44*K);
        Txt(TEXT("K   First person      MMB drag   Orbit      Wheel   Zoom      J   Switch mesh view      3   Rifle"),30*K,H-32*K,1.f,Paper);
        return;
    }
    DrawRect(Ink,24*K,24*K,325*K,90*K);
    DrawRect(Amber,24*K,24*K,4*K,90*K);
    Txt(FString::Printf(TEXT("0%d   /   %s"),S->Bay,S->BayName(S->Bay)),44*K,34*K,1.05f,Amber);
    Txt(S->Caliber==0?TEXT("9 x 19     /    SEMI"):S->Caliber==1?TEXT("5.56 x 45    /    AUTO"):TEXT("7.62 x 39    /    AUTO"),44*K,57*K,1.35f,Paper);
    Txt(FString::Printf(TEXT("POWER  %.1fx     ARMOR  %s     %s"),S->Power,S->Armor?TEXT("ON"):TEXT("OFF"),S->AutoReact?TEXT("AUTO"):S->Collapse?TEXT("DROP"):TEXT("RECOVER")),44*K,87*K,.93f,Grey);
    DrawRect(Ink,W-288*K,24*K,264*K,73*K);
    Txt(FString::Printf(TEXT("HITS   %02d    /    %02d   SHOTS"),S->Hits,S->Shots),W-270*K,35*K,1.12f,Paper);
    Txt(S->Result,W-270*K,64*K,1.05f,S->LastHit?Amber:Grey);
    if(S->Focus.IsValid())
    {
        const auto* D=S->Focus.Get();
        const auto& F=D->Function;
        if(S->Bay==3)
        {
            DrawRect(Ink,W-288*K,206*K,264*K,65*K);
            const FString Control=D->DroppedGun?TEXT("PISTOL DROPPED"):D->Transfer>=0?TEXT("SWITCHING HANDS"):F.Hand?FString::Printf(TEXT("%s   /   SWAY %.1f deg"),F.Hand>0?TEXT("LEFT HAND"):TEXT("RIGHT HAND"),F.Sway()):FString(TEXT("NO GRIP"));
            Txt(Control,W-270*K,216*K,.92f,Amber);
            const FString Pace=F.Hand?FString::Printf(TEXT("BASE INTERVAL    %.2f s"),F.Interval()):FString(TEXT("CANNOT FIRE"));
            Txt(Pace,W-270*K,240*K,.94f,Paper);
        }
        const bool Down=D->Motion.Drop || D->Reaction->State==ECombatReaction::Collapsed;
        const bool Supported=D->SupportAge>=0 && D->FallAge<0;
        const TCHAR* Mode=D->DeadLeg() && D->Moving && !Down?TEXT("DRAGGING LEG"):(D->DroppedGun || D->DeadLeg()) && D->Hiding && !Down?TEXT("HIDDEN"):D->DroppedGun && D->Moving && !Down?TEXT("FLEEING"):D->DroppedGun && !Down?TEXT("DISARMED"):D->Transfer>=0 && !Down?TEXT("HANDOFF"):D->Dead?TEXT("DEAD"):D->Motion.Critical!=ERangeCritical::None && D->FallAge<0?TEXT("CRITICAL"):Supported?TEXT("BRACED"):Down?TEXT("DOWN"):!F.Hand?TEXT("DISARMED"):!S->Duel?TEXT("PASSIVE"):D->ShotAge<.31f?TEXT("FIRING"):D->SinceImpact<D->ResumeTime()?TEXT("RECOVERING"):D->Ready<.98f?TEXT("ALERT"):F.Hand>0?TEXT("LEFT HAND"):TEXT("RIGHT HAND");
        DrawRect(Ink,W-288*K,101*K,264*K,101*K);
        Txt(FString::Printf(TEXT("0%d    %s    /    %d FIRED"),S->Targets.IndexOfByKey(D)+1,Mode,D->Fired),W-270*K,110*K,1.f,Amber);
        Txt(FString::Printf(TEXT("ARM     L  %3.0f%%      R  %3.0f%%"),100*F.LeftArm,100*F.RightArm),W-270*K,133*K,1.f,Paper);
        Txt(FString::Printf(TEXT("LEG     L  %3.0f%%      R  %3.0f%%"),100*F.LeftLeg,100*F.RightLeg),W-270*K,154*K,1.f,Paper);
        Txt(D->Motion.Critical!=ERangeCritical::None?D->CriticalStatus():Supported?(D->SupportAge>D->SupportDuration*.31f?TEXT("PUSHING UP"):TEXT("LEANING ON COVER")):Down?TEXT("DOWN"):D->Retreating?TEXT("DUCKING BACK"):D->RoundsLeft>0?TEXT("PEEKING"):D->Moving?TEXT("SEEKING COVER"):D->Hiding?TEXT("IN COVER"):D->Relocate>.95f?TEXT("PEEKING"):D->Stance.Label(),W-270*K,177*K,.88f,Grey);
    }
    if(S->Support.IsValid() && S->Runner.IsValid())
    {
        DrawRect(Ink,24*K,119*K,325*K,32*K);
        const auto* A=S->Support.Get();
        const auto* B=S->Runner.Get();
        Txt(FString::Printf(TEXT("0%d  %s      0%d  %s"),S->Targets.IndexOfByKey(A)+1,
            A->Fired>S->StartShots?TEXT("COVERING"):TEXT("AIMING"),S->Targets.IndexOfByKey(B)+1,
            !S->Launched?TEXT("HOLDING"):B->Moving?(S->Destination.Y<B->GetActorLocation().Y?TEXT("FLANK LEFT"):TEXT("FLANK RIGHT")):TEXT("IN POSITION")),42*K,126*K,1.f,Amber);
    }
    // Show a short directional cue only for shots outside the view.
    for(ARangeDummy* Gun:S->Targets)
    {
        if(!IsValid(Gun) || Gun->ShotAge>.25f) continue;
        const FVector Sight=Gun->GetActorLocation()-S->View->GetComponentLocation();
        const double Bearing=FMath::FindDeltaAngleDegrees(S->View->GetComponentRotation().Yaw,Sight.Rotation().Yaw);
        if(FMath::Abs(Bearing)<S->View->FieldOfView*.5) continue;
        const float Sign=Bearing<0?-1.f:1.f;
        const float Tip=Sign<0?24*K:W-24*K;
        FLinearColor Cue=Amber;
        Cue.A=1-Gun->ShotAge*4;
        for(int Side:{-1,1}) DrawLine(Tip,Y,Tip-Sign*13*K,Y+Side*13*K,Cue,3*K);
    }
    DrawRect(Ink,0,H-76*K,W,76*K);
    Txt(TEXT("TAB   RANGES      Z / X   PREV / NEXT"),30*K,H-63*K,1.f,Amber);
    Txt(S->BayHint(S->Bay),364*K,H-63*K,1.f,Paper);
    if(S->Bay==7) Txt(TEXT("K   CHARACTER VIEW"),W-214*K,H-63*K,1.f,Amber);
    Txt(TEXT("WASD Move   Shift Jog   C/Ctrl Crouch   LMB Fire   RMB Aim   R Reload   V Preview   1/2/3 Weapon   [ ] Power   G Armor   F Reaction   T Duel   F5 Reset"),30*K,H-33*K,.87f,Grey);
    if(!S->TestStage || FParse::Param(FCommandLine::Get(),TEXT("WeaponCheck")))
    {
        DrawRect(Ink,W-248*K,H-129*K,224*K,42*K);
        const TCHAR* Name=S->ReloadAge>=0?TEXT("RELOADING"):!S->Ammo[S->Caliber]?TEXT("R  RELOAD"):S->Caliber==0?TEXT("PISTOL"):S->Caliber==1?TEXT("CARBINE"):TEXT("RIFLE");
        Txt(Name,W-234*K,H-117*K,1.f,Paper);
        Txt(FString::Printf(TEXT("%02d / %02d"),S->Ammo[S->Caliber],S->Capacity()),W-117*K,H-118*K,1.12f,Amber);
        if(S->ReloadAge>=0) DrawRect(Amber,W-248*K,H-90*K,224*K*S->ReloadAge/S->ReloadDuration(),3*K);
    }
    if(S->Bay<=5 && S->Targets.Num()==1 && IsValid(S->Targets[0]))
    {
        const auto* D=S->Targets[0].Get();
        if(S->Bay==2 && D->Motion.EntrySpeed>0)
        {
            DrawRect(Ink,24*K,155*K,325*K,34*K);
            Txt(FString::Printf(TEXT("HIT   %.1f m/s     STEPS   %d     %s"),D->Motion.EntrySpeed*.01,D->CatchSteps,
                D->Stance.GiveWay>0?D->Stance.Label():D->Motion.Drop?(D->Motion.Zone==ERangeZone::Head?TEXT("DROP"):TEXT("TRIP")):D->Motion.Time<0?(D->Function.Limp()>.05f?TEXT("LIMP"):TEXT("RECOVERED")):TEXT("CATCH")),44*K,164*K,.93f,Amber);
        }
        DrawRect(Ink,24*K,118*K,325*K,34*K);
        Txt(FString::Printf(TEXT("STUMBLE   %.0f cm      RUN   %.1f m/s"),D->TravelDistance,D->RunSpeed*.01),44*K,127*K,.93f,Paper);
    }
    if(S->Bay==9 && !S->Picker && S->Targets.Num()==1 && PlayerOwner && (PlayerOwner->IsInputKeyDown(EKeys::H) || (S->TestStage && S->TestTime<.74f)))
    {
        const auto* D=S->Targets[0].Get();
        auto Mark=[&](FVector Pos,const TCHAR* Caption)
        {
            const FVector P=Project(Pos);
            if(P.Z<=0) return;
            DrawRect(Amber,P.X-2*K,P.Y-2*K,4*K,4*K);
            DrawLine(P.X+6*K,P.Y,P.X+65*K,P.Y,Amber,1.f);
            Txt(Caption,P.X+70*K,P.Y-8*K,.9f,Paper);
        };
        auto At=[&](FName N){return D->Body->GetSocketLocation(N);};
        if(S->ShowBack)
        {
            Mark(At("spine_04"),TEXT("UPPER SPINE"));
            Mark(At("spine_02"),TEXT("LOWER SPINE"));
        }
        else Mark(D->HeartCenter(),TEXT("HEART"));
        Mark(FMath::Lerp(At("neck_01"),At("head"),.32),TEXT("NECK"));
        Mark(At("head")+FVector(0,0,6),TEXT("HEAD"));
        const FHitResult AimHit=S->CrosshairTrace();
        if(AimHit.GetComponent()==D->Body)
        {
            const auto Part=D->RegionAt(AimHit);
            DrawRect(Ink,W-288*K,213*K,264*K,59*K);
            Txt(FString::Printf(TEXT("AIM   /   %s"),FRegionProfile::Get(Part).Name),W-270*K,220*K,1.f,Amber);
            Txt(FString::Printf(TEXT("%s   /   %.0f%% INJURY"),*AimHit.BoneName.ToString().ToUpper(),100.*D->Injuries.At(Part)),
                W-270*K,244*K,.88f,Paper);
        }
    }
    if(S->Picker)
    {
        const float Left=X-455*K,Top=Y-260*K;
        DrawRect(FLinearColor(0,0,0,.55f),0,0,W,H);
        DrawRect(Ink,Left,Top,910*K,520*K);
        Txt(TEXT("POINTBLANK    /    SELECT RANGE"),Left+24*K,Top+22*K,1.25f,Amber);
        Txt(TEXT("1 - 9   Select      TAB   Close"),Left+652*K,Top+26*K,1.f,Grey);
        for(int N=1;N<=9;++N)
        {
            const float Row=Top+(60+50*(N-1))*K;
            if(N==S->Bay) DrawRect(FLinearColor(.034f,.064f,.092f,.98f),Left+12*K,Row,886*K,46*K);
            Txt(FString::Printf(TEXT("%d"),N),Left+24*K,Row+13*K,1.15f,Amber);
            Txt(S->BayName(N),Left+64*K,Row+13*K,1.06f,Paper);
            Txt(S->BayHint(N),Left+285*K,Row+13*K,.98f,Grey);
        }
        return;
    }
    for(int I:{-1,1})
    {
        if(S->Sight>.65f || S->ReloadAge>=0 || S->Locomotion.Glance>0) break;
        DrawLine(X+I*4*K,Y,X+I*10*K,Y,Paper,1.6f*K);
        DrawLine(X,Y+I*4*K,X,Y+I*10*K,Paper,1.6f*K);
        if(S->LastHit && S->SinceShot<.16f)
            for(int J:{-1,1}) DrawLine(X+I*7*K,Y+J*7*K,X+I*14*K,Y+J*14*K,Amber,2*K);
    }
}







































