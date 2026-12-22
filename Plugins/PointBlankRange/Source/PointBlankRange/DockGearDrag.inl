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
            const float DX=(MX-VW*.5f)/Unit-72,DY=(MY-VH*.5f)/Unit+207;
            if (DY>=0 && DY<40 && ((DX>=0 && DX<200) || (DX>=212 && DX<412)))
                ServerGear(DX<200?EDockGearAction::Equip:EDockGearAction::Stash,Item);
        }
        return true;
    }
}
