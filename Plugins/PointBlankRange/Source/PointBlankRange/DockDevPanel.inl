if (DockDev::Enabled(*State) && State->bDevPanel)
{
    const float DU=FMath::Min(W/1280.f,H/720.f);
    const float DX=W-369*DU,DY=H*.5f-242*DU;
    auto DBox=[&](float B,float D,FLinearColor Tint){ ScreenRect(Tint,DX,DY+B*DU,348*DU,D*DU); };
    auto DText=[&](float A,float B,const FString& Text,FLinearColor Tint,float Size=15,bool Right=false)
    { RText(DX+A*DU,DY+B*DU,Text,Tint,Size*DU,false,Right); };
    DBox(0,484,FLinearColor(.006f,.009f,.014f,.93f));
    DBox(0,3,Red);
    DText(14,10,TEXT("NIGHT SHIFT   /   DEV"),White,19);
    DText(333,13,TEXT("F8  Hide"),Gold,15,true);
    const TCHAR* Stops[]={TEXT("0   Van"),TEXT("1   Intercom"),TEXT("2   Staff"),TEXT("3   Loading"),TEXT("4   Panel"),TEXT("5   Payroll"),TEXT("6   Upstairs"),TEXT("7   Reset security"),TEXT("8   Alarm"),TEXT("9   Add guard")};
    for (int I=0;I<10;++I) DText(14+164*(I%2),41+(I/2)*20,Stops[I],I>=7?Gold:White);
    DText(14,146,State->bDevFreeze?TEXT("Ins   Resume AI"):TEXT("Ins   Freeze AI"),Gold);
    DText(178,146,TEXT("End   Restock"),Gold);
    DText(14,166,TEXT("Del   Relock safe"),Gold);
    DText(178,166,TEXT("F5   Fresh raid"),Gold);
    DText(14,187,TEXT("Shift + 1 / 2 / 3    Equip weapon"),Muted);
    DBox(213,1,Muted);
    DText(14,218,TEXT("UP / DOWN   Select      LEFT / RIGHT   Tune"),Gold,14);
    for (int I=0;I<DockDev::Count;++I)
    {
        const float RowY=241+19*I;
        if (I==State->DevRow) DBox(RowY,19,FLinearColor(.34f,.034f,.024f,.88f));
        DText(14,RowY,DockDev::Name(I),White);
        DText(126,RowY,DockDev::Settings[I].Unit,Muted,14);
        DText(333,RowY,FString::Printf(TEXT("%.4g"),DockDev::Read(I)),White,15,true);
    }
    DText(14,438,TEXT("Enter   Save     Home   Load     Bksp   Defaults"),White,14);
    DText(14,459,DockDev::Status(),Gold,14);
}
