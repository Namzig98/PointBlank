Heading(33,142,TEXT("You"));
const int HotWeapon=PC->DragItem?INDEX_NONE:FPackView::WeaponAt(PC->PackCursor);
// Armor and one-use kit, with what each one still has left.
{
    const bool Vest=(PC->Kit&16)!=0;
    Box(33,196,293,84,Tile);
    Glyph(EArt::IconVest,X0+44,Y0+208,60,Vest && PC->PlateHitsLeft>0?White:Muted.CopyWithNewOpacity(.5f));
    Print(118,204,Vest?TEXT("Body armor"):TEXT("No armor"),Vest?White:Muted,20,true);
    if (Vest && PC->PlateHitsLeft>0)
        for (int I=0;I<4;++I) Box(118+I*50,240,46,10,I<PC->PlateHitsLeft?Mint:Well);
    if (Vest) Print(118,252,PC->PlateHitsLeft>0?FString::Printf(TEXT("Softens %d more %s"),PC->PlateHitsLeft,PC->PlateHitsLeft==1?TEXT("hit"):TEXT("hits")):FString(TEXT("Used up this job")),Muted,17);
    const struct { int32 Bit; EArt Icon; const TCHAR* Name; } Tools[]={
        {32,EArt::IconTrauma,TEXT("Trauma")},{64,EArt::IconInjector,TEXT("Injector")},{HQ::PickKit,EArt::IconPick,TEXT("Lockpick")}};
    for (int I=0;I<3;++I)
    {
        const bool Has=(PC->Kit&Tools[I].Bit)!=0;
        const float ToolX=33+I*99;
        Box(ToolX,290,95,94,Tile);
        Glyph(Tools[I].Icon,X0+ToolX+26,Y0+299,42,Has?White:Muted.CopyWithNewOpacity(.35f));
        Redline->Label(X0+ToolX+47,Y0+350,Has?FString(Tools[I].Name):FString(TEXT("None")),Has?White:Muted,17,false,false,true);
    }
}
auto EquipSlot=[&](int Id,int X,int Y,int DX,int DY,const TCHAR* Label)
{
    const bool Active=Op->WeaponSlot==Id,Hot=HotWeapon==Id;
    Box(X,Y,DX,DY,Tile);
    if (Hot) Box(X,Y,DX,DY,White.CopyWithNewOpacity(.12f));
    if (Active) Box(X,Y,DX,4,Gold);
    if (Op->GearMask() && !(Op->GearMask()&(1<<Id)))
    {
        Layer(EArt::Hatch,X,Y,DX,DY);
        Print(X+9,Y+8,Label,Muted,17);
        Print(X+9,Y+30,TEXT("Not issued"),Muted,17);
        return;
    }
    Print(X+9,Y+8,Label,White,18,true);
    Art(EArt(Id),X+8,Y+30,DX-16,DY-62);
    Keycap(X0+X+8,Y0+Y+DY-30,FString::FromInt(Id+1),16);
    Print(X+DX-9,Y+DY-32,FString::Printf(TEXT("%d of %d"),Op->LoadedRounds(Id),RangeWeapons::Slots[Id].Capacity),Active?Gold:White,19,true,true);
};
EquipSlot(1,33,398,184,118,TEXT("5.56 carbine"));
EquipSlot(2,33,528,184,112,TEXT("7.62 rifle"));
EquipSlot(0,225,398,101,118,TEXT("Pistol"));
