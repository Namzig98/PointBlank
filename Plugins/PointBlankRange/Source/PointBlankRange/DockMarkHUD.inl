// Keep the last sighting fixed. Recheck local cover, including moving shutters.
if (!State->CrewMarks.IsEmpty() && !Packing && View==Op && !Op->Life && PC->DialBox==INDEX_NONE && !State->bLeaving)
{
    const FVector Eye=Op->EyePosition();
    TArray<FBox2D,TInlineAllocator<4>> Used;
    for (int I=State->CrewMarks.Num()-1;I>=0;--I)
    {
        const auto& Mark=State->CrewMarks[I];
        if (Mark.Until<=Now || !Mark.Caller.IsValid() || Mark.Caller->Life) continue;
        if (!DockMark::VisibleFrom(*State,*Op,Eye,Mark.Point)) continue;
        VisibleMarks.Add(&Mark);
        const FVector Screen=Project(Mark.Point);
        const float X=float(Screen.X)/Scale,Y=float(Screen.Y)/Scale;
        if (Screen.Z<=0 || X<100 || X>Wide-100 || Y<80 || Y>High*.81f) continue;

        // Protect sights, the alarm, action prompts and the four corner groups.
        const float Side=FMath::Abs(X-Wide*.5f);
        float LineY=Y-39;
        if (Side<120 && LineY>High*.5f-62 && LineY<High*.5f+24) LineY=High*.5f-62;
        if (LineY<214 || (X<Near+475 && (LineY<Top+233 || LineY>Floor-212-72*(HudCrewSize-1))) ||
            (X>Far-390 && (LineY<Top+250 || LineY>Floor-190)) ||
            (Side<350 && LineY>High*.54f)) continue;
        const FBox2D Bounds(FVector2D(X-98,LineY-4),FVector2D(X+82,LineY+35));
        if (Used.ContainsByPredicate([&](const FBox2D& Other){return Bounds.Intersect(Other);})) continue;
        Used.Add(Bounds);

        const TCHAR* Word=TEXT("HERE");
        FLinearColor Tint=Mint;
        switch (Mark.Kind)
        {
        case EDockMark::Door: Word=TEXT("DOOR"); break;
        case EDockMark::Case: Word=TEXT("CASE"); Tint=Gold; break;
        case EDockMark::Safe: Word=TEXT("SAFE"); Tint=Gold; break;
        case EDockMark::Loot: Word=TEXT("LOOT"); Tint=Gold; break;
        case EDockMark::Van: Word=TEXT("VAN"); break;
        case EDockMark::Guard: Word=TEXT("GUARD"); Tint=Red; break;
        default: break;
        }
        const float Alpha=FMath::SmoothStep(0.f,.8f,float(Mark.Until-Now));
        const int Metres=FMath::Max(1,FMath::RoundToInt32(FVector::Dist(Eye,Mark.Point)*.01));
        Art(EArt::Slash,X-6,LineY+2,15,28,Coal.CopyWithNewOpacity(Alpha));
        Art(EArt::Slash,X-7,LineY,15,28,Tint.CopyWithNewOpacity(Alpha));
        const auto Letter=White.CopyWithNewOpacity(Alpha);
        Redline->Label(X-12,LineY,Word,Letter,24,false,true,false,true);
        Redline->Label(X+12,LineY,FString::Printf(TEXT("%d m"),Metres),Letter,24);
    }
}
