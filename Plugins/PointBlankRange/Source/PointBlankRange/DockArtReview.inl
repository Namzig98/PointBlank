// Disposable, offline camera check. Fixed-step simulation, no HUD except inventory.
static void ReviewReceiving(ADock04State& State)
{
    auto* PC=Cast<ADock04Controller>(State.GetWorld()->GetFirstPlayerController());
    if (!PC || !PC->GetPawn() || !PC->AccountSlot.StartsWith(TEXT("PB_Dock04_NS01_"))) return;
    static TWeakObjectPtr<ACameraActor> Camera;
    static double Start;
    static int Shot;
    auto* World=State.GetWorld();
    if (!Camera.IsValid())
    {
        Camera=World->SpawnActor<ACameraActor>();
        if (!Camera.IsValid()) return;
        PC->GetPawn()->SetActorTickEnabled(false);
        PC->SetViewTarget(Camera.Get());
        Start=World->GetTimeSeconds();
        Shot=0;
    }
    State.bDevFreeze=true;
    struct FView { FVector Eye,Target; const TCHAR* Name; };
    FView Views[]={
        {{-2620,-180,165},{-1940,475,155},TEXT("Receiving")},
        {{-1930,246,165},{-2160,510,187},TEXT("Checkpoint")},
        {{-2600,828,165},{-1970,837,135},TEXT("Security")},
        {{-1990,1914,150},{-1820,1860,54},TEXT("Container")},
        {{-1990,1914,150},{-1820,1860,54},TEXT("Pack")}
    };
    const bool bWall=FParse::Param(FCommandLine::Get(),TEXT("WallScaleCheck"));
    if (bWall)
    {
        Views[0]={{-2350,-30,180},{-2350,500,187},TEXT("WallFront")};
        Views[1]={{-2350,1030,185},{-2350,500,187},TEXT("WallBack")};
        Views[2]={{-1960,212,165},{-2340,500,161},TEXT("WallJamb")};
    }
    const bool bFloor=FParse::Param(FCommandLine::Get(),TEXT("FloorReview"));
    if (bFloor)
    {
        Views[0]={{-2620,-180,165},{-1940,475,40},TEXT("FloorApproach")};
        Views[1]={{-2070,106,158},{-2080,532,32},TEXT("FloorDoor")};
        Views[2]={{-2590,695,158},{-2360,1130,12},TEXT("FloorDesk")};
        Views[3]={{-2280,-44,155},{-2650,-170,5},TEXT("FloorDrain")};
    }
    const bool bRoof=FParse::Param(FCommandLine::Get(),TEXT("OverheadReview"));
    if (bRoof)
    {
        Views[0]={{-2620,-180,165},{-1940,475,300},TEXT("RoofApproach")};
        Views[1]={{-1920,80,165},{-2310,-500,835},TEXT("RoofBays")};
        Views[2]={{-2575,735,165},{-1920,960,282},TEXT("RoofDesk")};
        Views[3]={{-2010,-245,165},{-2330,444,540},TEXT("RoofServices")};
    }
    const double Now=World->GetTimeSeconds()-Start;
    if (Shot>=(bWall ? 3 : ((bFloor || bRoof) ? 4 : int(UE_ARRAY_COUNT(Views)))))
    {
        if (Now>(bWall ? 10 : 14)) PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    const auto& V=Views[Shot];
    Camera->SetActorLocationAndRotation(V.Eye,(V.Target-V.Eye).Rotation());
    Camera->GetCameraComponent()->SetFieldOfView(83);
    if (Shot==4)
    {
        PC->GetPawn()->SetActorLocation({-1940,1870,96},false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(-28,0,0));
        PC->SetViewTarget(PC->GetPawn());
        PC->bPacking=true;
    }
    if (Now>5+2*Shot)
    {
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("NS06_%s.png"),V.Name),Shot==4,false);
        ++Shot;
    }
}
