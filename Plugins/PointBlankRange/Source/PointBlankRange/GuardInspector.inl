// Only rendered by the solo Guard Lab. Selection follows a post across frames.
ADockGuard* SubjectGuard=nullptr;
for (TActorIterator<ADockGuard> It(GetWorld());It;++It)
{
    if (It->bDown) continue;
    if (It->Post==T.Selected) { SubjectGuard=*It; break; }
    if (!SubjectGuard || Op->GetSquaredDistanceTo(*It)<Op->GetSquaredDistanceTo(SubjectGuard))
        SubjectGuard=*It;
}
const float PanelX=W/Unit-52-354;
const float InspectorLeft=PanelX+15,InspectorRight=PanelX+339;
RectAt(PanelX,0,354,SubjectGuard?367:54,FLinearColor(.006f,.01f,.016f,.90f));
RectAt(PanelX,0,354,3,Mint);
if (!SubjectGuard)
{
    TextAt(InspectorLeft,15,TEXT("NO ACTIVE GUARD    /    F5  Restart"),Muted,17);
}
else
{
    const ADockGuard& G=*SubjectGuard;
    T.Selected=G.Post;
    const FVector Foot=G.GetActorLocation();
    const FVector Eye=G.SightOrigin();
    const float RangeMeters=FVector::Distance(Foot,Op->GetActorLocation())*.01f;
    TextAt(InspectorLeft,12,FString::Printf(TEXT("POST %02d    /    %s"),G.Post,G.Temperament.Name()),CombatCream,20);
    TextAt(InspectorRight,15,FString::Printf(TEXT("%.1f m"),RangeMeters),Mint,17,true);
    const TCHAR* AlertNames[]={TEXT("Patrol"),TEXT("Suspicious"),TEXT("Investigate"),TEXT("Combat"),TEXT("Search"),TEXT("Return")};
    const TCHAR* MoveNames[]={TEXT("Patrol"),TEXT("Return"),TEXT("Investigate"),TEXT("Seek cover"),TEXT("Find shot"),TEXT("Flank"),TEXT("Overwatch")};
    const TCHAR* TaskLabel=G.Stance.Grounded?(G.bAiming?TEXT("Ground fire"):G.Stance.Clear?TEXT("Bracing"):G.Stance.Arrived?TEXT("Grounded"):G.Stance.Blocked?TEXT("Blocked"):TEXT("Crawling")):
        G.PostSeconds>0?(G.Route.IsEmpty() && !G.bAtCover?TEXT("Holding angle"):TEXT("Posting up")):
        G.bDragging?TEXT("Dragging leg"):G.Hiding?TEXT("Sheltered"):G.bAtCover?TEXT("In cover"):G.Route.IsEmpty()?
        (G.bAiming?TEXT("Aiming"):TEXT("Stationary")):MoveNames[uint8(G.Travel)];
    TextAt(InspectorLeft,43,FString::Printf(TEXT("%s   /   %.1fs"),AlertNames[uint8(G.Alert)],G.StateAge),Gold,17);
    TextAt(InspectorRight,43,TaskLabel,CombatCream,16,true);
    const auto* Evidence=G.Sightings.Find(Op);
    const int32 Recognition=FMath::RoundToInt(100.f*(Evidence?Evidence->Progress:0.f));
    TextAt(InspectorLeft,70,FString::Printf(TEXT("Recognition  %d%%"),Recognition),G.bSaw?Red:White);
    TextAt(InspectorRight,70,FString::Printf(TEXT("Stress  %.0f%%"),G.Temperament.StressLevel()*100.f),White,16,true);
    RectAt(InspectorLeft,94,324,3,Muted.CopyWithNewOpacity(.28f));
    if (Recognition>0) RectAt(InspectorLeft,94,3.24f*Recognition,3,G.bSaw?Red:Gold);
    const TCHAR* PartNames[]={TEXT("Eye"),TEXT("L sh."),TEXT("R sh."),TEXT("Chest"),TEXT("Hip"),TEXT("Leg")};
    for (int32 Part=0;Part<6;++Part)
    {
        const bool SeenPart=(G.VisibleParts&(1<<Part))!=0;
        TextAt(InspectorLeft+Part*55,108,FString(SeenPart?TEXT("+ "):TEXT("- "))+PartNames[Part],SeenPart?Mint:Muted,14);
    }
    auto ReasonText=[](const FString& Reason)
    {
        return Reason.IsEmpty()?FString(TEXT("No sample")):Reason.Len()>30?Reason.Left(27)+TEXT("..."):Reason;
    };
    TextAt(InspectorLeft,137,TEXT("SIGHT"),Muted,14);
    TextAt(InspectorLeft+67,135,ReasonText(G.SenseReason),White,16);
    TextAt(InspectorLeft,163,TEXT("STEPS"),Muted,14);
    TextAt(InspectorLeft+67,161,ReasonText(G.SoundReason),White,16);
    const bool HasFocus=G.Alerted() && G.Memory>0;
    TextAt(InspectorLeft,189,TEXT("FOCUS"),Muted,14);
    TextAt(InspectorLeft+67,187,HasFocus?FString::Printf(TEXT("%.1f m    /    %s"),FVector::Distance(Foot,G.Focus)*.01,
        G.bSaw?TEXT("Confirmed"):TEXT("Remembered")):FString(TEXT("No contact")),Gold,16);
    RectAt(InspectorLeft,216,324,1,Muted.CopyWithNewOpacity(.4f));
    TextAt(InspectorLeft,227,TEXT("RECENT MEMORY"),Mint,15);
    TextAt(InspectorRight,227,TEXT("AGE     /     CONF."),Muted,14,true);
    if (G.Recall.IsEmpty()) TextAt(InspectorLeft,252,TEXT("No events yet"),Muted);
    for (int32 RowIndex=0;RowIndex<3 && RowIndex<G.Recall.Num();++RowIndex)
    {
        const auto& EventEntry=G.Recall[RowIndex];
        const float Age=FMath::Max(0.f,GetWorld()->GetTimeSeconds()-EventEntry.Time);
        TextAt(InspectorLeft,252+24*RowIndex,EventEntry.Label.Left(22),White,16);
        TextAt(InspectorRight,252+24*RowIndex,FString::Printf(TEXT("%.1fs    /    %.0f%%"),Age,EventEntry.Confidence*FMath::Max(0.f,1.f-Age/12.f)*100.f),Muted,16,true);
    }
    TextAt(InspectorLeft,337,TEXT("Look"),White,14);
    TextAt(InspectorLeft+98,337,TEXT("Focus"),Gold,14);
    TextAt(InspectorLeft+208,337,TEXT("Route"),Mint,14);
    RectAt(InspectorLeft+43,345,31,2,White);
    RectAt(InspectorLeft+151,345,31,2,Gold);
    RectAt(InspectorLeft+258,345,31,2,Mint);

    // Canvas lines are underneath the UMG readout. Reject segments behind the camera.
    auto DebugSegment=[&](const FVector& StartPoint,const FVector& EndPoint,FLinearColor Tint)
    {
        FVector2D PixelA,PixelB;
        if (PC->ProjectWorldLocationToScreen(StartPoint,PixelA,true) && PC->ProjectWorldLocationToScreen(EndPoint,PixelB,true))
            DrawLine(PixelA.X,PixelA.Y,PixelB.X,PixelB.Y,Tint.CopyWithNewOpacity(.78f),1.6f*Unit);
    };
    DebugSegment(Eye,Eye-G.GetActorForwardVector()*110.,White);
    if (HasFocus) DebugSegment(Eye,G.Focus,Gold);
    FVector PathPoint=Foot;
    if (G.bDragging || (G.Stance.Grounded && !G.Stance.Arrived && !G.Stance.Blocked))
    {
        const FVector Lift(0,0,6);
        if (G.HasBend) DebugSegment(Foot+Lift,G.BendPoint+Lift,Mint);
        DebugSegment((G.HasBend?G.BendPoint:Foot)+Lift,G.CrawlGoal+Lift,Mint);
    }
    for (int32 Index=G.Waypoint;G.Route.IsValidIndex(Index) && Index<G.Waypoint+10;++Index)
    {
        DebugSegment(PathPoint+FVector(0,0,6),G.Route[Index]+FVector(0,0,6),Mint);
        PathPoint=G.Route[Index];
    }
    FVector2D Marker;
    if (PC->ProjectWorldLocationToScreen(Eye+FVector(0,0,30),Marker,true) &&
        Marker.X>Pad+354*Unit && Marker.X<PanelX*Unit && Marker.Y>Pad && Marker.Y<H*.8f)
    {
        ScreenRect(Ink,Marker.X-20*Unit,Marker.Y-21*Unit,40*Unit,22*Unit);
        RText(Marker.X-14*Unit,Marker.Y-20*Unit,FString::Printf(TEXT("#%02d"),G.Post),Mint,15*Unit);
    }
}
