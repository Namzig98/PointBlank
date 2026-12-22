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
    const bool bSkid=FParse::Param(FCommandLine::Get(),TEXT("PalletReview"));
    if (bSkid)
    {
        Views[0]={{-2450,46,44},{-2460,219,22},TEXT("PalletBase")};
        Views[1]={{-1720,-1830,158},{-1415,-1930,182},TEXT("PalletRack")};
        Views[2]={{-2620,-180,165},{-1940,475,40},TEXT("PalletApproach")};
    }
    const bool bLift=FParse::Param(FCommandLine::Get(),TEXT("ForkliftReview"));
    if (bLift)
    {
        Views[0]={{-2170,-1370,149},{-2460,-1110,95},TEXT("ForkliftFront")};
        Views[1]={{-2200,-853,155},{-2460,-1080,98},TEXT("ForkliftRear")};
        Views[2]={{-1160,413,157},{-1410,825,94},TEXT("ForkliftBay")};
    }
    const bool bGate=FParse::Param(FCommandLine::Get(),TEXT("ShutterReview"));
    if (bGate)
    {
        Views[0]={{-3260,-138,158},{-2700,-200,225},TEXT("ShutterOpen")};
        Views[1]={{-3260,-138,158},{-2700,-200,225},TEXT("ShutterLocked")};
        Views[2]={{-2195,-715,158},{-2700,-800,160},TEXT("ShutterDock")};
        Views[3]={{1990,-777,151},{1990,-500,158},TEXT("ShutterPayroll")};
        Views[4]={{2240,1217,148},{2240,1450,151},TEXT("ShutterService")};
        if (Shot==1 && State.SecurityLevel!=3)
        {
            State.SecurityLevel=3;
            State.UpdateShutters();
        }
    }
    const bool bShop=FParse::Param(FCommandLine::Get(),TEXT("WorkshopReview"));
    if (bShop)
    {
        Views[0]={{-1210,726,139},{-1020,976,66},TEXT("WorkshopBench")};
        Views[1]={{-1410,870,139},{-1440,1160,81},TEXT("WorkshopBank")};
        Views[2]={{-1148,1006,143},{-1410,1152,85},TEXT("WorkshopAisle")};
        Views[3]={{-1207,992,207},{-1020,1000,76},TEXT("WorkshopTop")};
    }
    const double Now=World->GetTimeSeconds()-Start;
    if (Shot>=((bWall || bSkid || bLift) ? 3 : ((bFloor || bRoof || bShop) ? 4 : int(UE_ARRAY_COUNT(Views)))))
    {
        if (Now>(bGate ? 23 : bShop ? 21 : bLift ? 17 : (bWall || bSkid) ? 10 : 14)) PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    const auto& V=Views[Shot];
    Camera->SetActorLocationAndRotation(V.Eye,(V.Target-V.Eye).Rotation());
    Camera->GetCameraComponent()->SetFieldOfView(bGate && Shot>=3 ? 112 : bShop && Shot==3 ? 94 : 83);
    if (Shot==4 && !bGate)
    {
        PC->GetPawn()->SetActorLocation({-1940,1870,96},false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(-28,0,0));
        PC->SetViewTarget(PC->GetPawn());
        PC->bPacking=true;
    }
    if (Now>((bLift || bGate || bShop) ? 12 : 5)+2*Shot)
    {
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("NS06_%s.png"),V.Name),Shot==4 && !bGate,false);
        ++Shot;
    }
}
