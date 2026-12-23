// Included after the shared server/HUD objective list in Dock04.cpp.
void ADock04HUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Redline) Redline->RemoveFromParent();
    Super::EndPlay(Reason);
}

void ADock04HUD::DrawHUD()
{
    AHUD::DrawHUD();
    auto* PC=Cast<ADock04Controller>(GetOwningPlayerController());
    auto* State=GetWorld()->GetGameState<ADock04State>();
    auto* Op=PC?Cast<ACoopOperator>(PC->GetPawn()):nullptr;
    auto* View=PC?Cast<ACoopOperator>(PC->GetViewTarget()):nullptr;
    if (!Canvas || (PC && !PC->CanPlay()) || Canvas->SizeX<=0 || Canvas->SizeY<=0 || !State || !PC ||
        (!State->Outcome && (!Op || !View)))
    {
        if (Redline) Redline->SetVisibility(ESlateVisibility::Collapsed);
        return;
    }
    if (!Redline)
    {
        Redline=CreateWidget<UDockRedlineWidget>(PC,UDockRedlineWidget::StaticClass());
        if (!ensure(Redline)) return;
        Redline->AddToViewport(10);
    }
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    auto& Tune=DockUI();
    if (!PC->DragItem) Tune.Refresh();
    const auto Tone=[](uint8 R,uint8 G,uint8 B,float A=1){ return FLinearColor::FromSRGBColor(FColor(R,G,B)).CopyWithNewOpacity(A); };
    // Cream, rift orange and coal are the logo's own three colors.
    const FLinearColor Ink=Tone(15,28,31,.86f),Deep=Tone(13,22,25),Coal=Tone(28,25,26),
        White=Tone(255,240,217),Muted=Tone(196,197,186),Gold=Tone(255,186,66),Mint=Tone(134,228,199),Red=Tone(255,90,51);
    // Scale only the corner groups. Keep small-window labels legible
    // while allowing the scene to take up more of a high-resolution viewport.
    const float ViewScale=FMath::Min(W/1280.f,H/720.f);
    const float CombatHudScale=FMath::Min(ViewScale*1.1f,FMath::Min(ViewScale,FMath::Max(.84f,ViewScale*.68f))*Tune[FDockUI::Hud]);
    const bool Packing=!State->Outcome && PC->bPacking && !Op->Life;
    const float LayoutScale=Packing?FPackView::Scale(W,H):(State->IsGarage() || State->Outcome)?ViewScale:CombatHudScale;
    Redline->BeginLayout(LayoutScale);
    ON_SCOPE_EXIT { Redline->FinishLayout(); };

    #include "DockRedline.inl"
    if (!State->Outcome && (PC->bLocalProfileError || PC->bBankError))
    {
        const float X=W/(2*LayoutScale),Y=H/(2*LayoutScale);
        Dim(X,Y,940,300,1.f);
        Redline->Headline(X,Y-40,TEXT("PROFILE UNAVAILABLE"),Red,32,1);
        Redline->Label(X,Y+15,TEXT("Check save access. Press F6 to retry."),White,23,false,false,true);
        return;
    }
    if (State->IsGarage())
    {
        #include "DockGarageHUD.inl"
        return;
    }
    #include "DockTunePanel.inl"
    if (State->Outcome)
    {
        #include "DockResults.inl"
        return;
    }
    const double Now=State->GetServerWorldTimeSeconds();
    // Under the interface, including when looting. Keep the reticle readable.
    if (View==Op && !Op->Life)
        Redline->Suppression(W/LayoutScale,H/LayoutScale,PC->NearMissBlink(GetWorld()->GetTimeSeconds()));
    const int Seconds=FMath::Clamp(FMath::CeilToInt32(State->Deadline-Now),0,State->bLeaving?15:ADock04State::NightSeconds);
    const FLinearColor CombatCream=White,CombatAmber=Gold,CombatVermilion=Red;
    const float Scale=CombatHudScale;
    const float Wide=W/Scale,High=H/Scale;
    const float Margin=48*Tune[FDockUI::Inset];
    const float Near=Margin,Far=Wide-Margin,Top=Margin*.8f,Floor=High-Margin*.8f;
    const float Dusk=FMath::Min(1.f,.78f+.22f*Tune[FDockUI::Shade]);
    const bool LabMode=CombatLab::Active(GetWorld());
    const bool Night=State->IsNightShift();

    // What the van holds and what this operator would be paid for leaving with it right now.
    const bool Loaded=(State->Progress&Delivered)!=0;
    const bool Aboard=State->AtVan(*Op) && !Op->Life;
    const int HudCrewSize=FMath::Max(1,int(State->PayoutCrew));
    const int Extras=State->CargoValue()-(Loaded?State->PayrollValue():0);
    const bool Alarmed=State->AlarmSeconds>=0;
    // Keep in step with TickEscape. The server still settles the real payout.
    const bool HalfShare=Op->Life==2;
    const bool Premium=Night && !HalfShare && (!Alarmed || Extras>=3000);
    const int BaseShare=ADock04State::PayrollPerOperator+Extras/HudCrewSize;
    const int Cut=!Loaded?0:!Night?State->CargoValue():HalfShare?BaseShare/2:BaseShare+
        (Premium?600:0)+(State->OrderFilled()?ADock04State::OrderReward:0);

    // A short centered message. Shared by warnings and lab resets.
    auto Banner=[&](const FString& Message,FLinearColor Color,float Y)
    {
        Dim(Wide*.5f,Y/Scale+18,Redline->TextWidth(Message,27,true)*2+160,150,Dusk);
        Redline->Label(Wide*.5f,Y/Scale,Message,Color,27,false,false,true,true);
    };
    // Damage cues go under the interface. Your status has to stay readable when you are hurt.
    if (!Packing)
    {
#include "DockIncoming.inl"
    }
    TArray<const FDockMark*,TInlineAllocator<4>> VisibleMarks;
    if (!LabMode)
    {
        #include "DockPackHUD.inl"
        #include "DockMarkHUD.inl"
        #include "DockHudClock.inl"
        #include "DockHudAlarm.inl"
        #include "DockHudJob.inl"
        #include "DockHudPrompt.inl"
    }
#if !UE_BUILD_SHIPPING
    else
    {
#include "CombatLabPanel.inl"
    }
#endif
    #include "DockHudOperator.inl"
    DrawTunePanel();
#if !UE_BUILD_SHIPPING
    if (!LabMode)
#include "DockDevPanel.inl"
#endif
}
