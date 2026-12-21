auto DrawTunePanel=[&]()
{
    if (!Tune.Visible || PC->DragItem) return;
    // Stay within the open column between the pack and the vicinity at every zoom.
    const float Fit=FMath::Min(W/1280.f,H/720.f);
    const float PackScale=FPackView::Scale(W,H);
    const float Unit=PC->bPacking?FMath::Min(Fit,1.16f*PackScale):Fit;
    const float X=PC->bPacking?W*.5f+131*PackScale-143*Unit:W*.61f;
    const float Y=H*.5f-196*Unit;
    auto Rect=[&](float A,float B,float D,float E,FLinearColor Tint)
    { ScreenRect(Tint,X+A*Unit,Y+B*Unit,D*Unit,E*Unit); };
    auto Label=[&](float A,float B,const FString& Text,FLinearColor Tint,float Size=16,bool AlignRight=false)
    { RText(X+A*Unit,Y+B*Unit,Text,Tint,Size*Unit,false,AlignRight); };
    Rect(0,0,286,392,FLinearColor(.006f,.009f,.014f,.96f));
    Rect(0,0,286,3,Red);
    Label(14,12,TEXT("UI TUNING"),White,21);
    Label(272,15,Tune.Status,Gold,15,true);
    for (int I=0;I<FDockUI::Count;++I)
    {
        const auto& Field=Tune.Rows[I];
        const bool Active=Tune.Selected==I;
        const float B=48+29*I;
        if (Active)
        {
            Rect(0,B-4,286,27,FLinearColor(.21f,.055f,.02f,.88f));
            Rect(0,B-4,3,27,Gold);
        }
        Label(14,B,Field.Label,Active?White:Muted);
        Rect(141,B+8,76,4,FLinearColor(.09f,.1f,.12f));
        Rect(141,B+8,76.f*(Field.Value-Field.Min)/(Field.Max-Field.Min),4,Active?Gold:Muted);
        Label(272,B,FString::Printf(TEXT("%d%%"),Field.Value),Active?Gold:White,16,true);
    }
    Rect(14,312,258,1,FLinearColor(.15f,.17f,.18f));
    Label(14,321,TEXT("Up / Down   Select       Left / Right   Adjust"),White,14);
    Label(14,344,TEXT("Enter   Save       Backspace   Defaults"),White,14);
    Label(14,367,TEXT("F7   Toggle panel        I   Inventory"),Gold,14);
};
