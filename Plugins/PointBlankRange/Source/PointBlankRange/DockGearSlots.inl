// Loadout only. Drag a row onto one of these, or use Enter.
{
    float MX=0,MY=0;
    const bool Dragging=PC->GearDrag!=INDEX_NONE && PC->GetMousePosition(MX,MY);
    MX/=LayoutScale;
    MY/=LayoutScale;
    for (int32 Slot=0;Slot<2;++Slot)
    {
        const float SlotLeft=GC+UI::DropX+Slot*UI::DropPitch,SlotTop=GM+UI::DropY;
        const bool Target=Dragging && MX>=SlotLeft && MX<SlotLeft+UI::DropW && MY>=SlotTop && MY<SlotTop+UI::DropH;
        Block(SlotLeft,SlotTop,UI::DropW,UI::DropH,Target?Gold:Well);
        Redline->Label(SlotLeft+UI::DropW*.5f,SlotTop+13,Slot?TEXT("Drag here to leave it behind"):TEXT("Drag here to bring it"),
            Target?Deep:Dragging?White:Muted,20,false,false,true,Target);
    }
    if (Dragging)
    {
        const float TagX=FMath::Clamp(MX+15,0.f,GW-300),TagY=FMath::Clamp(MY+15,0.f,GH-40);
        Redline->Image(GArt(EArt::Stripe),TagX,TagY,300,40,Gold);
        Redline->Label(TagX+14,TagY+6,HQ::Items[PC->GearDrag].Name,Deep,20,false,false,false,true);
    }
}
