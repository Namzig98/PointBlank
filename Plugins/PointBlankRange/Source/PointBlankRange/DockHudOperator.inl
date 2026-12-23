// Bottom left is people: the crew, then you. Bottom right is the gun in hand.
{
    const float X=Near;
    // Crew lines stack upward so your own health never moves.
    float CrewY=Floor-(Op->Life?0:166);
    const int Mates=LabMode?0:HudCrewSize-1;
    Dim(X+150,Floor-100-Mates*16,1150,620+Mates*70,Dusk);
    for (TActorIterator<ACoopOperator> It(GetWorld());It && !LabMode;++It)
    {
        const ACoopOperator* Mate=*It;
        if (Mate==Op || !Mate->GetPlayerState()) continue;
        const bool Down=Mate->Life==1,Dead=Mate->Life==2;
        CrewY-=Down?72:40;
        if (Down)
        {
            const float Left=FMath::Clamp(float(Mate->RescueEnd-Now),0.f,25.f);
            const FVector To=Mate->GetActorLocation()-Op->GetActorLocation();
            const float Turn=FRotator::NormalizeAxis(To.Rotation().Yaw-Op->GetControlRotation().Yaw);
            const TCHAR* Side=FMath::Abs(Turn)<20?TEXT("ahead"):FMath::Abs(Turn)>150?TEXT("behind you"):Turn<0?TEXT("to your left"):TEXT("to your right");
            Redline->Headline(X,CrewY+4,(NameOf(Mate)+TEXT(" is down")).ToUpper(),Red,24);
            Redline->Label(X+Redline->HeadlineWidth((NameOf(Mate)+TEXT(" is down")).ToUpper(),24)+14,CrewY-2,
                FString::Printf(TEXT("%.0f m %s"),To.Size2D()/100.,Side),White,24,false,false,false,true);
            Slashes(X,CrewY+38,25,Left,11,22,Red);
            continue;
        }
        const FString MateName=NameOf(Mate);
        Redline->Label(X,CrewY,MateName,Dead?Muted:White,25,false,false,false,true);
        // Leave room for wider display names and small-viewport font rounding.
        const float MX=X+FMath::Max(192.f,Redline->TextWidth(MateName,25,true)+18.f);
        if (Dead)
        {
            Glyph(EArt::IconDead,MX,CrewY+2,28,Muted);
            Redline->Label(MX+38,CrewY+1,TEXT("Dead"),Muted,23,false,false,false,true);
            continue;
        }
        const bool Weak=Mate->Condition<=36;
        Slashes(MX,CrewY+6,10,Mate->Condition*.1f,11,24,Weak?Red:White);
        Redline->Label(MX+122,CrewY+1,FString::FromInt(Mate->Condition),Weak?Red:White,23,false,false,false,true);
        if (State->Carrier==Mate)
        {
            Glyph(EArt::IconPayroll,MX+168,CrewY+3,28,Gold);
            Redline->Label(MX+204,CrewY+1,TEXT("Payroll"),Gold,23,false,false,false,true);
        }
        else for (const auto* Mark:VisibleMarks)
        {
            if (Mark->Caller.Get()!=Mate) continue;
            // A crew member may be watching another door. Give a bearing only
            // while the same point is unobstructed from this operator's eyes.
            const FRotator Turn=((Mark->Point-Op->EyePosition()).Rotation()-Op->GetControlRotation()).GetNormalized();
            const TCHAR* Bearing=FMath::Abs(Turn.Yaw)>145?TEXT("Mark behind"):
                Turn.Yaw>40?TEXT("Mark right"):Turn.Yaw<-40?TEXT("Mark left"):
                Turn.Pitch>28?TEXT("Mark above"):Turn.Pitch<-28?TEXT("Mark below"):nullptr;
            if (Bearing) Redline->Label(MX+168,CrewY+1,Bearing,Mint,23,false,false,false,true);
            break;
        }
    }

    if (Op->Life==1)
    {
        if (GetNetMode()!=NM_Standalone)
        {
            const float Left=FMath::Clamp(float(Op->RescueEnd-Now),0.f,25.f),DY=High*.56f;
            Dim(Wide*.5f,DY+60,1300,460,Dusk);
            Lockup(Wide*.5f,DY,TEXT("YOU'RE"),TEXT("DOWN"),66,White,1);
            Slashes(Wide*.5f-200,DY+92,25,Left,16,34,Red);
            Redline->Label(Wide*.5f,DY+136,FString::Printf(TEXT("%d seconds for someone to reach you"),FMath::CeilToInt32(Left)),White,25,false,false,true,true);
        }
        return;
    }
    if (Op->Life==2)
    {
        const FString Line=TEXT("You're dead. Watch the next teammate");
        const float DW=HintWidth(TEXT("Tab"),Line,25);
        Dim(Wide*.5f,Floor-20,DW*1.8f,170,Dusk);
        Hint((Wide-DW)*.5f,Floor-40,TEXT("Tab"),Line,25,White);
        return;
    }

    const bool Hurt=PC->Health<=36;
    const float Y=Floor-146,BarX=X+132,Pitch=11*Tune[FDockUI::HealthWidth];
    Redline->Headline(X+116,Y,FString::FromInt(PC->Health),Hurt?Red:White,62,2);
    // Armor sits over health because it is spent first.
    const bool Vest=(PC->Kit&16)!=0;
    const bool JustBroke=Vest && PC->PlateHitsLeft<=0 && PC->bPlateHit && GetWorld()->GetTimeSeconds()-PC->LastStrike<.9;
    if (Vest && PC->PlateHitsLeft>0)
        for (int I=0;I<4;++I)
        {
            const float AX=BarX+I*Pitch*6.25f,AW=Pitch*6.6f;
            Art(EArt::Rip,AX+2,Y-7+3,AW,17,Coal);
            Art(EArt::Rip,AX,Y-7,AW,17,I<PC->PlateHitsLeft?Mint:White.CopyWithNewOpacity(.17f));
        }
    else Redline->Label(BarX,Y-17,Vest?TEXT("Armor is gone"):TEXT("No armor"),JustBroke?Red:Muted,21,false,false,false,true);
    Slashes(BarX,Y+15,25,PC->Health*.25f,Pitch,46,Hurt?Red:White);

    // What you can still use, named. A spent kit drops off the row.
    float KitX=X;
    const float KitY=Y+78;
    if (PC->HealEnd>0)
    {
        const float Fraction=FMath::Clamp(1.f-float(PC->HealEnd-Now)/2.f,0.f,1.f);
        Glyph(EArt::IconTrauma,KitX,KitY,32,Mint);
        Redline->Label(KitX+44,KitY-1,TEXT("Treating. Hold still."),Mint,24,false,false,false,true);
        Slashes(KitX+238,KitY+4,15,Fraction*15,11,24,Mint);
    }
    else
    {
        if (PC->Kit&32)
        {
            if (PC->Health<100) KitX+=Hint(KitX,KitY-2,TEXT("H"),FString::Printf(TEXT("Heal %d"),FMath::Min(50,100-PC->Health)),24,Mint)+22;
            else { Glyph(EArt::IconTrauma,KitX,KitY,32,White); KitX+=46; }
        }
        if (PC->Kit&64) { Glyph(EArt::IconInjector,KitX,KitY,32,White); KitX+=46; }
        if (PC->Kit&HQ::PickKit) { Glyph(EArt::IconPick,KitX,KitY,32,White); KitX+=46; }
        if (Night && View==Op && !Packing && !Op->Life && !State->bLeaving && !PC->bBoltSpent)
        {
            if (FDockBolts::Available(*State,*PC,*Op))
            {
                const bool Blocked=PC->BoltBlockedUntil>GetWorld()->GetTimeSeconds();
                Hint(KitX,KitY,TEXT("Q"),Blocked?TEXT("No clear throw"):TEXT("Toss bolt to distract (1)"),22,Blocked?Gold:White);
            }
            else Redline->Label(KitX,KitY,TEXT("1 bolt left"),Muted,22);
        }
        else if (KitX<=X) Redline->Label(KitX,KitY,TEXT("No kit left"),Muted,22);
    }
    if (!LabMode)
    {
        const int Load=PackLoad(*State,*Op),Room=PackCapacity(*Op);
        const float BagW=Hint(X,Y+118,TEXT("I"),FString::Printf(TEXT("Bag %d of %d"),Load,Room),24,Load>=Room?Gold:White);
        Redline->Label(X+BagW+16,Y+119,Money(StashValue(*State,*Op)),Gold,24,false,false,false,true);
        // Teach a first crew mark at insertion, then clear the hint for contact.
        if ((Night || State->IsTraining()) && HudCrewSize>1 && !Alarmed && !PC->NextMarkInput && !Packing && View==Op &&
            Seconds>(Night?ADock04State::NightSeconds:300)-18 && PC->Health==100)
            Hint(X+BagW+145,Y+118,TEXT("MMB"),TEXT("Mark for crew"),22,Mint);
    }

    // Weapon. The row under the count is the magazine itself.
    const int Ammo=View->Ammo(),Mag=FMath::Max(1,View->Spec().Capacity);
    const bool Low=Ammo*4<=Mag;
    const TCHAR* Guns[]={TEXT("9 mm pistol"),TEXT("5.56 carbine"),TEXT("7.62 rifle")};
    const float MagW=Mag*9.f;
    Dim(Far-90,Floor-70,1000,620,Dusk);
    const int Spare=View->GearMask()?View->ReserveRounds():Mag;
    Redline->Headline(Far,Y+34,FString::FromInt(Spare),Spare?Muted:Red,32,2);
    Digits(Far-Redline->HeadlineWidth(FString::FromInt(Spare),32)-20,Y-20,FString::FromInt(Ammo),Low?Red:White,86);
    if (View->bReloading)
    {
        Slashes(Far-MagW,Y+82,Mag,View->ReloadProgress()*Mag,9,26,Gold);
        Redline->Label(Far,Y+118,TEXT("Reloading"),Gold,24,false,true,false,true);
    }
    else
    {
        Slashes(Far-MagW,Y+82,Mag,Ammo,9,26,Low?Red:White);
        const TCHAR* Gun=Guns[FMath::Clamp<int>(View->WeaponSlot,0,2)];
        Redline->Label(Far,Y+118,Gun,White,24,false,true,false,true);
        if (Low && Spare>0 && View==Op)
            Hint(Far-Redline->TextWidth(Gun,24,true)-26-HintWidth(TEXT("R"),TEXT("Reload"),24),Y+118,TEXT("R"),TEXT("Reload"),24,Red);
    }

    // Stealth read while crouched. The word carries it; the cuts show how close you are to being made.
    if (Night && View==Op && Op->bIsCrouched && !Packing)
    {
        const uint8 Level=PC->Exposure;
        const bool Watching=Level>0 && Level<=100;
        const FLinearColor Tint=Level==100 || Level==102?Red:Level?Gold:Mint;
        const TCHAR* Status=Level==102?TEXT("Pinning you down"):Level==101?TEXT("Searching for you"):
            Level==100?TEXT("Spotted"):Watching?TEXT("Being noticed"):TEXT("Hidden");
        const float EY=High*.575f,EW=Redline->TextWidth(Status,25,true)+42;
        Dim(Wide*.5f,EY+26,420,170,.66f*Dusk);
        Glyph(Level?EArt::IconSeen:EArt::IconHidden,(Wide-EW)*.5f,EY+3,31,Tint);
        Redline->Label((Wide-EW)*.5f+42,EY,Status,Tint,25,false,false,false,true);
        if (Watching) Slashes(Wide*.5f-85,EY+38,15,Level*.15f,11.5f,24,Tint);
    }

    // Aim feedback uses physical pixels, independent of the four scalable corner groups.
    if (View->HitTime>0)
    {
        const float Flash=FMath::Clamp(View->HitTime/.18f,0.f,1.f);
        const float Gap=(7+4*Flash*Flash)*ViewScale;
        const float Arm=(6+4*Flash)*ViewScale;
        const FLinearColor Mark=FLinearColor::LerpUsingHSV(Gold,White,Flash*Flash).CopyWithNewOpacity(FMath::Min(1.f,Flash*3));
        for (int SX : {-1,1}) for (int SY : {-1,1})
            Redline->Image(nullptr,(W*.5f+SX*Gap-Arm*.5f)/Scale,(H*.5f+SY*Gap-ViewScale)/Scale,
                Arm/Scale,2*ViewScale/Scale,Mark,SX*SY*45.f);
    }
    if (View->Sight()<.65f && !View->bReloading)
    {
        ScreenRect(FLinearColor(0,0,0,.5f),W*.5f-3,H*.5f-3,6,6);
        ScreenRect(White,W*.5f-2,H*.5f-2,4,4);
    }
}
