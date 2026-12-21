Glow(179,389,315,518,FLinearColor(.34f,.30f,.26f,.46f));
Art(EArt::Operator,60,182,239,485);
Heading(38,155,TEXT("EQUIPMENT"),150);
Print(320,159,TEXT("OPERATOR A"),White,16,false,true);
const int HotWeapon=PC->DragItem?INDEX_NONE:FPackView::WeaponAt(PC->PackCursor);
auto EquipSlot=[&](int Id,int X,int Y,int DX,int DY,const TCHAR* Tab,const TCHAR* Label)
{
    const bool Active=Op->WeaponSlot==Id,Hot=HotWeapon==Id;
    const int TabWidth=Id==3?116:94;
    const FLinearColor TagColor=Active?Gold:FLinearColor(.077f,.082f,.085f);
    Box(X,Y+1,TabWidth-17,20,TagColor);
    for (int J=0;J<20;++J) Box(X+TabWidth-17,Y+1+J,2+J*.72f,1,TagColor);
    Print(X+6,Y+1,Active?TEXT("IN HAND"):Tab,Active?Dark:White,15);
    Y+=21; DY-=21;
    Box(X,Y,DX,DY,Tile);
    Glow(X+DX*.5f,Y+DY*.47f,DX,DY,Hot || Active?Gold.CopyWithNewOpacity(Hot?.25f:.14f):Muted.CopyWithNewOpacity(.08f));
    Frame(X,Y,DX,DY,Hot?White:Active?Gold:Line);
    if (Id==3)
    {
        Art(EArt::Armor,X+29,Y+10,DX-58,DY-32);
        Box(X+1,Y+1,DX-2,DY-2,Dark.CopyWithNewOpacity(.42f));
        Print(X+DX-6,Y+DY-21,TEXT("Empty"),Muted,15,false,true);
        return;
    }
    Print(X+7,Y+4,Label,White,15);
    Art(EArt(Id),X+5,Y+19,DX-10,DY-41);
    Frame(X+6,Y+DY-22,18,18,Line);
    Print(X+11,Y+DY-21,FString::FromInt(Id+1),Muted,14);
    Print(X+DX-7,Y+DY-24,FString::Printf(TEXT("%d / %d"),Op->LoadedRounds(Id),RangeWeapons::Slots[Id].Capacity),Active?Gold:White,19,false,true);
};
EquipSlot(3,119,266,120,120,TEXT("BODY ARMOR"),TEXT(""));
EquipSlot(1,33,398,184,118,TEXT("ON SLING"),TEXT("5.56 Carbine"));
EquipSlot(2,33,528,184,112,TEXT("ON BACK"),TEXT("7.62 Rifle"));
EquipSlot(0,225,398,101,118,TEXT("HOLSTER"),TEXT("Pistol"));
