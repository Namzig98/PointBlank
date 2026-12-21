// -Dock04Check -Dock04District -Dock04Finds
void ADock04State::CheckFinds(float Dt)
{
    auto* PC=Cast<ADock04Controller>(GetWorld()->GetFirstPlayerController());
    auto* Op=PC?Cast<ACoopOperator>(PC->GetPawn()):nullptr;
    if (!Op || !Route || Finds.Num()!=FindCount || !RaidId.IsValid()) return;
    if (GetNetMode()!=NM_Standalone)
    {
        if (PlayerArray.Num()!=4 || ReviewIndex==3) return;
        if (HasAuthority() && ReviewIndex<0)
        {
            int N=0;
            for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
                if (!It->Get()->GetPawn()) return;
            for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
            {
                const FVector Offset=FRotator(0,N++*90.,0).Vector()*158;
                ensureAlways(It->Get()->GetPawn()->TeleportTo(Lockboxes[0]+Offset+FVector(0,0,6),FRotator::ZeroRotator));
            }
        }
        if (ReviewIndex<0 && NearbyFinds(*this,*Op).Contains(EJob(FirstFind)))
        {
            PC->ServerUse();
            ReviewIndex=0;
        }
        if (ReviewIndex==0 && PC->Identified.Contains(FirstFind))
        {
            ReviewTime+=Dt;
            if (ReviewTime<(HasAuthority()?2.5f:1.5f)) return;
            ReviewTime=0;
            PC->ServerPack(FirstFind,false);
            ReviewIndex=1;
        }
        if (ReviewIndex==1 && Finds[0].Holder)
        {
            if (Finds[0].Holder==Op) PC->ServerPack(FirstFind,false,6,true);
            ReviewIndex=2;
        }
        if (ReviewIndex==2 && Finds[0].Holder && Finds[0].Cell==6)
        {
            if (ReviewTime==0 && Finds[0].Holder!=Op) PC->ServerPack(FirstFind,false,1,true);
            ReviewTime+=Dt;
            if (ReviewTime<1) return;
            if (ensureAlways(PocketCount(*this,*Op)==(Finds[0].Holder==Op?1:0)))
                UE_LOG(LogTemp,Display,TEXT("Lockbox verified cell=6 claimant=%s winner=%s"),*Op->GetName(),*Finds[0].Holder->GetName());
            ReviewIndex=3;
        }
        return;
    }
    ReviewTime+=Dt;
    auto At=[&](float T){return ReviewTime>=T && ReviewTime-Dt<T;};
    auto Photo=[](const TCHAR* Name)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("Dock04Photos")))
            FScreenshotRequest::RequestScreenshot(FString(TEXT("UMG_"))+Name,true,false);
    };
    if (At(.35f)) Photo(TEXT("AlleySpawn"));
    if (At(.46f)) PC->SetControlRotation(FRotator(-8,180,0));
    if (At(.70f)) Photo(TEXT("AlleyVan"));
    if (At(.76f))
    {
        for (int I=0; I<FindCount; I+=PerBox)
        {
            TSet<uint8> Types;
            for (int J=0;J<PerBox;++J)
                if (Finds[I+J].Type)
                {
                    ensureAlways(!Types.Contains(Finds[I+J].Type));
                    Types.Add(Finds[I+J].Type);
                }
            ensureAlways(Types.Num()>=2);
            bool Accessible=false;
            for (int J=0;J<4;++J)
            {
                const FVector P=Lockboxes[I/PerBox]+FRotator(0,90.*J,0).Vector()*150+FVector(0,0,6);
                if (Op->TeleportTo(P,FRotator::ZeroRotator) && NearbyFinds(*this,*Op).Contains(EJob(FirstFind+I)))
                { Accessible=true; break; }
            }
            ensureAlwaysMsgf(Accessible,TEXT("Unreachable lockbox %d"),I/PerBox+1);
        }
        ensureAlways(Op->TeleportTo(Lockboxes[0]+FVector(0,-160,6),FRotator::ZeroRotator));
        PC->SetControlRotation(FRotator(-25,90,0));
    }
    if (At(.93f)) Photo(TEXT("DockLockbox"));
    if (At(1.f))
    {
        PC->ServerUse();
        PC->PackPointer({1079,255},true,false,true);
        ensureAlways(!PC->DragItem && PC->Searching==FirstFind && !Finds[0].Holder);
    }
    if (At(1.25f)) Photo(TEXT("ClockSearching"));
    if (At(3.f))
    {
        ensureAlways(PC->Identified.Num()==1 && PC->Searching==FirstFind+1);
        const FPackView Layout(*this,*Op);
        const auto Unknown=Layout.ItemRect(1,*PC);
        ensureAlways(Unknown.Width()==Pitch-3 && Unknown.Height()==Pitch-3);
        const auto Size=ShapeOf(*this,EJob(FirstFind));
        for (int Y=0;Y<Size.Y;++Y) for (int X=0;X<Size.X;++X)
            ensureAlways(Layout.Hit({double(BoxX+X*Pitch+12),double(BoxY+Y*Pitch+12)},0,*PC)==EJob(FirstFind));
        Photo(TEXT("DockRummage"));
    }
    if (At(3.2f))
    {
        PC->PackPointer({1079,255},true,false);
        PC->PackPointer({380,386},false,true);
        ensureAlways(Finds[0].Holder==Op);
        PC->ServerStoreFind(FirstFind,1,0); // out of reach
        PC->ServerStoreFind(FirstFind,0,AutoCell);
        PC->PackPointer({380,386},true,false);
        PC->PackPointer({1233,255},false,true); // occupied
        ensureAlways(Finds[0].Holder==Op && Finds[0].Drop.IsZero());
        PC->PackPointer({380,386},true,false);
        PC->PackPointer({1079,255},false,true);
        ensureAlways(!Finds[0].Holder && Finds[0].Drop.IsZero() && Finds[0].BoxCell==0);
        PC->PackPointer({1079,255},true,false,true);
        ensureAlways(Finds[0].Holder==Op);
        PC->SetPacking(false);
        PC->ServerUse();
        ensureAlways(PC->Searching==FirstFind+1);
    }
    if (At(5.1f))
    {
        const FPackView Layout(*this,*Op);
        ensureAlways(Layout.Hit({1079,255},0,*PC)==EJob::None);
        ensureAlways(Layout.Hit({1233,255},0,*PC)==EJob(FirstFind+1));
        PC->PackPointer({1233,255},true,false,true);
        ensureAlways(!PC->DragItem && Finds[1].Holder==Op);
        PC->PackPointer({885,413},false,true);
        PC->ServerPack(FirstFind+1,false);
        const auto D1=ShapeOf(*this,EJob(FirstFind)),D2=ShapeOf(*this,EJob(FirstFind+1));
        ensureAlways(PackLoad(*this,*Op)==D1.X*D1.Y+D2.X*D2.Y);
        PC->PackPointer({380,386},true,false);
        PC->PackPointer({885,413},false,true);
        ensureAlways(!Finds[0].Holder && !PC->DragItem);
        PC->ServerPack(FirstFind,false);
        ensureAlways(PocketCount(*this,*Op)==2);
        Photo(TEXT("DockValuables"));
    }
    if (At(5.35f))
    {
        PC->SetPacking(false);
        // Empty any remaining slots using the authority test driver, then restore
        // the extra finds before the two-item settlement below.
        for (int I=2;I<PerBox;++I) if (Finds[I].Type)
        {
            PC->Identified.Add(FirstFind+I);
            PC->ServerPack(FirstFind+I,false);
        }
        ensureAlways(NearbyFinds(*this,*Op).IsEmpty());
        PC->ServerUse();
        ensureAlways(PC->bPacking && FPackView(*this,*Op).BoxIndex==0);
        PC->PackPointer({380,386},true,false);
        PC->bRotateItem=true;
        PC->PackPointer({1233,409},false,true);
        ensureAlways(!Finds[0].Holder && Finds[0].Drop.IsZero() && Finds[0].BoxCell==(Rotated|10));
        PC->SetPacking(false);
        PC->ServerUse();
        PC->PackPointer({1233,409},true,false,true);
        ensureAlways(Finds[0].Holder==Op);
        Photo(TEXT("DockEmpty"));
    }
    if (At(5.48f))
    {
        for (int I=2;I<PerBox;++I) if (Finds[I].Type) PC->ServerStoreFind(FirstFind+I,0,Finds[I].BoxCell);
        ensureAlways(PocketCount(*this,*Op)==2);
        UE_LOG(LogTemp,Display,TEXT("Lockbox checked empty reopen, blocked return, rotated store and recovery"));
    }
    if (At(5.6f))
    {
        PC->SetPacking(false);
        ensureAlways(StashValue(*this,*Op)==Catalog[Finds[0].Type-1].Value+Catalog[Finds[1].Type-1].Value);
        Photo(TEXT("PersonalStash"));
    }
    if (At(5.85f))
    {
        const int Expected=Catalog[Finds[0].Type-1].Value+Catalog[Finds[1].Type-1].Value;
        ensureAlways(Op->TeleportTo(Dock04::LoadingPoint(),FRotator::ZeroRotator));
        PC->ServerUse();
        PC->ServerUse();
        ensureAlways(StashValue(*this,*Op)==0 && CargoValue()==Expected);
        Photo(TEXT("StashUnloaded"));
    }
    if (At(6.1f))
    {
        const int Expected=Catalog[Finds[0].Type-1].Value+Catalog[Finds[1].Type-1].Value;
        if (ensureAlways(CargoValue()==Expected && !PackLoad(*this,*Op) && LoadedCount()==0))
            UE_LOG(LogTemp,Display,TEXT("Lockbox verified 12 locations, sequence, resume, recovery and stow $%d"),Expected);
        Progress|=Delivered;
        Deadline=float(GetServerWorldTimeSeconds())-.01f;
        TickEscape();
        ensureAlways(Outcome==1 && PC->Payout==18000+Expected);
        PC->ConsoleCommand(TEXT("quit"));
    }
}
