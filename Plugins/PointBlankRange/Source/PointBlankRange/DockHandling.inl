// Presentation only. Existing mission state drives the same fixtures on every peer.
// No visual component participates in use traces, ballistics or navigation.
namespace Handling
{
template <typename T>
void Build(ADock04State& State,T& Prop,UStaticMeshComponent* Case)
{
    using namespace Dock04;
    const auto Part=[&](FVector P,FVector Size,uint32 Color)
    {
        auto* Mesh=Prop(NAME_None,P,Size,Color);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return Mesh;
    };
    const auto Detail=[&](UStaticMeshComponent* Root,FVector Offset,FVector Size,uint32 Color)
    {
        auto* Mesh=Part(Root->GetComponentLocation()+Offset,Size,Color);
        Mesh->AttachToComponent(Root,FAttachmentTransformRules::KeepWorldTransform);
    };
    const auto& Site=Safes::Sites(State)[0];
    State.DisconnectHandle=Part(Site.SwitchPoint+FVector(-24,0,-14),{7,32,6},Rubber);
    Detail(State.DisconnectHandle,{-4,0,0},{2,22,3},Chalk);

    // Mounting shoe, feed rails, motor, grip and chuck. The shoe seats on the lock.
    const FVector B=BoxLocation(State,Site.Box);
    auto* Motor=Part(B+FVector(0,0,19),{19,15,17},0xE98920);
    Detail(Motor,{0,0,-12},{9,9,9},Tin);
    Detail(Motor,{0,0,-16},{29,21,4},Iron);
    Detail(Motor,{0,0,10},{21,16,4},Rubber);
    for (double Side:{-1.,1.})
    {
        Detail(Motor,{Side*12,0,-2},{3,4,26},Tin);
        Detail(Motor,{Side*7,0,15},{3,4,8},Iron);
        Detail(Motor,{0,Side*8,2},{12,1,5},Rubber);
    }
    Detail(Motor,{0,0,19},{17,5,4},Rubber);
    Detail(Motor,{-10,0,1},{2,7,3},0x93D78C);
    Motor->SetVisibility(false,true);
    State.MountedDrills.Add(Motor);
    if (!State.IsNightShift()) return;

    // Keep the payroll identifiable from the pedestal to the loading lip.
    if (Case)
    {
        for (double Side:{-1.,1.})
        {
            Detail(Case,{0,Side*23,0},{59,5,37},Rubber);
            Detail(Case,{-30,Side*23,2},{3,8,10},Tin);
            Detail(Case,{-32,Side*8,3},{6,3,4},Iron);
        }
        Detail(Case,{-35,0,3},{4,19,4},Rubber);
        Detail(Case,{0,0,18.5},{22,28,1},Chalk);
        Detail(Case,{-5,0,19.1},{5,23,.4},Iron);
        Detail(Case,{1,0,19.1},{2,23,.4},Iron);
    }
    // The inspection hatch sits on the existing transit case shell.
    static_assert(NightShift::SafeBox<=8);
    for (int I=0;I<NightShift::SafeBox;++I)
    {
        const FVector Top=BoxLocation(State,I)-FVector(0,0,7);
        Part(Top-FVector(0,0,1.5),{60,45,2},Rubber);
        auto* Hatch=Part(Top,{58,43,2},Iron);
        Detail(Hatch,{0,-15,2},{38,6,2},Freight::Trim[I]);
        Detail(Hatch,{0,-19,3},{15,3,3},Tin);
        State.CaseHatches.Add(Hatch);
    }
}
}

void ADock04State::TickHandling(float Dt)
{
    if (!DisconnectHandle || MountedDrills.IsEmpty()) return;
    const auto Curve=[](float Seconds,float Start,float Finish){return FMath::SmoothStep(Start,Finish,Seconds);};
    if (bSecurityOff && SwitchPhase<.38f)
    {
        SwitchPhase+=Dt;
        DisconnectHandle->SetWorldLocation(Safes::Sites(*this)[0].SwitchPoint+
            FVector(-24,0,-14.-11.*Curve(SwitchPhase,.16f,.33f)));
    }
    const auto& Site=Safes::Sites(*this)[0];
    auto* Motor=MountedDrills[0].Get();
    if (Safes::Running(*this,Site.Box))
    {
        if (IsValid(Driller.Get()))
            Driller->HoldInteraction(BoxLocation(*this,Site.Box)+FVector(-8,0,20),EOperatorGesture::Mount);
        MountPhase+=Dt;
        const float Seat=Curve(MountPhase,.09f,.39f);
        if (MountPhase>.09f)
        {
            const FVector Pos=BoxLocation(*this,Site.Box)+FVector(-12*(1.-Seat),0,19+16*(1.-Seat));
            Motor->SetWorldLocationAndRotation(Pos,FRotator(-14*(1.-Seat),0,.6*Seat*FMath::Sin(GetWorld()->GetTimeSeconds()*51.)));
            if (!Motor->IsVisible()) Motor->SetVisibility(true,true);
        }
    }
    else if (MountPhase>0)
    {
        Motor->SetVisibility(false,true);
        MountPhase=0;
    }
    for (int I=0;I<CaseHatches.Num();++I)
    {
        if (!(InspectedCases&(1u<<I)) || HatchPhase[I]>=.55f) continue;
        HatchPhase[I]+=Dt;
        const FRotator Lid(0,0,78.*Curve(HatchPhase[I],.15f,.54f));
        const FVector Pivot=BoxLocation(*this,I)+FVector(0,21.5,-7);
        CaseHatches[I]->SetWorldLocationAndRotation(Pivot+Lid.RotateVector({0,-21.5,0}),Lid);
    }
    if (Shipment && (Progress&Delivered) && LoadPhase<.73f)
    {
        LoadPhase+=Dt;
        // First take up the handle, then let the case coast after release.
        const float Push=Curve(LoadPhase,.20f,.43f);
        const float Slide=Curve(LoadPhase,.37f,.72f);
        Shipment->SetWorldLocation(FruitCo::VanLoading+FVector(-49.+9.*Push+47.*Slide,0,110.+3.*FMath::Sin(PI*Slide)));
        Shipment->SetVisibility(LoadPhase>.19f,true);
    }
}
