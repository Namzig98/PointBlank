// Use real guard hit processing in the close-approach scene.
TActorIterator<ADockGuard> Subject(GetWorld());
auto* OwnerPC=CastChecked<ADock04Controller>(GetWorld()->GetFirstPlayerController());
auto* Shooter=Cast<ACoopOperator>(OwnerPC->GetPawn());
if (!Subject || !Shooter) return;
auto& G=**Subject;
static int InjuryStage=0;
static double At=GetWorld()->GetTimeSeconds();
static FVector Start;
const double PhaseSeconds=GetWorld()->GetTimeSeconds()-At;
if (InjuryStage>=11) return;
static ACameraActor* Observer=nullptr;
if (!Observer) Observer=GetWorld()->SpawnActor<ACameraActor>();
const FVector View(-2090,-620,190);
Observer->SetActorLocationAndRotation(View,(G.GetActorLocation()+FVector(0,0,60)-View).Rotation());
Observer->GetCameraComponent()->SetFieldOfView(65);
OwnerPC->SetViewTarget(Observer);
if (PhaseSeconds>18)
{
    UE_LOG(LogTemp,Error,TEXT("NS11C injury timeout phase=%d root=%s goal=%s blocked=%d knee=%d ground=%d drag=%.2f pulling=%d"),
        InjuryStage,*G.GetActorLocation().ToCompactString(),*G.CrawlGoal.ToCompactString(),G.Stance.Blocked,G.Stance.Knee,G.Stance.Grounded,G.Stance.DragWeight,G.Stance.Pulling);
    return;
}
auto Strike=[&](FName Bone)
{
    FHitResult Hit;
    Hit.Component=G.Body;
    Hit.BoneName=Bone;
    Hit.Location=Hit.ImpactPoint=G.Body->GetSocketLocation(Bone);
    Hit.TraceStart=Shooter->EyePosition();
    Hit.Normal=Hit.ImpactNormal=(Hit.TraceStart-Hit.ImpactPoint).GetSafeNormal();
    Hit.bBlockingHit=true;
    ensureAlways(G.ReceiveShot(Hit,2));
};
auto RetryScene=[&]()
{
    FInputKeyEventArgs Retry;
    Retry.Event=IE_Pressed;
    Retry.Key=EKeys::F9;
    OwnerPC->InputKey(Retry);
};
auto Injure=[&](bool Right)
{
    if (!Right)
    {
        G.RunVelocity=FVector(0,165,0);
        G.RunSpeed=165;
        G.Moving=true;
    }
    for (int I=0;I<5 && (Right?G.Function.RightLeg:G.Function.LeftLeg)>.001f;++I)
        Strike(Right?TEXT("calf_r"):TEXT("calf_l"));
};
if ((InjuryStage==0 && PhaseSeconds>.6) || (InjuryStage==2 && PhaseSeconds>.7))
{
    const bool Second=InjuryStage==2;
    Injure(false);
    if (Second) Injure(true);
    UE_LOG(LogTemp,Display,TEXT("NS11C injury phase=%d L=%.2f R=%.2f down=%d knee=%d ground=%d"),
        InjuryStage,G.Function.LeftLeg,G.Function.RightLeg,G.bDown,G.Stance.Knee,G.Stance.Grounded);
    ensureAlways(!G.bDown && (Second?G.Stance.Grounded:G.DeadLeg()));
    Start=G.GetActorLocation();
    At=GetWorld()->GetTimeSeconds();
    ++InjuryStage;
}
else if (InjuryStage==1 || InjuryStage==3)
{
    const double Distance=FVector::Dist2D(Start,G.GetActorLocation());
    const bool Active=InjuryStage==1?G.Stance.DragWeight>.6f:G.Stance.Retreat>40;
    static bool Captured=false;
    if (!Captured && Active && Distance>42)
    {
        FScreenshotRequest::RequestScreenshot(InjuryStage==1?TEXT("GuardDrag.png"):TEXT("GuardCrawl.png"),true,false);
        Captured=true;
    }
    if (InjuryStage==1?G.Hiding:G.Stance.Arrived)
    {
        UE_LOG(LogTemp,Display,TEXT("NS11C injury moving phase=%d distance=%.1f goal=%s protectedGoal=%d pull=%.1f"),
            InjuryStage,Distance,*G.CrawlGoal.ToCompactString(),G.bShelteredGoal,G.Stance.Retreat);
        ensureAlways(Captured && Distance>62 && G.bShelteredGoal && !G.bDown);
        Captured=false;
        if (InjuryStage==1) RetryScene();
        ++InjuryStage;
        At=GetWorld()->GetTimeSeconds();
    }
}
else if (InjuryStage==4 && PhaseSeconds>.5)
{
    ensureAlways(G.Stance.Arrived && !G.bDown && G.Reports>0);
    RetryScene();
    ++InjuryStage;
    At=GetWorld()->GetTimeSeconds();
}
else if (InjuryStage==5 && PhaseSeconds>.6)
{
    Injure(false);
    Injure(true);
    for (int I=0;I<3 && G.Function.RightArm>=G.Function.MinimumGrip;++I) Strike(TEXT("upperarm_r"));
    ensureAlways(!G.bDown && G.Function.Hand==1 && G.Stance.Grounded);
    ++InjuryStage;
    At=GetWorld()->GetTimeSeconds();
}
else if (InjuryStage==6 && G.Reports>0)
{
    ensureAlways(G.Function.Hand==1 && G.bSaw && G.Stance.Clear && G.Stance.Grounded && !G.bDown);
    FScreenshotRequest::RequestScreenshot(TEXT("GuardGroundFire.png"),true,false);
    ++InjuryStage;
    At=GetWorld()->GetTimeSeconds();
}
else if (InjuryStage==7 && PhaseSeconds>.45)
{
    RetryScene();
    ++InjuryStage;
    At=GetWorld()->GetTimeSeconds();
}
else if (InjuryStage==8 && PhaseSeconds>.5)
{
    for (int I=0;I<3 && G.Function.LeftArm>=G.Function.MinimumGrip;++I) Strike(TEXT("upperarm_l"));
    ensureAlways(!G.bDown);
    for (int I=0;I<3 && !G.bDown;++I) Strike(TEXT("upperarm_r"));
    ensureAlways(G.bDown && G.Dead && !G.Function.Hand && G.LimbTrauma<3.2f);
    ++InjuryStage;
    At=GetWorld()->GetTimeSeconds();
}
else if (InjuryStage==9 && PhaseSeconds>.5)
{
    ensureAlways(G.Reaction->State==ECombatReaction::Collapsed);
    RetryScene();
    ++InjuryStage;
    At=GetWorld()->GetTimeSeconds();
}
else if (InjuryStage==10 && PhaseSeconds>.5)
{
    int Count=0;
    while (!G.bDown && Count<12)
    {
        Strike(TEXT("calf_l"));
        ++Count;
    }
    ensureAlways(Count==8 && G.bDown && G.Dead && G.Function.Hand);
    UE_LOG(LogTemp,Display,TEXT("NS11C injury verified oneArm=1 bothArmsDown=1 repeatedLegHits=%d"),Count);
    ++InjuryStage;
}
