// Loadout only. Drag a row onto one of these, or use Enter.
{
    const bool Dragging=PC->GearDrag!=INDEX_NONE;
    const float MX=GC+PC->GearPointer.X,MY=GM+PC->GearPointer.Y;
    for (int32 Slot=0;Dragging && Slot<2;++Slot)
    {
        const float SlotLeft=GC+UI::DropX+Slot*UI::DropPitch,SlotTop=GM+UI::DropY;
        const bool Target=UI::DropTarget(PC->GearPointer)==Slot;
        Art(EArt::Rip,SlotLeft,SlotTop,UI::DropW,UI::DropH,Target?Red:Deep.CopyWithNewOpacity(.85f));
        Redline->Label(SlotLeft+UI::DropW*.47f,SlotTop+UI::DropH*.5f-16,Slot?TEXT("Leave it here"):TEXT("Bring it"),White,24,false,false,true,true);
    }
    if (Dragging)
    {
        const float TagX=FMath::Clamp(MX+15,0.f,GW-300),TagY=FMath::Clamp(MY+15,0.f,GH-40);
        Redline->Label(TagX,TagY,HQ::Items[PC->GearDrag].Name,Gold,25,false,false,false,true);
    }
}
