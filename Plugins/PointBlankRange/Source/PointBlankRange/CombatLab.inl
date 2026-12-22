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
const TCHAR* const Scenes[]={TEXT("TARGET LANE"),TEXT("LOADING DUEL"),TEXT("WAREHOUSE")};
struct FSession
{
    int Scene=0,Page=0,Row=0,Shots=0,Hits=0;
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
    Op.UnCrouch();
    const FRotator Facing(-3,Scene==0?180:0,0);
    const FVector Start=Scene==0?FVector(-3590,2270,-25):FVector(-3750,-150,-25);
    Op.SetActorLocationAndRotation(Start,Facing,false,nullptr,ETeleportType::TeleportPhysics);
    PC.SetControlRotation(Facing);
    Refill(PC,Op);
    if(Scene==2) NightShift::Deploy(World,1);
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
        if(K==EKeys::Insert) S.bDevFreeze=!S.bDevFreeze;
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
        if(IFileManager::Get().FileExists(*File())) Load(true); else Save();
        S.bDevFreeze=true;
        Reset(S,*PC,*Op,0);
    }
    if(Now>=Lab.PollAt) { Lab.PollAt=Now+.4; Load(); }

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
