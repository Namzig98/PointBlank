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
if (State->bDevPanel && GuardLab::Trial.Enabled)
{
    auto& T=GuardLab::Trial;
    RectAt(0,0,340,384,FLinearColor(.006f,.01f,.016f,.87f));
    RectAt(0,0,340,3,CombatVermilion);
    TextAt(14,13,TEXT("GUARD LAB"),CombatCream,21);
    TextAt(325,17,T.Learned?TEXT("DQN"):TEXT("SCRIPTED"),T.Learned?Mint:Gold,16,true);
    TextAt(14,51,FString::Printf(TEXT("%s    /    %d"),Run.Scene?LabUI::Scenes[Run.Scene]:TEXT("MEZZANINE"),T.Seed),Gold,16);
    TextAt(14,78,T.Loaded?T.Last:FString(TEXT("No valid model   /   using script")),CombatCream,17);
    TextAt(14,105,FString::Printf(TEXT("%d cover calls    %d sheltered    %d peeks"),T.Decisions,T.Arrivals,T.Peeks),Mint,15);
    RectAt(14,135,310,1,Muted);
    TextAt(14,147,TEXT("F1  Loading     F2  Upper     F3  Warehouse"),CombatCream,15);
    TextAt(14,170,TEXT("F5  Retry     F6  Compare     F7  New seed"),CombatCream,15);
    TextAt(14,193,TEXT("Home  Reload model    Insert  Freeze AI"),CombatCream,15);
    TextAt(14,216,Run.WaitingForStand?TEXT("READY    /    Stand with C to begin"):State->bDevFreeze?TEXT("FROZEN    /    Insert to resume"):TEXT("End  Refill     F8  Hide panels"),Gold,15);
    TextAt(14,239,T.Inspect?TEXT("PgUp / Dn   Guard      Backslash   Hide intel"):TEXT("Backslash   Inspect guard"),Mint,15);
    TextAt(14,262,TEXT("F9  Close approach   /   Try walking vs crouch"),CombatCream,15);
    TextAt(14,285,TEXT("F10  Break contact    /    C  Stand or crouch"),Gold,15);
    RectAt(14,312,310,1,Muted);
    if (T.TacticalCalls>0)
    {
        TextAt(14,321,FString::Printf(TEXT("POST %02d   /   %s"),T.LastPost,GuardLab::Action(T.LastExecuted)),Mint,17);
        TextAt(325,322,FString::Printf(TEXT("#%d"),T.TacticalCalls),Muted,15,true);
        TextAt(14,350,FString::Printf(TEXT("DQN   %s      Script   %s"),
            GuardLab::Action(T.LastPrediction),GuardLab::Action(T.LastScript)),CombatCream,14);
    }
    else
    {
        TextAt(14,322,TEXT("SEARCH   /   Waiting for contact"),Mint,16);
        TextAt(14,349,Run.Scene==4?TEXT("Stand until spotted, then crouch"):TEXT("Break sight after the guard spots you"),CombatCream,14);
    }
    if (T.Inspect)
    {
#include "GuardInspector.inl"
    }
}
else if (State->bDevPanel)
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
        RectAt(158,Y+12,77,3,FLinearColor(.13f,.15f,.17f));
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
