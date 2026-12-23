// Loadout only. Drag a row onto one of these, or use Enter.
{
    float MX=0,MY=0;
    const bool Dragging=PC->GearDrag!=INDEX_NONE && PC->GetMousePosition(MX,MY);
    MX/=LayoutScale;
    MY/=LayoutScale;
    for (int32 Slot=0;Dragging && Slot<2;++Slot)
    {
        const float SlotLeft=GC+UI::DropX+Slot*UI::DropPitch,SlotTop=GM+UI::DropY;
        const bool Target=MX>=SlotLeft && MX<SlotLeft+UI::DropW && MY>=SlotTop && MY<SlotTop+UI::DropH;
        Art(EArt::Rip,SlotLeft,SlotTop,UI::DropW,UI::DropH,Target?Red:Deep.CopyWithNewOpacity(.85f));
        Redline->Label(SlotLeft+UI::DropW*.47f,SlotTop+UI::DropH*.5f-16,Slot?TEXT("Leave it here"):TEXT("Bring it"),White,24,false,false,true,true);
    }
    if (Dragging)
    {
        const float TagX=FMath::Clamp(MX+15,0.f,GW-300),TagY=FMath::Clamp(MY+15,0.f,GH-40);
        Redline->Label(TagX,TagY,HQ::Items[PC->GearDrag].Name,Gold,25,false,false,false,true);
    }
}
