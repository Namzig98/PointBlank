// Transient cues only. Keep sights, camera, movement and accuracy independent.
if (Op->Life!=2 && View==Op)
{
    const double LocalNow=GetWorld()->GetTimeSeconds();
    const float HurtAge=float(LocalNow-PC->LastStrike);
    const float PassAge=float(LocalNow-PC->LastFlyby);
    const float BeatAge=float(LocalNow-PC->LastPulse);
    if (Op->Life==1 || PC->Health<=35)
    {
        const float Beat=FMath::Exp(-BeatAge*9.f);
        const float Risk=Op->Life==1?.23f:FMath::Lerp(.14f,.045f,PC->Health/35.f);
        const FLinearColor Shade(.45f,.012f,.004f,Risk+.13f*Beat);
        RWash(0,H*.5f,.62f*W,H*2,Shade);
        RWash(W,H*.5f,.62f*W,H*2,Shade);
        RWash(W*.5f,H,W*1.8f,H*.55f,Shade);
        if (Op->Life==1) ScreenRect(FLinearColor(.12f,.005f,0,.24f),0,0,W,H);
    }
    // Preserve the world bearing when the player turns. A short broken arc
    // points toward a hit. A passing round only brushes the near screen edge.
    auto Bearing=[&](float Yaw){ return FMath::DegreesToRadians(Yaw-float(PC->GetControlRotation().Yaw)); };
    if (!Op->Life && PC->FirePressure>0 && PassAge>.64f && HurtAge<PassAge)
    {
        const auto PressureTint=CombatAmber.CopyWithNewOpacity(.14f*PC->FirePressure);
        for (float X : {0.f,W}) RWash(X,H*.48f,W*.42f,H*1.55f,PressureTint);
    }
    if (!Op->Life && PassAge<.24f && HurtAge>.18f)
    {
        const float Theta=Bearing(PC->FlybyYaw);
        const float Alpha=.18f*FMath::Square(1-PassAge/.24f);
        RWash(W*(.5f+.49f*FMath::Sin(Theta)),H*(.5f-.49f*FMath::Cos(Theta)),
            W*.47f,H*.83f,FLinearColor(.86f,.71f,.49f,Alpha));
    }
    if (HurtAge<.77f)
    {
        const float Alpha=1-FMath::SmoothStep(.11f,.77f,HurtAge);
        const float Theta=Bearing(PC->StrikeYaw);
        const auto Color=PC->bPlateHit?CombatAmber:Red;
        const float Radius=H*(.165f+.04f*FMath::Exp(-18*HurtAge));
        RWash(W*(.5f+.46f*FMath::Sin(Theta)),H*(.5f-.46f*FMath::Cos(Theta)),
            W*.79f,H*1.24f,Color.CopyWithNewOpacity(.46f*Alpha));
        for (int I=-5;I<=5;++I)
        {
            const float A=Theta+.075f*I;
            const float Breadth=Radius*.078f;
            const float Taper=1-.16f*FMath::Abs(I);
            const float Thickness=(1.4f+4*Taper)*ViewScale;
            Redline->Image(nullptr,(W*.5f+Radius*FMath::Sin(A)-Breadth*.5f)/Scale,
                (H*.5f-Radius*FMath::Cos(A)-Thickness*.5f)/Scale,Breadth/Scale,Thickness/Scale,
                Color.CopyWithNewOpacity(Alpha*Taper),FMath::RadiansToDegrees(A));
        }
    }
}
