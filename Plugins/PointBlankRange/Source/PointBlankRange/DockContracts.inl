namespace Contracts
{
constexpr float UploadSeconds=18;
void Build(FDockBuilder& Map)
{
    using namespace Dock04;
    auto Close=[&](double X,double Y,double Width,double Height,const TCHAR* Label)
    {
        Map.Box({X,Y,Height/2},{Width,24,Height},Tin);
        for (double Z=20;Z<Height;Z+=28)
            Map.Box({X,Y,Z},{Width,28,3},Iron,0,false);
        Map.Box({X,Y,170},{Width,32,88},Red,0,false);
        for (double Side:{-1.,1.})
            Map.Sign({X,Y+Side*18,170},90*Side,Label,35,Chalk);
    };
    if (Map.Owner->IsPayroll())
    {
        Close(-1000,-3290,420,310,TEXT("USE FREIGHT"));
        Close(8700,-4400,840,448,TEXT("SIDE ACCESS ONLY"));
        for (int I=-1;I<=1;I+=2)
            Map.Box({10000+I*88.,-6400,1},{10,195,2},Amber,0,false);
    }
    if (Map.Owner->IsWiretap())
    {
        Close(-1000,2490,420,310,TEXT("USE FREIGHT"));
        for (double Side:{-1.,1.})
        {
            Map.Box({Gantry::X+Side*185,Gantry::Y,Gantry::Rise+1},{9,370,2},Amber,0,false);
            Map.Box({Gantry::X,Gantry::Y+Side*185,Gantry::Rise+1},{370,9,2},Amber,0,false);
            Map.Box({Gantry::X,Gantry::Y+Side*238,Gantry::Rise+68},{232,12,64},Deep,0,false);
            Map.Sign({Gantry::X,Gantry::Y+Side*229,Gantry::Rise+68},-90*Side,TEXT("UPLINK"),32,Amber);
        }
    }
}
}

void ADock04State::TickUplink()
{
    if (!HasAuthority() || !IsWiretap() || !(Progress&CodeFound) || (Progress&Delivered) || Outcome) return;
    const float Now=GetServerWorldTimeSeconds();
    if (Now>=Deadline) return;
    for (TActorIterator<ACoopOperator> It(GetWorld());It;++It)
    {
        if (It->Life || !It->GetController() || !Inspection::OnPad(**It)) continue;
        if (UploadStart<0)
        {
            UploadStart=Now;
            for (TActorIterator<ADockGuard> Guard(GetWorld());Guard;++Guard)
                if (!Guard->bDown) Guard->Noise(It->GetActorLocation(),4200,1500,true);
            ForceNetUpdate();
        }
        else if (Now-UploadStart>=Contracts::UploadSeconds)
        {
            Progress|=Delivered;
            UploadStart=-1;
            ForceNetUpdate();
            UE_LOG(LogTemp,Display,TEXT("Wiretap transmission secured"));
        }
        return;
    }
    if (UploadStart>=0) { UploadStart=-1; ForceNetUpdate(); }
}
