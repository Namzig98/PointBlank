namespace LabUI=CombatLab;
const auto& Run=LabUI::Lab;
const float Unit=ViewScale;
const float Pad=26*Unit;
auto TextAt=[&](float X,float Y,const FString& Text,FLinearColor Tint,float Size=16,bool AlignRight=false)
{
    RText(Pad+X*Unit,Pad+Y*Unit,Text,Tint,Size*Unit,false,AlignRight);
};
auto RectAt=[&](float X,float Y,float Width,float Height,FLinearColor Tint)
{
    ScreenRect(Tint,Pad+X*Unit,Pad+Y*Unit,Width*Unit,Height*Unit);
};
if (Run.ResetAt>0) Banner(Op->Life?TEXT("DOWN   /   RESETTING"):TEXT("CLEAR   /   RESETTING"),Op->Life?Red:Mint,H*.64f);
if (State->bDevPanel)
{
    const auto Accent=LabUI::Stock?Gold:Mint;
    RectAt(0,0,308,444,FLinearColor(.006f,.01f,.016f,.89f));
    RectAt(0,0,308,3,CombatVermilion);
    TextAt(14,13,TEXT("COMBAT LAB"),CombatCream,21);
    TextAt(294,17,LabUI::Stock?TEXT("F6   STOCK"):TEXT("F6   TUNED"),Accent,16,true);
    TextAt(14,47,Run.Page==0?LabUI::Weapons[Op->WeaponSlot]:Run.Page==1?TEXT("GUARDS"):TEXT("AUDIO"),Gold,18);
    TextAt(294,50,FString::Printf(TEXT("PG UP / DN    %d / 3"),Run.Page+1),Muted,14,true);
    const int First=LabUI::Pages[Run.Page];
    for(int I=First;I<LabUI::Pages[Run.Page+1];++I)
    {
        const auto& Def=LabUI::Knobs[I];
        const float Y=80+(I-First)*28;
        const bool Selected=Run.Row==I-First;
        const float V=LabUI::Gain(GetWorld(),LabUI::EKnob(I),Op->WeaponSlot);
        if(Selected)
        {
            RectAt(0,Y,308,26,FLinearColor(.35f,.045f,.023f,.86f));
            RectAt(0,Y,3,26,CombatVermilion);
        }
        TextAt(14,Y+3,Def.Label,Selected?White:CombatCream);
        RectAt(158,Y+12,77,3,FLinearColor(.13,.15,.17));
        const float Amount=(V-Def.Floor)/(Def.Ceiling-Def.Floor);
        if(Amount>0) RectAt(158,Y+12,77*Amount,3,Accent);
        RectAt(158+77*(LabUI::Defaults.At(LabUI::EKnob(I),Op->WeaponSlot)-Def.Floor)/(Def.Ceiling-Def.Floor),Y+9,1,9,White);
        TextAt(294,Y+3,FString::Printf(TEXT("%.2fx"),V),Accent,16,true);
    }
    TextAt(14,256,TEXT("Up / Down   Select      Left / Right   Tune"),Gold,15);
    TextAt(14,280,TEXT("Enter   Save     Home   Load     Bksp   Reset page"),White,14);
    TextAt(14,303,LabUI::Stock?FString(TEXT("Stock preview   /   F6 to return")):Run.Note,Accent,15);
    RectAt(14,332,280,1,Muted.CopyWithNewOpacity(.4f));
    TextAt(14,343,TEXT("F1  Lane       F2  Duel       F3  Warehouse"),CombatCream,15);
    TextAt(14,368,TEXT("F5  Restart     Insert  AI     End  Refill"),CombatCream,15);
    TextAt(14,393,TEXT("1 / 2 / 3   Weapon       F4   Toggle armor"),CombatCream,15);
    TextAt(14,418,TEXT("F8   Hide panel"),Muted,14);
    RText(W-Pad,Pad,LabUI::Scenes[Run.Scene],CombatCream,22*Unit,true,true);
    RText(W-Pad,Pad+31*Unit,FString(State->bDevFreeze?TEXT("AI FROZEN"):TEXT("AI LIVE"))+
        (Run.Armor?TEXT("    /    ARMORED"):TEXT("    /    NO ARMOR")),Gold,16*Unit,false,true);
    RText(W-Pad,Pad+56*Unit,FString::Printf(TEXT("%d SHOTS    /    %d HITS"),Op->Shots-Run.Shots,
        Op->ConfirmedHits-Run.Hits),White,16*Unit,false,true);
}
