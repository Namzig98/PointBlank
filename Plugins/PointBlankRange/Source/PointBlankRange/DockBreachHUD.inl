// Inside ADock04HUD::DrawHUD. Keep the sight picture clear.
if (!Op->Life && View==Op && !Prompt && State->Route && !State->bBreached)
{
    const double Elapsed=Now-State->BreachStart;
    const float Y=H*.68f;
    if (State->BreachPhase==3 && FVector::DistSquared(Op->GetActorLocation(),FVector(9000,0,142))<FMath::Square(2200.))
        Banner(FString::Printf(TEXT("BREACH    %.1f"),FMath::Max(0.,3.-Elapsed)),Red,Y);
    else if (State->CanBreach(*Op))
    {
        if (State->BreachPhase==4) Banner(TEXT("SCAN MISSED   /   Retry"),Red,Y);
        else if (State->Breacher && State->Breacher!=Op)
            Banner(TEXT("Crew operating lock"),Muted,Y);
        else if (State->BreachPhase==1 || State->BreachPhase==2)
        {
            const bool Scan=State->BreachPhase==2;
            const float Fill=FMath::Clamp(float(Elapsed)/2.f,0.f,1.f);
            const bool Release=Scan && Elapsed>=1.05 && Elapsed<=1.85;
            Banner(Scan?(Release?TEXT("RELEASE F"):TEXT("Release F in the green zone")):TEXT("Hold E   /   C4"),Release?Mint:White,Y);
            ScreenRect(Ink,W*.5f-146,Y+32,292,18);
            ScreenRect(Muted,W*.5f-140,Y+38,280,6);
            if (Scan) ScreenRect(Mint,W*.5f+7,Y+37,112,8);
            ScreenRect(Gold,W*.5f-140+(Scan?Fill*280:0),Y+34,Scan?4:Fill*280,14);
        }
        else if (State->bHasBadge || State->bHasCharge)
        {
            FString Choice=State->bHasBadge?TEXT("[F] Hold to scan manager card"):TEXT("");
            if (State->bHasCharge)
            {
                if (!Choice.IsEmpty()) Choice+=TEXT("     /     ");
                Choice+=TEXT("[E] Hold to use C4");
            }
            Banner(Choice,Gold,Y);
        }
    }
}
