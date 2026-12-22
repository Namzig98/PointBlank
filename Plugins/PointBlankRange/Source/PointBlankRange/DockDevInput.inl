namespace DockDev
{
bool Handle(ADock04Controller& PC,ADock04State& S,const FInputKeyEventArgs& Event)
{
    if (CombatLab::Active(S.GetWorld())) return CombatLab::Input(PC,S,Event);
    const FKey K=Event.Key;
    const bool Press=Event.Event==IE_Pressed;
    if (K==EKeys::F5)
    {
        if (Press && S.GetWorld()->NextURL.IsEmpty() && !PC.AccountSlot.IsEmpty())
        {
            PC.GetGameInstance()->GetSubsystem<UDockManifest>()->Outbound.Add(PC.AccountSlot,3);
            S.GetWorld()->ServerTravel(FString(TEXT("/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Expedition"))+HQ::Job(6).Options,true);
        }
        return true;
    }
    if (S.Outcome || S.bLeaving) return false;
    if (K==EKeys::F7) { if (Press) S.bDevPanel=false; return false; }
    if (K==EKeys::F8)
    {
        if (Press) { S.bDevPanel=!S.bDevPanel; DockUI().Visible=false; }
        return true;
    }
    if (!S.bDevPanel) return false;
    const FKey Keys[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    for (int I=0;I<10;++I)
        if (K==Keys[I])
        {
            if (Press) S.DevAction(PC,I>=1 && I<=3 && PC.IsInputKeyDown(EKeys::LeftShift)?I+11:I);
            return true;
        }
    if (K==EKeys::Insert || K==EKeys::End || K==EKeys::Delete)
    {
        if (Press) S.DevAction(PC,K==EKeys::Insert?10:K==EKeys::End?11:15);
        return true;
    }
    if (K==EKeys::Enter || K==EKeys::BackSpace || K==EKeys::Home)
    {
        if (Press && K==EKeys::Enter) Save();
        if (Press && K==EKeys::Home) Poll(true);
        if (Press && K==EKeys::BackSpace) { Values()=FTuning{}; Status()=TEXT("Defaults pending save"); }
        return true;
    }
    if (K!=EKeys::Up && K!=EKeys::Down && K!=EKeys::Left && K!=EKeys::Right) return false;
    if (Press || Event.Event==IE_Repeat)
    {
        if (K==EKeys::Up || K==EKeys::Down) S.DevRow=(S.DevRow+(K==EKeys::Up?Count-1:1))%Count;
        else Adjust(S.DevRow,K==EKeys::Right?1:-1);
    }
    return true;
}
}
