// Standalone inspection uses the same E, pointer and authority paths as play.
void ADock04State::CheckPack(float Dt)
{
    auto* PC=Cast<ADock04Controller>(GetWorld()->GetFirstPlayerController());
    auto* Op=PC?Cast<ACoopOperator>(PC->GetPawn()):nullptr;
    if (!PC || !Op || GetNetMode()!=NM_Standalone) return;
    ReviewTime+=Dt;
    auto At=[&](float T){return ReviewTime>=T && ReviewTime-Dt<T;};
    auto Photo=[](const TCHAR* Name)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Photos")))
            FScreenshotRequest::RequestScreenshot(FString(TEXT("UMG_"))+Name,true,false);
    };
    auto Move=[&](FVector Point,double Yaw=0)
    {
        PC->SetPacking(false);
        ensureAlways(Op->TeleportTo(Point,FRotator(0,Yaw,0)));
        PC->SetControlRotation(FRotator(0,Yaw,0));
    };
    auto Take=[&]()
    {
        PC->PackPointer({1154,250},true,false);
        PC->PackPointer({392,361},false,true);
    };
    if (FParse::Param(FCommandLine::Get(),TEXT("PackManual")))
    {
        if (At(.5f))
        {
            if (FParse::Param(FCommandLine::Get(),TEXT("DockUI")))
            {
                Move(Lockboxes[0]+FVector(0,-160,6),90);
                PC->SetControlRotation(FRotator(-25,90,0));
                // Seed the isolated UI sandbox so both shared quest tiles can be inspected.
                Progress|=ManifestRead|SealFound;
                bHasBadge=true;
                ApplyProgress();
                DockUI().Visible=true;
            }
            else
            {
                Progress=23;
                ApplyProgress();
                Move({10400,1595,92});
            }
            PC->ServerUse();
            if (FParse::Param(FCommandLine::Get(),TEXT("DockProof"))) PC->ToggleProof();
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("DockProofCheck")))
        {
            FInputKeyEventArgs Key;
            Key.Event=IE_Pressed;
            auto Press=[&](FKey K){ Key.Key=K; PC->InputKey(Key); };
            if (At(2)) FScreenshotRequest::RequestScreenshot(TEXT("RedlineUMG.png"),true,false);
            if (At(3)) Press(EKeys::F8);
            if (At(4)) FScreenshotRequest::RequestScreenshot(TEXT("RedlineLive.png"),true,false);
            if (At(5)) { Press(EKeys::F6); ensureAlways(!PC->Proof && PC->bPacking); }
            if (At(6)) FScreenshotRequest::RequestScreenshot(TEXT("RedlineReturn.png"),true,false);
            if (At(7)) { Press(EKeys::F6); ensureAlways(PC->Proof && PC->bPacking); }
            if (At(8)) FScreenshotRequest::RequestScreenshot(TEXT("RedlineReopen.png"),true,false);
        }
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("DockQuestCheck")))
    {
        if (At(.65f)) Photo(TEXT("QuestStart"));
        if (At(.9f))
        {
            Move({3550,-1180,92});
            PC->ServerUse();
            ensureAlways((Progress&ManifestRead) && !(Progress&SealFound) && !bHasBadge);
            Move({Freight(Bay).X,-2240,92},-90);
            PC->ServerUse();
            ensureAlways(PC->bPacking);
        }
        if (At(1.25f)) Photo(TEXT("QuestSeal"));
        if (At(1.5f))
        {
            Take();
            ensureAlways((Progress&SealFound) && !PackLoad(*this,*Op));
            Move({4150,6650,92});
            PC->ServerUse();
            ensureAlways(PC->bPacking);
        }
        if (At(1.85f)) Photo(TEXT("QuestCard"));
        if (At(2.1f))
        {
            PC->PackPointer({1154,250},true,false,true);
            ensureAlways(bHasBadge && !PackLoad(*this,*Op));
            PC->PackPointer({573,661},false,false);
        }
        if (At(2.4f)) Photo(TEXT("QuestPocket"));
        if (At(2.6f)) PC->SetPacking(false);
        if (At(2.9f)) Photo(TEXT("QuestAfter"));
        if (At(3.1f))
        {
            if (ensureAlways(bHasBadge && (Progress&SealFound) && !SecurityOpen(*this) && !PackLoad(*this,*Op)))
                UE_LOG(LogTemp,Display,TEXT("Quest verified manifest, seal drag, card quick take, free capacity"));
            PC->ConsoleCommand(TEXT("quit"));
        }
        return;
    }
    if (bSwapCases)
    {
        if (At(.5f))
        {
            Progress=23;
            ApplyProgress();
            Move({10400,1595,92});
            PC->ServerUse();
            ensureAlways(PC->Searching==uint8(EJob::Goods));
            Op->TeleportTo({720,0,92},FRotator::ZeroRotator);
        }
        if (At(1.f))
        {
            ensureAlways(!PC->Searching && PC->Identified.IsEmpty());
            Move({5397.+1300*((Bay+1)%3),-2280,92},-90);
            PC->ServerUse();
            ensureAlways(PC->Searching==uint8(EJob::Jewels));
        }
        if (At(3.6f))
        {
            Take();
            if (ensureAlways(HasBonus(Op) && PackLoad(*this,*Op)==1))
                UE_LOG(LogTemp,Display,TEXT("Pack verified swapped cases and range cancellation"));
            PC->ConsoleCommand(TEXT("quit"));
        }
        return;
    }
    if (At(.5f))
    {
        auto& UI=DockUI();
        const FDockUI Backup=UI;
        FInputKeyEventArgs Key;
        Key.Event=IE_Pressed;
        auto Press=[&](FKey K){ Key.Key=K; PC->InputKey(Key); };
        UI.Visible=false;
        UI.Selected=0;
        Press(EKeys::F7);
        Press(EKeys::BackSpace);
        Press(EKeys::Left);
        ensureAlways(UI.Visible && UI.Rows[FDockUI::Hud].Value==UI.Rows[FDockUI::Hud].Default-1);
        for (int I=0;I<FDockUI::Pack;++I) Press(EKeys::Down);
        for (int I=0;I<25;++I) Press(EKeys::Left);
        ensureAlways(UI.Rows[FDockUI::Pack].Value==75);
        for (float W : {1152.f,1920.f,2560.f})
        {
            const float H=900, S=FPackView::Scale(W,H);
            ensureAlways(S>0 && S*PackWidth<=W+.01f && S*PackHeight<=H+.01f);
            const FVector2D Point=FPackView::FromScreen(W*.5f+(392-PackWidth/2)*S,H*.5f+(361-PackHeight/2)*S,W,H);
            ensureAlways(GridPoint(Point)==FIntPoint(0,0));
        }
        Press(EKeys::BackSpace);
        Press(EKeys::F7);
        ensureAlways(!UI.Visible);
        for (const auto& Setting : UI.Rows) ensureAlways(Setting.Value==Setting.Default);
        for (int I=0;I<FDockUI::Count;++I) UI.Rows[I]=Backup.Rows[I];
        UI.Visible=Backup.Visible;
        UI.Selected=Backup.Selected;
        UI.Status=Backup.Status;
        Move({-390,3400,92});
    }
    if (At(1.f))
    {
        PC->Health=86;
        Photo(TEXT("CheckNorth"));
    }
    if (At(1.1f)) Move({-390,-3800,92});
    if (At(1.6f))
    {
        PC->Health=23;
        Photo(TEXT("CheckSouth"));
    }
    if (At(1.75f))
    {
        PC->Health=100;
        Progress=23;
        ApplyProgress();
        Move({5397.+1300*((Bay+1)%3),-2280,92},-90);
        PC->ServerUse();
        ensureAlways(PC->bPacking && !BonusCarrier && PC->Searching);
        PC->ServerPack(uint8(EJob::Goods),false);
        ensureAlways(!BonusCarrier);
        PC->SetPacking(false);
        ensureAlways(!PC->PendingSearch && PC->Identified.IsEmpty());
        PC->ServerUse();
        PC->ServerStart-=3;
        PC->AdvanceRummage();
        ensureAlways(!PC->Searching && PC->Identified.Contains(uint8(EJob::Goods)));
        PC->PackPointer({1144,247},true,false);
        PC->PackPointer({728,185},false,true);
        ensureAlways(!BonusCarrier);
        Take();
        ensureAlways(HasBonus(Op) && PackLoad(*this,*Op)==4);
        PC->ServerPack(uint8(EJob::Cash),false);
        ensureAlways(!Carrier);
        Move({12410,0,91});
        PC->ServerUse();
        ensureAlways(PC->bPacking && !Carrier);
        // The remaining cells cannot hold the 3x2 shipment with goods centered.
        PC->ServerPack(uint8(EJob::Goods),false,1,true);
        PC->PackPointer({1154,250},true,false,true);
        ensureAlways(!Carrier && !PC->DragItem && BonusCell==1);
        PC->ServerPack(uint8(EJob::Goods),false,0,true);
        PC->PackPointer({1154,250},true,false,true);
        ensureAlways(Carrier==Op && CashCell==(Rotated|2) && !PC->DragItem);
        PC->ServerPack(uint8(EJob::Cash),true);
        FInputKeyEventArgs EquipKey;
        EquipKey.Event=IE_Pressed;
        EquipKey.Key=EKeys::Three;
        PC->InputKey(EquipKey);
        ensureAlways(Op->WeaponSlot==2);
        EquipKey.Key=EKeys::One;
        PC->InputKey(EquipKey);
        ensureAlways(Op->WeaponSlot==0);
        for (const FVector2D Point : {FVector2D(90,440),FVector2D(90,580),FVector2D(265,450)})
        {
            const uint8 Expected=(Op->WeaponSlot+1)%3;
            PC->PackPointer(Point,true,false);
            PC->PackPointer(Point,false,true);
            ensureAlways(Op->WeaponSlot==Expected && !PC->DragItem && PC->bPacking);
        }
    }
    if (At(2.2f))
    {
        PC->PackPointer({1154,250},true,false);
        PC->PackPointer({805,360},false,false);
        ensureAlways(PC->DragItem==uint8(EJob::Cash) && !PC->bDragOut && !Carrier);
        Photo(TEXT("DragCarry"));
    }
    if (At(2.4f))
    {
        PC->PackPointer({392,361},false,false);
        Photo(TEXT("GridConflict"));
    }
    if (At(2.7f))
    {
        PC->PackPointer({392,361},false,true);
        ensureAlways(!Carrier && HasBonus(Op));
        PC->PackPointer({1154,250},true,false);
        FInputKeyEventArgs Rotate;
        Rotate.Key=EKeys::R;
        Rotate.Event=IE_Pressed;
        PC->InputKey(Rotate);
        PC->PackPointer({546,364},false,true);
        ensureAlways(Carrier==Op && CashCell==Rotated+2 && PackLoad(*this,*Op)==10);
        Photo(TEXT("GridTight"));
    }
    if (At(2.85f))
    {
        for (const FVector2D Point : {FVector2D(100,430),FVector2D(520,297),FVector2D(855,32),FVector2D(869,760)})
        {
            PC->PackPointer({546,364},true,false);
            PC->PackPointer(Point,false,true);
            ensureAlways(Carrier==Op && CashCell==Rotated+2 && !PC->DragItem);
        }
        PC->PackPointer({546,364},true,false);
        PC->PackPointer({805,360},false,false);
        ensureAlways(PC->bDragOut && PC->DragItem==uint8(EJob::Cash) && Carrier==Op);
        Photo(TEXT("DragDrop"));
    }
    if (At(2.98f))
    {
        PC->PackPointer({805,360},false,true);
        ensureAlways(!Carrier && HasBonus(Op));
        PC->PackPointer({405,382},true,false);
        PC->PackPointer({1259,315},false,true);
        ensureAlways(!BonusCarrier);
        Take();
        ensureAlways(Carrier==Op && PackLoad(*this,*Op)==6);
        Move({10400,1595,92});
        PC->ServerUse();
    }
    if (At(3.4f)) Photo(TEXT("PackSearch"));
    if (At(5.5f))
    {
        ensureAlways(!PC->Searching && PC->Identified.Contains(uint8(EJob::Jewels)));
        Photo(TEXT("PackReveal"));
    }
    if (At(5.9f))
    {
        PC->PackPointer({1154,250},true,false);
        PC->PackPointer({620,390},false,true);
        ensureAlways(HasBonus(Op) && PackLoad(*this,*Op)==7);
        // Move a single cell, then pick up the case by its second column.
        PC->PackPointer({620,390},true,false);
        PC->PackPointer({620,513},false,true);
        ensureAlways(BonusCell==11);
        PC->PackPointer({480,366},true,false);
        PC->PackPointer({480,442},false,true);
        ensureAlways(CashCell==4);
        PC->ServerPack(uint8(EJob::Cash),false,5,true);
        PC->ServerPack(uint8(EJob::Cash),false,10,true);
        ensureAlways(CashCell==4);
        PC->ServerPack(uint8(EJob::Cash),false,Rotated,true);
        ensureAlways(CashCell==Rotated && PackLoad(*this,*Op)==7);
    }
    if (At(6.2f)) Photo(TEXT("PackBoth"));
    if (At(6.6f))
    {
        PC->PackPointer({620,513},true,false);
        PC->PackPointer({1154,295},false,true);
        ensureAlways(Carrier==Op && !HasBonus(Op));
        PC->PackPointer({1154,250},true,false);
        PC->PackPointer({620,390},false,true);
        int32 W,H;
        PC->GetViewportSize(W,H);
        const float Footer=W>0 && H>0?(H/FPackView::Scale(W,H)-PackHeight)*.5f:0;
        PC->PackPointer({1360,770+Footer},true,false);
        ensureAlways(!PC->bPacking && Carrier==Op && HasBonus(Op));
        Move(Dock04::LoadingPoint());
        PC->ServerUse();
        PC->ServerUse();
        if (ensureAlways(!PC->bPacking && CargoValue()==26000 && !Carrier && !BonusCarrier))
            UE_LOG(LogTemp,Display,TEXT("Pack verified drag, rejection, drop, recovery, stow"));
        PC->ConsoleCommand(TEXT("quit"));
    }
}
