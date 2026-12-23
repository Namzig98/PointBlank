// Bottom left is people: the crew, then you. Bottom right is the gun in hand.
{
    const float PW=392,X=Near;
    // Crew plates stack upward so your own health never moves.
    float CrewY=Floor-(Op->Life?0:146);
    for (TActorIterator<ACoopOperator> It(GetWorld());It && !LabMode;++It)
    {
        const ACoopOperator* Mate=*It;
        if (Mate==Op || !Mate->GetPlayerState()) continue;
        const bool Down=Mate->Life==1,Dead=Mate->Life==2;
        const float RowH=Down?66:44;
        CrewY-=RowH+5;
        Block(X,CrewY,PW,RowH,Plate);
        if (Down) Block(X,CrewY,6,RowH,Red);
        Redline->Label(X+16,CrewY+3,NameOf(Mate),Dead?Muted:White,22,false,false,false,true);
        if (Dead)
        {
            Glyph(EArt::IconDead,X+PW-42,CrewY+8,26,Muted);
            Redline->Label(X+PW-52,CrewY+5,TEXT("Dead"),Muted,20,false,true);
            continue;
        }
        if (Down)
        {
            const float Left=FMath::Clamp(float(Mate->RescueEnd-Now),0.f,25.f);
            const FVector To=Mate->GetActorLocation()-Op->GetActorLocation();
            const float Turn=FRotator::NormalizeAxis(To.Rotation().Yaw-Op->GetControlRotation().Yaw);
            const TCHAR* Side=FMath::Abs(Turn)<20?TEXT("ahead"):FMath::Abs(Turn)>150?TEXT("behind you"):Turn<0?TEXT("to your left"):TEXT("to your right");
            Glyph(EArt::IconDown,X+PW-46,CrewY+2,32,Red);
            Redline->Label(X+PW-56,CrewY+3,FString::Printf(TEXT("Down, %d s"),FMath::CeilToInt32(Left)),Red,22,false,true,false,true);
            Redline->Label(X+16,CrewY+31,FString::Printf(TEXT("%.0f m %s"),To.Size2D()/100.,Side),White,20);
            Meter(X+6,CrewY+RowH-5,PW-6,5,Left/25,Red);
            continue;
        }
        const bool HasPrize=State->Carrier==Mate;
        if (HasPrize) Glyph(EArt::IconPayroll,X+PW-190,CrewY+7,26,Gold);
        Meter(X+PW-152,CrewY+15,96,10,Mate->Condition*.01f,Mate->Condition<=36?Red:White);
        Redline->Label(X+PW-14,CrewY+5,FString::FromInt(Mate->Condition),Mate->Condition<=36?Red:White,21,false,true,false,true);
    }

    if (Op->Life==1)
    {
        if (GetNetMode()!=NM_Standalone)
        {
            const float Left=FMath::Clamp(float(Op->RescueEnd-Now),0.f,25.f);
            const float DW=460,DX=(Wide-DW)*.5f,DY=High*.6f;
            Block(DX,DY,DW,112,Ink);
            Redline->Headline(DX+20,DY+6,TEXT("YOU'RE DOWN"),Red,48);
            Digits(DX+DW-20,DY+4,FString::FromInt(FMath::CeilToInt32(Left)),White,52);
            Redline->Label(DX+20,DY+68,TEXT("A teammate has to reach you before this runs out."),White,20);
            Meter(DX,DY+104,DW,8,Left/25,Red);
        }
        return;
    }
    if (Op->Life==2)
    {
        const FString Line=TEXT("You're dead. Watch the next teammate");
        const float DW=HintWidth(TEXT("Tab"),Line,22)+36;
        Block((Wide-DW)*.5f,Floor-46,DW,46,Plate);
        Hint((Wide-DW)*.5f+18,Floor-39,TEXT("Tab"),Line,22,White);
        return;
    }

    const bool Hurt=PC->Health<=36;
    const float Y=Floor-140;
    Block(X,Y,PW,140,Plate);
    if (Hurt) Block(X,Y,6,140,Red);
    const float BarW=(PW-124)*FMath::Min(1.f,Tune[FDockUI::HealthWidth]);
    Redline->Headline(X+94,Y-1,FString::FromInt(PC->Health),Hurt?Red:White,54,2);
    // Armor sits over health because it is spent first.
    const bool Vest=(PC->Kit&16)!=0;
    const bool JustBroke=Vest && PC->PlateHitsLeft<=0 && PC->bPlateHit && GetWorld()->GetTimeSeconds()-PC->LastStrike<.9;
    if (Vest && PC->PlateHitsLeft>0)
        for (int I=0;I<4;++I)
            Block(X+110+I*BarW/4,Y+14,BarW/4-4,11,I<PC->PlateHitsLeft?Mint:Well);
    else Redline->Label(X+110,Y+1,Vest?TEXT("Armor is gone"):TEXT("No armor"),JustBroke?Red:Muted,19);
    Meter(X+110,Y+30,BarW,20,PC->Health*.01f,Hurt?Red:White);

    // What you can still use, named. A spent kit drops off the row.
    float KitX=X+16;
    const float KitY=Y+63;
    if (PC->HealEnd>0)
    {
        const float Fraction=FMath::Clamp(1.f-float(PC->HealEnd-Now)/2.f,0.f,1.f);
        Glyph(EArt::IconTrauma,KitX,KitY+1,28,Mint);
        Redline->Label(KitX+38,KitY,TEXT("Treating. Hold still."),Mint,22);
        Meter(KitX+214,KitY+11,PW-246,9,Fraction,Mint);
    }
    else
    {
        if (PC->Kit&32)
        {
            if (PC->Health<100) KitX+=Hint(KitX,KitY,TEXT("H"),FString::Printf(TEXT("Heal %d"),FMath::Min(50,100-PC->Health)),21,Mint)+20;
            else { Glyph(EArt::IconTrauma,KitX,KitY+1,28,White); KitX+=42; }
        }
        if (PC->Kit&64) { Glyph(EArt::IconInjector,KitX,KitY+1,28,White); KitX+=42; }
        if (PC->Kit&HQ::PickKit) { Glyph(EArt::IconPick,KitX,KitY+1,28,White); KitX+=42; }
        if (KitX<=X+16) Redline->Label(KitX,KitY,TEXT("No kit left"),Muted,20);
    }
    if (!LabMode)
    {
        const int Load=PackLoad(*State,*Op),Room=PackCapacity(*Op);
        Block(X+16,Y+100,PW-32,1,Muted.CopyWithNewOpacity(.35f));
        Hint(X+16,Y+106,TEXT("I"),FString::Printf(TEXT("Bag, %d of %d cells"),Load,Room),20,Load>=Room?Gold:White);
        Redline->Label(X+PW-16,Y+105,Money(StashValue(*State,*Op)),Gold,23,false,true,false,true);
    }

    // Weapon
    const float GW=292,GX=Far-GW,GY=Floor-140;
    const int Ammo=View->Ammo(),Mag=FMath::Max(1,View->Spec().Capacity);
    const bool Low=Ammo*4<=Mag;
    const TCHAR* Guns[]={TEXT("9 mm pistol"),TEXT("5.56 carbine"),TEXT("7.62 rifle")};
    Block(GX,GY,GW,140,Plate);
    Redline->Label(GX+16,GY+8,Guns[FMath::Clamp<int>(View->WeaponSlot,0,2)],White,22,false,false,false,true);
    // Slots you were issued. The filled one is in hand.
    float SlotX=Far-14;
    for (int I=2;I>=0;--I)
    {
        if (View->GearMask() && !(View->GearMask()&(1<<I))) continue;
        const bool Held=I==View->WeaponSlot;
        SlotX-=26;
        Block(SlotX,GY+11,22,24,Held?Gold:Well);
        Redline->Label(SlotX+11,GY+11,FString::FromInt(I+1),Held?Deep:Muted,18,false,false,true,true);
    }
    const int Spare=View->GearMask()?View->ReserveRounds():Mag;
    const FString Reserve=FString::Printf(TEXT("%d spare"),Spare);
    Redline->Label(Far-16,GY+75,Reserve,Spare?White:Red,23,false,true);
    Digits(Far-32-Redline->TextWidth(Reserve,23),GY+24,FString::FromInt(Ammo),Ammo && !Low?White:Red,82);
    if (View->bReloading)
    {
        Redline->Label(GX+16,GY+107,TEXT("Reloading"),Gold,20);
        Meter(GX+108,GY+117,GW-124,8,View->ReloadProgress(),Gold);
    }
    else if (Low && Spare>0 && View==Op) Hint(GX+16,GY+104,TEXT("R"),TEXT("Reload"),20,Red);

    // Stealth read while crouched. The word carries it; the bar shows how close you are to being made.
    if (Night && View==Op && Op->bIsCrouched && !Packing)
    {
        const uint8 Level=PC->Exposure;
        const bool Watching=Level>0 && Level<=100;
        const FLinearColor Tint=Level==100 || Level==102?Red:Level?Gold:Mint;
        const TCHAR* Status=Level==102?TEXT("Pinning you down"):Level==101?TEXT("Searching for you"):
            Level==100?TEXT("Spotted"):Watching?TEXT("Being noticed"):TEXT("Hidden");
        const float EW=212,EX=(Wide-EW)*.5f,EY=High*.585f;
        Block(EX,EY,EW,46,Plate);
        Glyph(Level?EArt::IconSeen:EArt::IconHidden,EX+10,EY+6,28,Tint);
        Redline->Label(EX+48,EY+5,Status,Tint,22,false,false,false,true);
        Meter(EX,EY+40,EW,6,Watching?Level*.01f:Level>100?1.f:0.f,Tint);
    }

    // Aim feedback uses physical pixels, independent of the four scalable corner groups.
    if (View->HitTime>0)
    {
        const float Flash=FMath::Clamp(View->HitTime/.18f,0.f,1.f);
        const float Gap=(7+4*Flash*Flash)*ViewScale;
        const float Arm=(6+4*Flash)*ViewScale;
        const FLinearColor Mark=FLinearColor::LerpUsingHSV(CombatAmber,White,Flash*Flash).CopyWithNewOpacity(FMath::Min(1.f,Flash*3));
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
