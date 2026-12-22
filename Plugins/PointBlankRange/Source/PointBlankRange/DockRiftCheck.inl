// -Dock04Check -RiftCheck -DockProfile=Test_... runs on a disposable solo account.
void ADock04State::CheckRift()
{
    if (GetNetMode()!=NM_Standalone || GFrameCounter<=SceneBuiltFrame+1) return;
    auto* PC=Cast<ADock04Controller>(GetWorld()->GetFirstPlayerController());
    auto* Op=PC?Cast<ACoopOperator>(PC->GetPawn()):nullptr;
    if (!Op) return;
    auto View=[&](FVector P,double LookPitch,double Yaw)
    {
        Op->SetActorLocation(P);
        PC->SetControlRotation(FRotator(LookPitch,Yaw,0));
    };
    auto Shot=[](const TCHAR* Name){ FScreenshotRequest::RequestScreenshot(Name,true,false); };
    static int Frame=0;
    ++Frame;
    const bool Miss=FParse::Param(FCommandLine::Get(),TEXT("RiftMiss"));
    const bool Wipe=FParse::Param(FCommandLine::Get(),TEXT("RiftWipe"));
    if (Frame==1)
    {
        TickEscape();
        Progress=23;
        Carrier=Op;
        BonusKind=1;
        bBonusLoaded=true;
        ApplyProgress();
        PC->Health=61;
        Op->Magazines[0]=7;
        View({490,750,92},20,180);
    }
    if (Frame==22) Shot(TEXT("RiftReceiving.png"));
    if (Frame==26) View({12425,350,92},-7,0);
    if (Frame==40) Shot(TEXT("RiftArtifact.png"));
    if (Frame==44)
    {
        PC->ServerUse();
        const float Stamp=RiftStart;
        ensureAlways(InRift() && ExitLocked() && Carrier==Op && !(Progress&8));
        PC->ServerUse();
        ensureAlways(RiftStart==Stamp);
    }
    if (Frame==120) Shot(TEXT("RiftCountingRoom.png"));
    if (Frame==122) View(Dock04::LoadingPoint(),31,8);
    if (Frame==127)
    {
        PC->ServerUse();
        ensureAlways(InRift() && !Carrier && PC->Health==61 && Op->Magazines[0]==7 && CargoValue()==22000);
        PC->ServerUnloadCase();
        ensureAlways(!BonusKind && !bBonusLoaded && CargoValue()==18000);
    }
    if (Frame==131) Shot(TEXT("RiftReveal.png"));
    if (Frame==203) Shot(TEXT("RiftObserver.png"));
    if (Frame==207) View(Dock04::LoadingPoint(),60,-35);
    if (Frame==220) Shot(TEXT("RiftLamp.png"));
    if (Frame==222) View({-1400,0,92},30,4);
    if (Frame==228) Shot(TEXT("RiftYard.png"));
    if (Frame==229) View({-1080,0,92},8,0);
    if (Frame==251) Shot(TEXT("RiftShutter.png"));
    if (Frame==254)
    {
        ensureAlways(bSealed && bDoorApplied && bLabBuilt);
        FCollisionQueryParams Params(SCENE_QUERY_STAT(RiftDoor),false,Op);
        auto Blocked=[&](double Y){return GetWorld()->LineTraceTestByChannel({-125,Y,115},{125,Y,115},ECC_Visibility,Params);};
        ensureAlways(Blocked(0) && !Blocked(1200));
        View({935,235,92},0,0);
    }
    if (Frame==275) Shot(TEXT("RiftSample.png"));
    if (Frame==282)
    {
        PC->ServerPack(uint8(EJob::Specimen),false);
        ensureAlways(BonusKind==3 && HasBonus(Op) && PackLoad(*this,*Op)==6);
        PC->ServerDropShipment();
        ensureAlways(!BonusKind && !HasBonus(Op));
        PC->ServerPack(uint8(EJob::Specimen),false);
        ensureAlways(HasBonus(Op));
        PC->SetPacking(true);
    }
    if (Frame==293) Shot(TEXT("RiftPack.png"));
    if (Frame==297)
    {
        PC->SetPacking(false);
        View(Dock04::LoadingPoint(),25,8);
        PC->ServerUse();
        ensureAlways(bBonusLoaded && CargoValue()==34000);
        PC->ServerDepart();
        ensureAlways(!bLeaving && ExitLocked());
        View({7510,570,232},10,180);
    }
    if (Frame==326) Shot(TEXT("RiftGantry.png"));
    if (Frame==350) View({7230,570,342},0,180);
    if (Frame==355)
    {
        ensureAlways(PC->Health==49 && ExitLocked());
        // Let the next full scan play without modifying the shared timestamp.
        View({6460,570,342},-45,0);
    }
    if (Frame==790) Shot(TEXT("RiftScanning.png"));
    if (Frame==849)
    {
        ensureAlways(InRift() && ReleasedAt>=RiftStart+26 && PC->Health==49);
        View(Dock04::LoadingPoint(),25,8);
        PC->ServerDepart();
        ensureAlways(bLeaving);
        if (Miss) View({-1400,0,92},0,0);
        if (Wipe) Op->Life=2;
        Deadline=.01f;
        TickEscape();
        if (ensureAlways(Outcome==(Wipe?2:Miss?3:1) && PC->Payout==(Wipe||Miss?0:34000) && PC->Health==49 && Op->Magazines[0]==7))
            UE_LOG(LogTemp,Display,TEXT("Rift verified payout=%d outcome=%d"),PC->Payout,Outcome);
    }
    if (Frame==867) PC->ConsoleCommand(TEXT("quit"));
}
