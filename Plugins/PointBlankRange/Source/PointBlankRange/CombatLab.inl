// Solo development only. The lab reuses Night Shift geometry and the live combat actors.
namespace CombatLab
{
struct FDefinition { const TCHAR* Key; const TCHAR* Label; float Floor,Ceiling; };
constexpr FDefinition Knobs[]={
    {TEXT("Lift"),TEXT("Muzzle climb"),0,2.5f},{TEXT("Drift"),TEXT("Side kick"),0,3},
    {TEXT("Return"),TEXT("Recovery speed"),.35f,2.5f},{TEXT("Camera"),TEXT("Camera kick"),0,2},
    {TEXT("Snap"),TEXT("Weapon snap"),0,2},{TEXT("Raise"),TEXT("ADS speed"),.4f,2},
    {TEXT("Flinch"),TEXT("Impact reaction"),0,2},{TEXT("Pressure"),TEXT("Suppression"),0,2},
    {TEXT("Spread"),TEXT("Guard spread"),.25f,3},{TEXT("Tracking"),TEXT("Guard tracking"),.25f,2},
    {TEXT("Shot"),TEXT("Gunshots"),0,1.5f},{TEXT("Contact"),TEXT("Impacts"),0,2},
    {TEXT("Pass"),TEXT("Passing rounds"),0,2},{TEXT("Damage"),TEXT("Hurt sound"),0,2},
    {TEXT("Pulse"),TEXT("Heartbeat"),0,2}
};
static_assert(UE_ARRAY_COUNT(Knobs)==Count);
constexpr int Pages[]={0,Flinch,Shot,Count};
const TCHAR* const Weapons[]={TEXT("PISTOL"),TEXT("5.56 CARBINE"),TEXT("7.62 RIFLE")};
const TCHAR* const Scenes[]={TEXT("TARGET LANE"),TEXT("LOADING DUEL"),TEXT("WAREHOUSE"),TEXT("CLOSE APPROACH"),TEXT("BREAK CONTACT")};
struct FSession
{
    int Scene=0,Page=0,Row=0,Shots=0,Hits=0;
    bool WaitingForStand=false;
    double ResetAt=0,PollAt=0;
    bool Armor=false;
    FString Last,Note;
};
FSession Lab;
bool CheckMode(){return FParse::Param(FCommandLine::Get(),TEXT("CombatLabCheck"));}
FString File(){return FPaths::ProjectSavedDir()/(CheckMode()?TEXT("Dock04/CombatTest.ini"):TEXT("Dock04/Combat.ini"));}
FString Key(int K,int Gun)
{
    return K<=Raise?FString::Printf(TEXT("W%d.%s"),Gun,Knobs[K].Key):FString(Knobs[K].Key);
}
void Save()
{
    FString Text=TEXT("; Multipliers. W0 pistol, W1 carbine, W2 rifle. Absolute gains. F6 compares game defaults.\n[Combat]\n");
    for(int K=0;K<Count;++K)
        for(int G=0;G<(K<=Raise?3:1);++G)
            Text+=Key(K,G)+TEXT("=")+FString::SanitizeFloat(Mix.At(EKnob(K),G))+TEXT("\n");
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(File()),true);
    if(!FFileHelper::SaveStringToFile(Text,*File(),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
    { Lab.Note=TEXT("Save failed"); return; }
    Lab.Last=Text;
    Lab.Note=TEXT("Saved tuned values");
}
void Load(bool Force=false)
{
    FString Text;
    if(!FFileHelper::LoadFileToString(Text,*File())) { Lab.Note=TEXT("File unavailable"); return; }
    if(!Force && Text==Lab.Last) return;
    Lab.Last=Text;
    TMap<FString,FString> Table;
    TArray<FString> Lines;
    Text.ParseIntoArrayLines(Lines);
    bool Accepted=false;
    ON_SCOPE_EXIT
    {
        if (!Accepted)
            UE_LOG(LogTemp,Warning,TEXT("Combat lab rejected settings / keeping W0.Lift=%.2f"),Mix.At(Lift,0));
    };
    Lab.Note=TEXT("Invalid file / keeping live values");
    for(auto& Line:Lines)
    {
        Line.TrimStartAndEndInline();
        if(Line.IsEmpty() || Line.StartsWith(TEXT(";")) || Line==TEXT("[Combat]")) continue;
        FString Name,Value;
        if(!Line.Split(TEXT("="),&Name,&Value)) return;
        Name.TrimStartAndEndInline();
        if(Table.Contains(Name)) return;
        Table.Add(Name,Value.TrimStartAndEnd());
    }
    FMix Candidate;
    for(int K=0;K<Count;++K)
        for(int G=0;G<(K<=Raise?3:1);++G)
        {
            FString Raw;
            float V=0;
            if(!Table.RemoveAndCopyValue(Key(K,G),Raw) || !Raw.IsNumeric() || !LexTryParseString(V,*Raw)
                || !FMath::IsFinite(V) || V<Knobs[K].Floor || V>Knobs[K].Ceiling) return;
            Candidate.At(EKnob(K),G)=V;
        }
    if(Table.Num()) return;
    Accepted=true;
    Mix=Candidate;
    Lab.Note=TEXT("Loaded from disk");
    UE_LOG(LogTemp,Display,TEXT("Combat lab loaded W0.Lift=%.2f"),Mix.At(Lift,0));
}
void Refill(ADock04Controller& PC,ACoopOperator& Op)
{
    PC.Health=100;
    PC.CancelHeal();
    PC.PlateHitsLeft=4;
    PC.FirePressure=0;
    PC.NextGuardLine=PC.GuardLineUntil=0;
    PC.GuardLine.Reset();
    PC.NextPulse=PC.NextBreath=PC.NextFlyby=0;
    PC.LastPulse=-100;
    Op.ReactToStrike(0,0);
    PC.Kit=7|32|(Lab.Armor?16:0);
    Op.DebugRestock(PC.Kit|8);
    PC.LastStrike=PC.LastFlyby=PC.LastDamage=-100;
}
void Reset(ADock04State& S,ADock04Controller& PC,ACoopOperator& Op,int Scene)
{
    auto& World=*S.GetWorld();
    const bool Changed=Scene!=Lab.Scene;
    Lab.Scene=Scene;
    Lab.ResetAt=0;
    for(TActorIterator<ADockGuard> It(&World);It;++It) It->Destroy();
    if(Changed) S.bDevFreeze=Scene==0;
    S.SecurityLevel=S.ClosedRoutes=0;
    S.AlarmSeconds=-1;
    S.EscalateAt=0;
    S.ApplyProgress();
    if(Op.Life) { Op.Life=0; Op.RescueEnd=0; Op.ApplyLife(); }
    Op.GetCharacterMovement()->StopMovementImmediately();
    Lab.WaitingForStand=Scene==4;
    if (Scene==4) { Op.Crouch(); S.bDevFreeze=true; }
    else Op.UnCrouch();
    auto& Trial=GuardLab::Trial;
    if (Trial.Enabled)
    {
        if (Trial.Decisions) GuardLab::Summary();
        Trial.Decisions=Trial.Switches=Trial.Arrivals=Trial.Peeks=Trial.Blocked=0;
        Trial.TacticalCalls=0;
        Trial.LastChoice=Trial.LastExecuted=Trial.LastScript=Trial.LastPost=-1;
        Trial.Selected=-1;
        Trial.Last=TEXT("Watching");
        CastChecked<ADockNightShiftState>(&S)->GuardSeed=Trial.Seed;
    }
    const FRotator Facing=Scene==4?FRotator(0,90,0):Scene==3?FRotator(-4,90,0):Trial.Enabled && Scene==0?FRotator(31,111,0):FRotator(-3,Scene==0?180:0,0);
    const FVector Start=Scene==4?FVector(-1930,-596,Op.bIsCrouched?66:92):Scene==3?FVector(-2200,-950,96):Trial.Enabled && Scene==0?FVector(310,515,96):Scene==0?FVector(-3590,2270,-25):FVector(-3750,-150,-25);
    Op.SetActorLocationAndRotation(Start,Facing,false,nullptr,ETeleportType::TeleportPhysics);
    PC.SetControlRotation(Facing);
    Refill(PC,Op);
    if (Trial.Enabled && Scene==0)
    {
        const FVector Ledge(525,1075,402);
        ADockGuard::SpawnPost(World,8,Ledge,Ledge,69);
    }
    else if(Scene==4)
    {
        // The receiving stack is above crouched eye height. A stationary
        // post without a work routine keeps the approach repeatable.
        const FVector Across(-1930,210,2);
        ADockGuard::SpawnPost(World,13,Across,Across,-90);
    }
    else if(Scene==3)
    {
        const FVector Aisle(-2200,-420,2);
        ADockGuard::SpawnPost(World,1,Aisle,Aisle,90);
    }
    else if(Scene==2) NightShift::Deploy(World,1);
    else
    {
        const FVector At=Scene==0?FVector(-3990,2270,-120):FVector(-2200,-150,2);
        ADockGuard::SpawnPost(World,1,At,At,Scene==0?0:180);
    }
    Lab.Shots=Op.Shots;
    Lab.Hits=Op.ConfirmedHits;
    UE_LOG(LogTemp,Display,TEXT("Combat lab ready scene=%d frozen=%d"),Scene,int(S.bDevFreeze));
}
bool Input(ADock04Controller& PC,ADock04State& S,const FInputKeyEventArgs& E)
{
    auto* Op=Cast<ACoopOperator>(PC.GetPawn());
    if(!Op) return false;
    const auto K=E.Key;
    const bool Press=E.Event==IE_Pressed;
    auto& Trial=GuardLab::Trial;
    if (Trial.Enabled)
    {
        if (K==EKeys::PageUp || K==EKeys::PageDown || K==EKeys::Backslash)
        {
            if (!Press) return true;
            S.bDevPanel=true;
            if (K==EKeys::Backslash) Trial.Inspect=!Trial.Inspect;
            else
            {
                Trial.Inspect=true;
                TArray<int32> Posts;
                for (TActorIterator<ADockGuard> It(S.GetWorld());It;++It)
                    if (!It->bDown) Posts.Add(It->Post);
                Posts.Sort();
                const int32 N=Posts.Num();
                const int32 I=Posts.IndexOfByKey(Trial.Selected);
                if (N) Trial.Selected=Posts[(I+(K==EKeys::PageDown?1:N-1))%N];
            }
            return true;
        }
        if (K==EKeys::F6 || K==EKeys::F7 || K==EKeys::Home)
        {
            if (!Press) return true;
            if (Trial.Decisions) GuardLab::Summary();
            Trial.Decisions=0;
            if (K==EKeys::F6) Trial.Learned=!Trial.Learned && Trial.Loaded;
            if (K==EKeys::F7) Trial.Seed=(Trial.Seed+1)%1000000;
            if (K==EKeys::Home)
            {
                Trial.Loaded=Trial.Load();
                Trial.Learned=Trial.Loaded;
            }
            Reset(S,PC,*Op,Lab.Scene);
            return true;
        }
        if (K==EKeys::F1 || K==EKeys::F2 || K==EKeys::F3 || K==EKeys::F9 || K==EKeys::F10)
        {
            if (Press)
            {
                Reset(S,PC,*Op,K==EKeys::F10?4:K==EKeys::F9?3:K==EKeys::F1?1:K==EKeys::F2?0:2);
                S.bDevFreeze=Lab.WaitingForStand;
            }
            return true;
        }
        if (K!=EKeys::F5 && K!=EKeys::F8 && K!=EKeys::Insert && K!=EKeys::End && K!=EKeys::F4)
            return false;
    }
    if(K==EKeys::F1 || K==EKeys::F2 || K==EKeys::F3 || K==EKeys::F5)
    {
        if(Press) Reset(S,PC,*Op,K==EKeys::F1?0:K==EKeys::F2?1:K==EKeys::F3?2:Lab.Scene);
        return true;
    }
    if(K==EKeys::F7) return true;
    if(K==EKeys::F8 || K==EKeys::F6 || K==EKeys::Insert || K==EKeys::End || K==EKeys::F4)
    {
        if(!Press) return true;
        if(K==EKeys::F8) S.bDevPanel=!S.bDevPanel;
        if(K==EKeys::F6) Stock=!Stock;
        if(K==EKeys::Insert) { Lab.WaitingForStand=false; S.bDevFreeze=!S.bDevFreeze; }
        if(K==EKeys::End && !Op->Life) Refill(PC,*Op);
        if(K==EKeys::F4) { Lab.Armor=!Lab.Armor; PC.Kit^=16; PC.PlateHitsLeft=4; }
        return true;
    }
    if(!S.bDevPanel) return false;
    if(K==EKeys::Enter || K==EKeys::Home || K==EKeys::BackSpace)
    {
        if(Press && K==EKeys::Enter) Save();
        if(Press && K==EKeys::Home) Load(true);
        if(Press && K==EKeys::BackSpace)
        {
            for(int I=Pages[Lab.Page];I<Pages[Lab.Page+1];++I) Mix.At(EKnob(I),Op->WeaponSlot)=Defaults.At(EKnob(I),Op->WeaponSlot);
            Stock=false; Lab.Note=TEXT("Page reset / unsaved");
        }
        return true;
    }
    if(K!=EKeys::Up && K!=EKeys::Down && K!=EKeys::Left && K!=EKeys::Right && K!=EKeys::PageUp && K!=EKeys::PageDown) return false;
    if(!Press && E.Event!=IE_Repeat) return true;
    const int Rows=Pages[Lab.Page+1]-Pages[Lab.Page];
    if(K==EKeys::PageUp || K==EKeys::PageDown)
    { Lab.Page=(Lab.Page+(K==EKeys::PageDown?1:2))%3; Lab.Row=0; }
    else if(K==EKeys::Up || K==EKeys::Down) Lab.Row=(Lab.Row+(K==EKeys::Down?1:Rows-1))%Rows;
    else
    {
        const int I=Pages[Lab.Page]+Lab.Row;
        float& V=Mix.At(EKnob(I),Op->WeaponSlot);
        V=FMath::Clamp((FMath::RoundToInt(20*V)+(K==EKeys::Right?1:-1))/20.f,Knobs[I].Floor,Knobs[I].Ceiling);
        Stock=false; Lab.Note=TEXT("Live / unsaved");
    }
    return true;
}
void Tick(ADock04State& S)
{
    auto* PC=Cast<ADock04Controller>(S.GetWorld()->GetFirstPlayerController());
    auto* Op=PC?Cast<ACoopOperator>(PC->GetPawn()):nullptr;
    if(!Op || !S.IsNightShift() || S.GetNetMode()!=NM_Standalone) return;
    const double Now=S.GetWorld()->GetTimeSeconds();
    if(!Active(S.GetWorld()))
    {
        Owner=S.GetWorld();
        Lab=FSession{};
        Stock=false; Mix=FMix{};
        GuardLab::Trial=GuardLab::FTrial{};
        if (FParse::Param(FCommandLine::Get(),TEXT("GuardLab")))
        {
            auto& T=GuardLab::Trial;
            T.Enabled=true;
            FParse::Value(FCommandLine::Get(),TEXT("GuardSeed="),T.Seed);
            T.Seed=FMath::Clamp(T.Seed,0,999999);
            T.Loaded=T.Load();
            T.Learned=T.Loaded && !FParse::Param(FCommandLine::Get(),TEXT("GuardBaseline"));
            Stock=true;
            S.bDevPanel=true;
            Lab.Armor=true;
            float Probe[]={1,0,.5f,.25f,.625f,.75f,0,.375f,.3f,.8f,.25f}, Q[2]={};
            if (T.Loaded) T.Predict(Probe,Q);
            UE_LOG(LogTemp,Display,TEXT("NS11B ready loaded=%d seed=%d parity=%.8f,%.8f"),T.Loaded,T.Seed,Q[0],Q[1]);
            const bool Test=FParse::Param(FCommandLine::Get(),TEXT("GuardSightCheck")) ||
                FParse::Param(FCommandLine::Get(),TEXT("GuardLabCheck"));
            const bool BreakContact=FParse::Param(FCommandLine::Get(),TEXT("GuardTacticsStart")) ||
                FParse::Param(FCommandLine::Get(),TEXT("GuardTacticsCheck"));
            Reset(S,*PC,*Op,BreakContact?4:Test?1:3);
            S.bDevFreeze=Lab.WaitingForStand;
        }
        else
        {
            if(IFileManager::Get().FileExists(*File())) Load(true); else Save();
            S.bDevFreeze=true;
            Reset(S,*PC,*Op,0);
        }
    }
    // Give both sides the same start, even if the player is reading the panel.
    if (Lab.WaitingForStand && (!Op->GetCharacterMovement()->bWantsToCrouch ||
        Op->GetVelocity().Size2D()>10 || Op->Shots!=Lab.Shots))
    {
        Lab.WaitingForStand=false;
        S.bDevFreeze=false;
    }
    if (GuardLab::Trial.Enabled && FParse::Param(FCommandLine::Get(),TEXT("GuardSightCheck"))) return;
    if (GuardLab::Trial.Enabled && FParse::Param(FCommandLine::Get(),TEXT("GuardLabCheck")))
    {
        static double StartAt=Now;
        static int Phase=0;
        if (Phase<2 && (Now-StartAt>15 || Op->Life))
        {
            UE_LOG(LogTemp,Display,TEXT("NS11B sample phase=%d seconds=%.2f hp=%d"),Phase,Now-StartAt,int(PC->Health));
            ensureAlways(GuardLab::Trial.Decisions>0);
            FInputKeyEventArgs Key; Key.Event=IE_Pressed; Key.Key=EKeys::F6;
            PC->InputKey(Key);
            ++Phase;
            StartAt=Now;
        }
        if (Phase==2 && Now-StartAt>.5)
        {
            FInputKeyEventArgs Key; Key.Event=IE_Pressed;
            for (auto Button:{EKeys::F2,EKeys::F3,EKeys::F1,EKeys::F7,EKeys::F5,EKeys::F9})
            {
                Key.Key=Button;
                PC->InputKey(Key);
                if (Button==EKeys::F3)
                {
                    Key.Key=EKeys::Backslash; PC->InputKey(Key);
                    ensureAlways(!GuardLab::Trial.Inspect);
                    Key.Key=EKeys::PageDown; PC->InputKey(Key);
                    const int32 FirstPost=GuardLab::Trial.Selected;
                    PC->InputKey(Key);
                    ensureAlways(GuardLab::Trial.Inspect && FirstPost>=0 && FirstPost!=GuardLab::Trial.Selected);
                    Key.Key=EKeys::PageUp; PC->InputKey(Key);
                    ensureAlways(GuardLab::Trial.Selected==FirstPost);
                }
                int CountGuards=0;
                for(TActorIterator<ADockGuard> It(S.GetWorld());It;++It) ++CountGuards;
                ensureAlways(CountGuards==(Button==EKeys::F3?7:1) && !S.bDevFreeze);
            }
            ++Phase;
            StartAt=Now;
        }
        if (Phase==3 && Now-StartAt>.45)
        {
            TActorIterator<ADockGuard> Watch(S.GetWorld());
            ensureAlways(Watch && !Watch->Alerted());
            FScreenshotRequest::RequestScreenshot(TEXT("GuardApproach.png"),true,false);
            ++Phase;
            StartAt=Now;
        }
        if (Phase==4)
        {
            TActorIterator<ADockGuard> Watch(S.GetWorld());
            if (!Watch) return;
            if (Now-StartAt<.85) Op->AddMovementInput(FVector::RightVector,1.f,true);
            if (Now-StartAt>1.35)
            {
                const double FacingPlayer=(-Watch->GetActorForwardVector()).Dot((Op->GetActorLocation()-Watch->GetActorLocation()).GetSafeNormal2D());
                UE_LOG(LogTemp,Display,TEXT("NS11C walk y=%.1f turned=%.2f alert=%d memory=%d"),Op->GetActorLocation().Y,FacingPlayer,int(Watch->Alert),Watch->Recall.Num());
                ensureAlways(Op->GetActorLocation().Y>-850 && Watch->Alerted() && FacingPlayer>.7 && !Watch->Recall.IsEmpty());
                FScreenshotRequest::RequestScreenshot(TEXT("GuardTurn.png"),true,false);
                ++Phase;
            }
        }
        if (Phase==5 && Now-StartAt>1.7)
        {
            UE_LOG(LogTemp,Display,TEXT("NS11B keys verified"));
            ++Phase;
        }
        if (Phase<2 && Now-StartAt>=4 && Now-StartAt<4.+1./30.)
            FScreenshotRequest::RequestScreenshot(Phase?TEXT("GuardLabB.png"):TEXT("GuardLabA.png"),true,false);
        return;
    }
    if(!GuardLab::Trial.Enabled && Now>=Lab.PollAt) { Lab.PollAt=Now+.4; Load(); }

    Op->SupplyEmptyReserve(90);
    bool Live=false;
    for(TActorIterator<ADockGuard> G(S.GetWorld());G;++G)
        if(!G->bDown && !G->Dead) { Live=true; break; }
    if(!Live || Op->Life)
    {
        if(!Lab.ResetAt) Lab.ResetAt=Now+1.85;
        if(Now>=Lab.ResetAt) Reset(S,*PC,*Op,Lab.Scene);
    }
}
}
