namespace DockDev
{
void Check(ADock04State& S)
{
    auto* PC=Cast<ADock04Controller>(S.GetWorld()->GetFirstPlayerController());
    if (!PC || !PC->GetPawn() || PC->AccountSlot.IsEmpty() || S.GetWorld()->TimeSeconds<1) return;
    static int Stage=0;
    auto Key=[&](FKey K){ FInputKeyEventArgs E; E.Key=K; E.Event=IE_Pressed; PC->InputKey(E); };
    auto CountGuards=[&](){ int N=0; for(TActorIterator<ADockGuard> It(S.GetWorld());It;++It) ++N; return N; };
    if (Stage==0)
    {
        Key(EKeys::BackSpace);
        Key(EKeys::Down);
        Key(EKeys::Right);
        Key(EKeys::Enter);
        Key(EKeys::BackSpace);
        Key(EKeys::Home);
        ensureAlways(For(S).Run==360);
        Key(EKeys::Insert);
        Key(EKeys::End);
        ensureAlways(S.bDevFreeze && (PC->Kit&7)==7);
        ensureAlways(HQ::JobCount()==2 && HQ::JobId(0)==5 && HQ::JobId(1)==6);
        Key(EKeys::One);
        Key(EKeys::Two);
        Key(EKeys::Three);
        Key(EKeys::Six);
        ensureAlways(PC->GetPawn()->GetActorLocation().Z>390);
        Key(EKeys::Five);
        ensureAlways(PC->GetPawn()->GetActorLocation().X>1600);
        Values().Drill=8;
        auto* Op=CastChecked<ACoopOperator>(PC->GetPawn());
        ensureAlways(Safes::Interact(S,*PC,*Op,true) && S.DevDrillSeconds==8);
        Key(EKeys::Delete);
        ensureAlways(!Safes::Running(S,NightShift::SafeBox));
        Key(EKeys::Seven);
        Key(EKeys::Four);
        const int Before=CountGuards();
        Key(EKeys::Nine);
        ensureAlways(CountGuards()==Before+1);
        Values().Alarm=3;
        Key(EKeys::Eight);
        ensureAlways(FMath::Abs(S.EscalateAt-S.GetServerWorldTimeSeconds()-3.)<.05);
        Key(EKeys::Home);
        ensureAlways(S.SecurityLevel>=2);
        Key(EKeys::Seven);
        ensureAlways(!S.SecurityLevel && CountGuards()==7 && !S.ClosedRoutes);
        Key(EKeys::F8);
        ensureAlways(!S.bDevPanel);
        Key(EKeys::F8);
        FScreenshotRequest::RequestScreenshot(TEXT("NightDev.png"),true,false);
        ++Stage;
    }
    else if (Stage==1 && S.GetWorld()->TimeSeconds>3)
    {
        Key(EKeys::F5);
        ++Stage;
    }
    else if (Stage==2 && S.GetWorld()->TimeSeconds<3)
    {
        ensureAlways(!S.bDevFreeze && For(S).Run==360 && CountGuards()==7);
        UE_LOG(LogTemp,Display,TEXT("DEV01 verified"));
        ++Stage;
    }
}
}
