namespace CombatLab
{
static void CheckCarbineSpray()
{
    const auto& Profile = *UCombatCalibers::Resolve(nullptr, 1);
    FOperatorRecoil Recoil;
    FVector2D FirstPass[30];
    for (int Pass = 0; Pass < 2; ++Pass)
    {
        for (int I = 0; I < 30; ++I)
        {
            ensureAlways(Recoil.Spray.Next() == I + 1);
            if (!Pass) FirstPass[I] = Recoil.Spray.Offset;
            else ensureAlways(FirstPass[I].Equals(Recoil.Spray.Offset, .0001));
            Recoil.Spray.Begin(Recoil.Spray.Next(), Profile);
            Recoil.Kick(Profile, 0);
            for (int Frame = 0; Frame < 6; ++Frame) Recoil.Advance(1.f / 60);
        }
        Recoil.Advance(.4f);
        ensureAlways(Recoil.Spray.Next() == 1 && Recoil.Spray.Offset.IsNearlyZero());
    }
}

static void CheckCameraResponse()
{
    for (int Slot = 0; Slot < 3; ++Slot)
    {
        auto Profile = *UCombatCalibers::Resolve(nullptr, Slot);
        if (Slot == 0) Profile.Frequency *= 1.55f; // Fast recovery regression
        const double Peak = Profile.Rotation.Pitch * Profile.CameraFraction;
        for (int FPS : {30, 60, 120})
        {
            FOperatorRecoil OperatorSpring;
            FGroundedRecoilSpring Original;
            OperatorSpring.Kick(Profile, .5);
            Original.Kick(Profile, .5);
            ensureAlways(OperatorSpring.Camera().IsZero());
            double MaxStep = 0, Highest = 0;
            for (int Frame = 0; Frame < FPS * 2; ++Frame)
            {
                const double Before = OperatorSpring.Camera().Pitch;
                OperatorSpring.Advance(1.f / FPS);
                Original.Advance(1.f / FPS);
                ensureAlways(OperatorSpring.Weapon().Equals(Original.Weapon()));
                const double CameraPitch = OperatorSpring.Camera().Pitch;
                ensureAlways(CameraPitch >= 0 && CameraPitch <= Peak + 1.e-5);
                MaxStep = FMath::Max(MaxStep, FMath::Abs(CameraPitch - Before));
                Highest = FMath::Max(Highest, CameraPitch);
            }
            ensureAlways(Highest > Peak * .96 && MaxStep < Peak * .75 && OperatorSpring.Camera().IsZero());
            UE_LOG(LogTemp, Display, TEXT("Lab camera slot=%d fps=%d maxStep=%.3f peak=%.3f"), Slot, FPS, MaxStep, Highest);
        }
    }
}

void Check(ADock04State& S)
{
    UWorld* W=S.GetWorld();
    auto* PC=Cast<ADock04Controller>(W->GetFirstPlayerController());
    auto* Op=PC?Cast<ACoopOperator>(PC->GetPawn()):nullptr;
    static int Stage=0;
    static double At=0;
    const double Now=W->GetTimeSeconds();
    if(!Op || !Active(W) || Now<1 || Now<At || Stage>=14) return;
    auto KeyPress=[&](FKey K){ FInputKeyEventArgs E; E.Key=K; E.Event=IE_Pressed; PC->InputKey(E); };
    auto Guards=[&]() { int N=0; for(TActorIterator<ADockGuard> G(W);G;++G) ++N; return N; };
    if(Stage==0)
    {
        CheckCarbineSpray();
        CheckCameraResponse();
        ensureAlways(S.bDevFreeze && Guards()==1 && Op->GearMask()&4);
        KeyPress(EKeys::BackSpace);
        const float Baseline=Defaults.At(Lift,Op->WeaponSlot);
        ensureAlways(Gain(W,Lift,Op->WeaponSlot)==Baseline);
        KeyPress(EKeys::Left);
        UE_LOG(LogTemp,Display,TEXT("Combat adjustment %.7f slot=%d"),Gain(W,Lift,Op->WeaponSlot),Op->WeaponSlot);
        ensureAlways(FMath::IsNearlyEqual(Gain(W,Lift,Op->WeaponSlot),Baseline-.05f,.0001f));
        KeyPress(EKeys::F6);
        ensureAlways(Stock && Gain(W,Lift,Op->WeaponSlot)==Baseline);
        KeyPress(EKeys::F6);
        KeyPress(EKeys::Enter);
        KeyPress(EKeys::BackSpace);
        KeyPress(EKeys::Home);
        ensureAlways(FMath::IsNearlyEqual(Gain(W,Lift,Op->WeaponSlot),Baseline-.05f,.0001f));
        FScreenshotRequest::RequestScreenshot(TEXT("LabLane.png"),true,false);
    }
    if(Stage==1)
    {
        for(TActorIterator<ADockGuard> G(W);G;++G)
            PC->SetControlRotation((G->Body->GetSocketLocation("head")+FVector(0,0,7)-Op->EyePosition()).Rotation());
        Op->DebugFireOnce();
        ensureAlways(Op->ConfirmedHits>Lab.Hits);
        At=Now+2.6;
    }
    if(Stage==2)
    {
        ensureAlways(Guards()==1 && Op->Shots==Lab.Shots && !Lab.ResetAt);
        KeyPress(EKeys::PageDown);
        KeyPress(EKeys::F2);
        ensureAlways(!S.bDevFreeze && Guards()==1 && Lab.Page==1);
        At=Now+.65;
    }
    if(Stage==3)
    {
        if (PC->GuardLine.IsEmpty() && Now<At+1.f) return;
        FScreenshotRequest::RequestScreenshot(TEXT("LabDuel.png"),true,false);
        At=Now+2;
    }
    if(Stage==4)
    {
        for(TActorIterator<ADockGuard> G(W);G;++G)
        {
            UE_LOG(LogTemp,Display,TEXT("Combat duel reports=%d"),G->Reports);
            ensureAlways(G->Reports>0);
            UE_LOG(LogTemp,Display,TEXT("NS11 duel line=%s"),*PC->GuardLine);
            ensureAlways(!PC->GuardLine.IsEmpty());
        }
        KeyPress(EKeys::F3);
        KeyPress(EKeys::Insert);
        KeyPress(EKeys::F4);
        KeyPress(EKeys::F5);
        KeyPress(EKeys::PageDown);
        ensureAlways(S.bDevFreeze && Guards()==7 && Lab.Page==2 && (PC->Kit&16));
        KeyPress(EKeys::F8);
        ensureAlways(!S.bDevPanel);
        KeyPress(EKeys::F8);
        At=Now+.5;
    }
    if(Stage==5)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("LabWarehouse.png"),true,false);
        At=Now+.25;
    }
    const FVector Ear=Op->EyePosition();
    const FVector Along(300,0,0);
    auto Pass=[&](){ PC->CheckFlyby(Ear-Along+FVector(0,65,0),Ear+Along+FVector(0,65,0)); };
    if(Stage==6)
    {
        KeyPress(EKeys::End);
        PC->ServerHeal();
        ensureAlways(!PC->HealEnd);
        Pass();
        ensureAlways(PC->FirePressure>0 && PC->Health==100);
        At=Now+.22;
    }
    if(Stage==7)
    {
        Pass();
        ensureAlways(PC->FirePressure>.6f && PC->Health==100);
        PC->GuardHit(Ear+Along);
        PC->ServerHeal();
        ensureAlways(PC->Health==92 && PC->PlateHitsLeft==3 && PC->HealEnd>0);
        At=Now+.42;
    }
    if(Stage==8)
    {
        PC->GuardHit(Ear+Along);
        ensureAlways(!PC->HealEnd && (PC->Kit&32));
        PC->GuardHit(Ear+Along);
        PC->GuardHit(Ear+Along);
        ensureAlways(PC->Health==68 && !PC->PlateHitsLeft && PC->bPlateHit);
        FScreenshotRequest::RequestScreenshot(TEXT("NS10_Break.png"),true,false);
        At=Now+.42;
    }
    if(Stage==9)
    {
        PC->GuardHit(Ear+Along);
        ensureAlways(PC->Health==56 && !PC->bPlateHit);
        PC->ServerHeal();
        Op->DebugFireOnce();
        At=Now+.45;
    }
    if(Stage==10)
    {
        ensureAlways(!PC->HealEnd && (PC->Kit&32) && PC->Health==56);
        KeyPress(EKeys::H);
        At=Now+1.;
    }
    if(Stage==11)
    {
        const double Finish=PC->HealEnd;
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::H,
            IE_Released,0.f,false,FPlatformTime::Cycles64()));
        Pass();
        ensureAlways(PC->LastFlyby==Now);
        PC->ServerHeal();
        ensureAlways(Finish>Now && PC->HealEnd==Finish && PC->Health==56);
        FScreenshotRequest::RequestScreenshot(TEXT("NS10_Kit.png"),true,false);
        At=Now+1.3;
    }
    if(Stage==12)
    {
        ensureAlways(!PC->HealEnd && !(PC->Kit&32) && PC->Health==100);
        UE_LOG(LogTemp,Display,TEXT("NS10 healed hp=%d pressure=%.3f"),PC->Health,PC->FirePressure);
        At=Now+1.;
    }
    if(Stage==13)
    {
        ensureAlways(PC->FirePressure==0 && PC->Health==100);
        UE_LOG(LogTemp,Display,TEXT("NS10 pressure, four plates, interruption and capped heal verified"));
        PC->Health=1;
        PC->GuardHit(Op->EyePosition()+FVector(300,0,0));
        ensureAlways(Op->Life==1);
        KeyPress(EKeys::F5);
        ensureAlways(!Op->Life && PC->Health==100 && !S.Outcome && Guards()==7);
        UE_LOG(LogTemp,Display,TEXT("Combat lab verified"));
    }
    ++Stage;
}
}
