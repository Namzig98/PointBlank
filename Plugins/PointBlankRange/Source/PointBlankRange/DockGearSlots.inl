if (Locker)
{
    float MX=0,MY=0;
    const bool Dragging=PC->GearDrag!=INDEX_NONE && PC->GetMousePosition(MX,MY);
    MX/=LayoutScale;
    MY/=LayoutScale;
    const float TopY=GM-207;
    for (int32 Slot=0;Slot<2;++Slot)
    {
        const float LeftX=InfoX+212*Slot;
        const bool Target=Dragging && MX>=LeftX && MX<LeftX+200 && MY>=TopY && MY<TopY+40;
        Redline->Image(nullptr,LeftX,TopY,200,40,Target?Amber:Coal);
        Redline->Image(nullptr,LeftX,TopY,3,40,Amber);
        Redline->Label(LeftX+100,TopY+9,Slot?TEXT("DRAG TO STASH"):TEXT("DRAG TO EQUIP"),Target?Coal:Paper,17,false,false,true);
    }
    if (Dragging)
    {
        const float PX=FMath::Clamp(MX+15,0.f,GW-300),PY=FMath::Clamp(MY+15,0.f,GH-36);
        Redline->Image(nullptr,PX,PY,300,36,Amber);
        Redline->Label(PX+10,PY+7,HQ::Items[PC->GearDrag].Name,Coal,18);
    }
}
