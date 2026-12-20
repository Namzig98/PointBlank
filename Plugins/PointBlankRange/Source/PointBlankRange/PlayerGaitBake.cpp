#include "PointBlankRange.h"
#if WITH_EDITOR
#include "PlayerGait.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Engine/SkeletalMesh.h"
#include "UObject/SavePackage.h"

// Offline conversion of Z-up FBX markers. Only local lower-body tracks are written.
void BakePlayerGait(ARangeShooter& Shooter)
{
    if(!Shooter.TargetMesh || Shooter.ArmBind.IsEmpty()) return;
    auto* Mesh=Shooter.TargetMesh.Get();
    const auto& Ref=Mesh->GetRefSkeleton();
    const auto& Bind=Shooter.ArmBind;
    auto Id=[&](FName Name){return Ref.FindBoneIndex(Name);};
    const int Pelvis=Id("pelvis");
    const int Tracks[]={Pelvis,Id("thigh_l"),Id("calf_l"),Id("foot_l"),Id("thigh_r"),Id("calf_r"),Id("foot_r")};
    for(int Track:Tracks) if(Track==INDEX_NONE) return;
    for(const auto& Cycle:PlayerGait::Cycles)
    {
        const FString Asset=FString(TEXT("AS_FP_"))+Cycle.Asset;
        const FString Name=TEXT("/Game/FirstPerson/")+Asset;
        const FString File=FPaths::ProjectSavedDir()/TEXT("GaitReview")/(Asset+TEXT(".uasset"));
        if(FPaths::FileExists(File)) continue;
        const bool Idle=Cycle.Length()==0,SideStep=!Idle && Cycle.Forward==0,Run=Cycle.Sprint;
        const FString Source=Idle?TEXT("ShotgunAimIdle"):Run?TEXT("Sprint"):TEXT("ShotgunAimWalk");
        TArray<FString> Lines;
        TArray<FVector> Points;
        if(!SideStep)
        {
            if(!FFileHelper::LoadFileToStringArray(Lines,*(FPaths::ProjectSavedDir()/TEXT("GaitWork")/(Source+TEXT(".txt")))) || Lines.Num()<2)
            {
                UE_LOG(LogTemp,Error,TEXT("Missing gait markers for %s"),*Source);
                return;
            }
            for(const FString& Line:Lines)
            {
                TArray<FString> Values;
                Line.ParseIntoArrayWS(Values);
                if(Values.Num()!=28) return;
                for(int J=1;J<28;J+=3)
                    Points.Emplace(FCString::Atod(*Values[J]),-FCString::Atod(*Values[J+1]),FCString::Atod(*Values[J+2]));
            }
        }
        // The last source key duplicates the first. Resample cyclically so
        // the odd-length sprint can be aligned to half a cycle exactly.
        auto Marker=[&](int J,double Time)
        {
            const int Count=Lines.Num()-1;
            const double Sample=FMath::Fmod(Time+Count*2.,double(Count));
            const int F=FMath::FloorToInt(Sample);
            return FMath::Lerp(Points[9*F+J],Points[9*((F+1)%Count)+J],Sample-F);
        };
        const int Frames=Idle?Lines.Num()-1:60;
        TArray<TArray<FTransform>> Keys;
        for(int Frame=0;Frame<=Frames;++Frame)
        {
            TArray<FTransform>& Local=Keys.Add_GetRef(Ref.GetRefBonePose());
            FTransform Hip=Bind[Pelvis];
            FVector Goals[2],Poles[2];
            double Pitch[2]={};
            const double Phase=double(Frame%Frames)/Frames;
            const double Bounce=FMath::Square(FMath::Cos(2.*PI*Phase));
            const double Drop=Idle?4.5:Run?10.-5.*Bounce:SideStep?9.-1.5*Bounce:8.-2.*Bounce;
            const double Sway=Idle?Marker(0,Frame).X:-(Run?1.:1.8)*FMath::Sin(2.*PI*Phase);
            Hip.AddToTranslation(FVector(Sway,0,-Drop));
            for(int I=0;I<2;++I)
            {
                const double S=I?-1.:1.;
                Poles[I]=FVector(S*(SideStep?.15:Run?.035:.075),1,0);
                if(Idle)
                {
                    const FVector Ankle=Marker(3+4*I,Frame);
                    const FVector Delta=Ankle-Marker(3+4*I,0);
                    Goals[I]=FVector(S*13.5,S*4.,8.4)+Delta;
                    continue;
                }
                // Local phase zero is mid-stance. During contact the ankle
                // travels exactly opposite the capsule. Ease out before
                // swinging to the next contact, matching velocity at both ends.
                const double U=FMath::Fmod(Phase+(I?.75:.25),1.);
                const double Half=.5*Cycle.Contact;
                const double Ease=SideStep?.06:Run?.105:.075;
                const double Edge=Half+Ease*.5;
                const double D=FMath::Min(U,1.-U);
                const double Swing=FMath::Clamp((U-Half)/(1.-2.*Half),0.,1.);
                double Travel;
                if(D<=Half) Travel=-D;
                else if(D<Half+Ease) Travel=-D+.5*FMath::Square(D-Half)/Ease;
                else Travel=-Edge*(1.-FMath::SmoothStep(Half+Ease,1.-Half-Ease,D)*2.);
                if(U>.5) Travel=-Travel;
                const double Lift=FMath::Square(FMath::Sin(PI*Swing));
                const double Width=Cycle.Right==0?(Run?10.:11.5):8.5+Edge*FMath::Abs(Cycle.Right);
                const double X=S*Width-Cycle.Right*Travel;
                double Y=Cycle.Forward*Travel;
                double Z=8.4;
                if(SideStep)
                {
                    Y=S*3.+1.5*Lift;
                    // Clear the floor before the returning shoe picks up speed.
                    Z+=5.5*FMath::SmoothStep(Half,Half+.093,D)+5.5*Lift;
                    Pitch[I]=6.*FMath::Sin(2.*PI*Swing)*Lift;
                }
                else
                {
                    // Match the FBX support windows independently. Preserve
                    // knee drive and heel recovery, removing root translation.
                    const double T=(Run?(I?12.:2.5):(I?12.:27.))+U*(Lines.Num()-1);
                    const FVector P=Marker(0,T),Ankle=Marker(3+4*I,T),Toe=Marker(4+4*I,T)-Ankle;
                    const FVector Leg=Ankle-Marker(1+4*I,T);
                    const FVector Bend=FVector::VectorPlaneProject(Marker(2+4*I,T)-Marker(1+4*I,T),Leg.GetSafeNormal());
                    Poles[I].X+=.14*FMath::Clamp(Bend.GetSafeNormal().X,-.4,.4)*Lift;
                    const double Rise=FMath::Max(0.,Ankle.Z-(Run?15.:8.5));
                    const double Envelope=FMath::SmoothStep(0.,.26,Swing)*(1.-FMath::SmoothStep(.74,1.,Swing));
                    Z+=4.5*FMath::SmoothStep(Half,Half+.095,D)+Envelope*Rise*(Run?1.42:1.05);
                    const double SourceY=(Ankle.Y-P.Y)*(Run?1.55:1.65)*Cycle.Forward/Cycle.Length();
                    Y=FMath::Lerp(Y,SourceY,(Run?.58:.32)*Lift);
                    const double Roll=FMath::RadiansToDegrees(FMath::Atan2(-Toe.Z,Toe.Size2D()))-26.5;
                    Pitch[I]=FMath::Clamp(Roll,-12.,Run?48.:27.)*Envelope;
                    // Keep the toe clear even during the early heel lift.
                    Pitch[I]=FMath::Min(Pitch[I],FMath::Max(0.,Z-11.)*3.2);
                }
                Goals[I]=FVector(X,Y,Z);
            }
            // Fit both ankles without extending Manny's reference bone lengths.
            for(int I=0;I<2;++I)
            {
                const int A=Tracks[1+3*I],B=Tracks[2+3*I],C=Tracks[3+3*I];
                const FVector Top=Hip.TransformPosition(Local[A].GetLocation());
                const double Reach=Local[B].GetLocation().Size()+Local[C].GetLocation().Size()-1.;
                const double Z=Goals[I].Z+FMath::Sqrt(FMath::Max(0.,Reach*Reach-FVector::DistSquared2D(Top,Goals[I])));
                Hip.AddToTranslation(FVector(0,0,FMath::Min(0.,Z-Top.Z)));
            }
            Local[Pelvis]=Hip.GetRelativeTransform(Bind[Ref.GetParentIndex(Pelvis)]);
            for(int I=0;I<2;++I)
            {
                const int A=Tracks[1+3*I],B=Tracks[2+3*I],C=Tracks[3+3*I];
                const FVector Top=Hip.TransformPosition(Local[A].GetLocation());
                const FVector Dir=(Goals[I]-Top).GetSafeNormal();
                const double D=(Goals[I]-Top).Size(),U=Local[B].GetLocation().Size(),L=Local[C].GetLocation().Size();
                const double Along=(U*U-L*L+D*D)/(2*D);
                const FVector Knee=Top+Dir*Along+FVector::VectorPlaneProject(Poles[I],Dir).GetSafeNormal()*FMath::Sqrt(FMath::Max(0.,U*U-Along*Along));
                auto Align=[&](int J,int End,FVector V){
                    return FQuat::FindBetweenNormals((Bind[End].GetLocation()-Bind[J].GetLocation()).GetSafeNormal(),V.GetSafeNormal())*Bind[J].GetRotation();
                };
                const FQuat Thigh=Align(A,B,Knee-Top),Shin=Align(B,C,Goals[I]-Knee);
                Local[A].SetRotation((Hip.GetRotation().Inverse()*Thigh).GetNormalized());
                Local[B].SetRotation((Thigh.Inverse()*Shin).GetNormalized());
                Local[C].SetRotation((Shin.Inverse()*FRotator(0,0,Pitch[I]).Quaternion()*Bind[C].GetRotation()).GetNormalized());
            }
        }
        UPackage* Package=CreatePackage(*Name);
        Package->MarkAsFullyLoaded();
        UAnimSequence* Clip=NewObject<UAnimSequence>(Package,*Asset,RF_Public|RF_Standalone);
        Clip->SetSkeleton(Mesh->GetSkeleton());
        Clip->SetPreviewMesh(Mesh);
        auto& Controller=Clip->GetController();
        Controller.InitializeModel();
        Controller.OpenBracket(FText::FromString(Asset),false);
        Controller.SetFrameRate(FFrameRate(Idle?30:Run?117:SideStep?125:105,1),false);
        Controller.SetNumberOfFrames(FFrameNumber(Frames),false);
        bool Valid=true;
        for(int I:Tracks)
        {
            const FName Bone=Ref.GetBoneName(I);
            TArray<FVector3f> Position,Scale;
            TArray<FQuat4f> Rotation;
            for(const auto& Key:Keys)
            {
                Position.Add(FVector3f(Key[I].GetTranslation()));
                Scale.Add(FVector3f(Key[I].GetScale3D()));
                FQuat4f Q(Key[I].GetRotation());
                if(!Rotation.IsEmpty()) Q.EnforceShortestArcWith(Rotation.Last());
                Rotation.Add(Q);
            }
            Valid &= Controller.AddBoneCurve(Bone,false) && Controller.SetBoneTrackKeys(Bone,Position,Rotation,Scale,false);
        }
        Controller.NotifyPopulated();
        Controller.CloseBracket(false);
        FSavePackageArgs Args;
        Args.TopLevelFlags=RF_Public|RF_Standalone;
        if(Valid && UPackage::SavePackage(Package,Clip,*File,Args)) UE_LOG(LogTemp,Display,TEXT("Baked %s"),*Asset);
    }
}
#endif
