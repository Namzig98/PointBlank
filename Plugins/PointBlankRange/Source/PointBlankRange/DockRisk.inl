// One marked load per warehouse. The manifest and its contents replicate together
// through the ordinary find array. Never create a second award or payout path.
namespace TraceParcel
{
constexpr uint8 Type=26;
static_assert(UE_ARRAY_COUNT(Catalog)==Type && Catalog[Type-1].Width==2 && Catalog[Type-1].Height==2);

int Source(const ADock04State& State)
{
    const int I=State.Finds.IndexOfByPredicate([](const FDockFind& Item){return Item.Type==Type;});
    return I==INDEX_NONE?INDEX_NONE:I/PerBox;
}

const TCHAR* Room(const ADock04State& State)
{
    return Freight::Room(Source(State));
}

void Assign(ADock04State& State,int PremiumBox)
{
    if (!State.HasAuthority() || !State.IsNightShift() || State.Finds.Num()!=FindCount ||
        Source(State)!=INDEX_NONE) return;
    // Keep Dispatch as the lead. A separate room costs an extra detour.
    constexpr int Destinations[]={0,1,2,5};
    TArray<int,TInlineAllocator<4>> Eligible;
    for (int Box:Destinations)
        if (Box!=PremiumBox) Eligible.Add(Box);
    const int Box=Eligible[FMath::RandRange(0,Eligible.Num()-1)];
    // Use the last generated quadrant, keeping the container's item count,
    // stable addresses and box cells. A deep rummage costs real raid time.
    int Slot=(Box+1)*PerBox-1;
    while (Slot>Box*PerBox && !State.Finds[Slot].Type) --Slot;
    auto& Item=State.Finds[Slot];
    if (!ensureAlways(Item.Type && Item.BoxId==Box && !Freight::IsSpecial(Item.Type))) return;
    Item.Type=Type;
    ensureAlways(Source(State)==Box && Box!=OffBooks::Office && Box!=PremiumBox);
    UE_LOG(LogTemp,Display,TEXT("NS12 traced parcel room=%s slot=%d"),Room(State),Slot);
}

bool Armed(const ADock04State& State)
{
    return State.IsNightShift() && !State.bSecurityOff && State.SecurityLevel<2;
}

// Called after the server commits a successful transfer. A search or failed
// fit never triggers the sensor. Dispatch clearance alone cannot bypass it.
bool Pickup(ADock04State& State,int I)
{
    if (!State.HasAuthority() || !State.IsNightShift() || !State.Finds.IsValidIndex(I)) return false;
    const auto& Item=State.Finds[I];
    if (Item.Type!=Type || !Item.Holder || Item.Stowed) return false;
    const int Box=I/PerBox;
    if (Box>=NightShift::SafeBox) return false;
    const bool Active=Armed(State);
    if (Active) State.RaiseSecurity(BoxLocation(State,Box),true);
    const bool Tripped=Active && State.SecurityLevel>=2;
    UE_LOG(LogTemp,Display,TEXT("NS12 parcel packed room=%s panelOff=%d tripped=%d"),
        Freight::Room(Box),State.bSecurityOff,Tripped);
    return Tripped;
}
}
