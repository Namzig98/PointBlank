const int HotWeapon=PC->DragItem?INDEX_NONE:FPackView::WeaponAt(PC->PackCursor);
// The kit roll. Whatever you are wearing and carrying, tucked under its webbing.
Layer(EArt::Mat,10,124,334,550);
{
    const bool Vest=(PC->Kit&16)!=0;
    if (Vest)
    {
        Prop(EArt::Armor,34,142,96,110);
        Print(144,154,TEXT("Body armor"),White,23,true);
        if (PC->PlateHitsLeft>0)
        {
            for (int I=0;I<4;++I) Layer(EArt::Rip,144+I*43,192,47,16,I<PC->PlateHitsLeft?Mint:Deep.CopyWithNewOpacity(.55f));
            Print(144,212,FString::Printf(TEXT("Softens %d more %s"),PC->PlateHitsLeft,PC->PlateHitsLeft==1?TEXT("hit"):TEXT("hits")),White,19);
        }
        else Print(144,188,TEXT("Used up this job"),Gold,20);
    }
    else
    {
        Glyph(EArt::IconVest,X0+52,Y0+166,60,White.CopyWithNewOpacity(.4f));
        Print(144,180,TEXT("No armor"),White,23,true);
    }
    const struct { int32 Bit; EArt Icon; const TCHAR* Name; } Tools[]={
        {32,EArt::IconTrauma,TEXT("Trauma kit")},{64,EArt::IconInjector,TEXT("Injector")},{HQ::PickKit,EArt::IconPick,TEXT("Lockpick")}};
    for (int I=0;I<3;++I)
    {
        const bool Has=(PC->Kit&Tools[I].Bit)!=0;
        const float ToolX=X0+82+I*96;
        if (Has) Glyph(Tools[I].Icon,ToolX-25,Y0+284,50,White);
        else Art(Tools[I].Icon,ToolX-25,Y0+284,50,50,White.CopyWithNewOpacity(.3f));
        Redline->Label(ToolX,Y0+340,Tools[I].Name,Has?White:White.CopyWithNewOpacity(.62f),19,false,false,true,true);
    }
}
auto EquipSlot=[&](int Id,int X,int Y,int DX,int DY,const TCHAR* Label)
{
    const bool Active=Op->WeaponSlot==Id,Hot=HotWeapon==Id;
    if (Op->GearMask() && !(Op->GearMask()&(1<<Id)))
    {
        Print(X+8,Y+DY*.5f-14,FString(TEXT("No "))+Label,White.CopyWithNewOpacity(.62f),20,true);
        return;
    }
    if (Active || Hot) Lit(X+8,Y+14,DX-16,DY-34,(Active?Gold:White).CopyWithNewOpacity(.4f));
    Prop(EArt(Id),X+2,Y+24,DX-4,DY-52);
    Print(X+6,Y-2,Label,White,20,true);
    Keycap(X0+X+6,Y0+Y+DY-30,FString::FromInt(Id+1),17);
    Print(X+DX-6,Y+DY-31,FString::Printf(TEXT("%d of %d"),Op->LoadedRounds(Id),RangeWeapons::Slots[Id].Capacity),Active?Gold:White,DX<120?18:21,true,true);
};
EquipSlot(1,33,398,184,118,TEXT("5.56 carbine"));
EquipSlot(2,33,528,184,112,TEXT("7.62 rifle"));
EquipSlot(0,225,398,101,118,TEXT("Pistol"));
