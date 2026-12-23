if (HQPanel==HQ::LoadoutPanel && Key==EKeys::LeftMouseButton)
{
    if (Params.Event==IE_Pressed)
    {
        GearDrag=INDEX_NONE;
        GaragePointer(true);
        return true;
    }
    if (Params.Event==IE_Released && GearDrag!=INDEX_NONE)
    {
        int32 VW,VH;
        float MX,MY;
        GetViewportSize(VW,VH);
        const float Unit=FMath::Min(VW/1280.f,VH/720.f);
        if (Unit>0 && GetMousePosition(MX,MY))
            DockStationUI::ReleaseGear(*this,{(MX-VW*.5f)/Unit,(MY-VH*.5f)/Unit});
        else GearDrag=INDEX_NONE;
        return true;
    }
}
