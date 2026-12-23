if (HQPanel==HQ::LoadoutPanel && Key==EKeys::LeftMouseButton)
{
    if (Params.Event==IE_Pressed)
    {
        GaragePointer(true);
        GearDrag=HQPanel==HQ::LoadoutPanel && HQHover>=0 && HQHover<HQ::ItemCount-1 &&
            (Stock&HQ::ItemBit(HQHover+1)) ? HQHover+1 : INDEX_NONE;
        return true;
    }
    if (Params.Event==IE_Released && GearDrag!=INDEX_NONE)
    {
        const int32 Item=GearDrag;
        GearDrag=INDEX_NONE;
        int32 VW,VH;
        float MX,MY;
        GetViewportSize(VW,VH);
        const float Unit=FMath::Min(VW/1280.f,VH/720.f);
        if (Unit>0 && GetMousePosition(MX,MY))
        {
            using namespace DockStationUI;
            const float DX=(MX-VW*.5f)/Unit-DropX,DY=(MY-VH*.5f)/Unit-DropY;
            const int32 Slot=FMath::FloorToInt32(DX/DropPitch);
            if (DY>=0 && DY<DropH && Slot>=0 && Slot<2 && DX-Slot*DropPitch<DropW)
                ServerGear(Slot?EDockGearAction::Stash:EDockGearAction::Equip,Item);
        }
        return true;
    }
}
