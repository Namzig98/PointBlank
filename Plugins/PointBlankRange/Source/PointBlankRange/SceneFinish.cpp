#include "SceneFinish.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/MeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureCube.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"

namespace SceneFinish
{
bool Active()
{
    static const bool Stock=FParse::Param(FCommandLine::Get(),TEXT("StockRendering"));
    return !Stock && FApp::CanEverRender();
}

// Avoid repeated package searches for each little piece of a weapon, shelf
// or case. Only live materials own assets. Weak keys can be repopulated after GC.
template<typename T>
static T* Asset(const FString& Name)
{
    static TMap<FString,TWeakObjectPtr<T>> Cache;
    auto& Ref=Cache.FindOrAdd(Name);
    if (!Ref.IsValid())
    {
        const FString Path=FString::Printf(TEXT("/Game/PointBlank/Rendering/%s.%s"),*Name,*Name);
        Ref=LoadObject<T>(nullptr,*Path);
        if (!Ref.IsValid()) UE_LOG(LogTemp,Warning,TEXT("Surface fallback %s"),*Name);
    }
    return Ref.Get();
}

UMaterialInterface* Material(const TCHAR* Name,UMaterialInterface* Fallback)
{
    if (Active())
        if (auto* M=Asset<UMaterialInterface>(FString(TEXT("M_PB_"))+Name)) return M;
    return Fallback;
}

void Art(UMeshComponent& Mesh)
{
    if (!Active()) return;
    for (int I=0;I<Mesh.GetNumMaterials();++I)
    {
        auto* Base=Mesh.GetMaterial(I);
        if (!Base || Base->IsA<UMaterialInstanceDynamic>()) continue;
        FString Name=Base->GetName();
        if (!Name.RemoveFromStart(TEXT("M_PB_"))) continue;
        // Never replace a mapped character, masonry or third-party material
        // with an unrelated graph. Each derivative retains the original artwork.
        static const TSet<FString> Authored={
            TEXT("DockForklift"),TEXT("Freight"),TEXT("Service"),TEXT("Shutter"),
            TEXT("TimberPallet"),TEXT("Workshop"),TEXT("OperatorA")
        };
        if (!Authored.Contains(Name)) continue;
        Name=Name==TEXT("OperatorA") ? FString(TEXT("OperatorDetail")) : Name+TEXT("Detail");
        if (auto* Detail=Material(*Name,Base); Detail!=Base) Mesh.SetMaterial(I,Detail);
    }
}

static void Field(UMaterialInstanceDynamic& M,const TCHAR* Kind,float TileCm,float Gain,float Rough,float Metal,bool SetFinish)
{
    const FString Stem=FString(TEXT("T_PB_"))+Kind;
    auto* Masks=Asset<UTexture2D>(Stem+TEXT("_Masks"));
    auto* Normal=Asset<UTexture2D>(Stem+TEXT("_N"));
    if (Masks && Normal)
    {
        M.SetTextureParameterValue(TEXT("DetailMasks"),Masks);
        M.SetTextureParameterValue(TEXT("DetailNormal"),Normal);
    }
    M.SetScalarParameterValue(TEXT("TileCm"),TileCm);
    M.SetScalarParameterValue(TEXT("MicroGain"),Gain);
    if (SetFinish)
    {
        M.SetScalarParameterValue(TEXT("Roughness"),Rough);
        M.SetScalarParameterValue(TEXT("Metallic"),Metal);
    }
}

void Coat(UMaterialInstanceDynamic& M,Surface Kind,bool SetFinish)
{
    if (!Active()) return;
    // Coatings, rubber, paper and wood are dielectrics. Metallic is reserved
    // for exposed metal. The floor reflects the overheads between worn patches.
    auto Apply=[&](const TCHAR* Name,float Cm,float Gain,float Rough,float Metal=0.f)
    {
        Field(M,Name,Cm,Gain,Rough,Metal,SetFinish);
    };
    switch(Kind)
    {
    case Surface::Concrete: Apply(TEXT("Mineral"),218,.75f,.46f); break;
    case Surface::Paving: Apply(TEXT("Mineral"),246,.84f,.35f); break;
    case Surface::Masonry: Apply(TEXT("Mineral"),157,.62f,.78f); break;
    case Surface::Wood: Apply(TEXT("Timber"),172,.55f,.64f); break;
    case Surface::Carton: Apply(TEXT("Timber"),87,.46f,.83f); break;
    case Surface::Grip: Apply(TEXT("Weave"),29,.71f,.76f); break;
    case Surface::Steel: Apply(TEXT("Alloy"),63,1.05f,.38f,1.f); break;
    case Surface::Lens: Apply(TEXT("Alloy"),45,.25f,.16f); break;
    case Surface::Bulb:
    case Surface::Screen:
        Apply(TEXT("Alloy"),31,.12f,.23f);
        M.SetScalarParameterValue(TEXT("Glow"),Kind==Surface::Bulb?1.45f:.48f);
        break;
    default: Apply(TEXT("Enamel"),93,.53f,.51f); break;
    }
}

UMaterialInstanceDynamic* Weapon(UMaterialInterface* Fallback,UObject* Outer,const FString& Slot,FLinearColor Tint)
{
    auto* Master=Material(TEXT("Hardware"),Fallback);
    auto* M=UMaterialInstanceDynamic::Create(Master,Outer);
    if (Master!=Fallback)
    {
        if (Slot.Contains(TEXT("Walnut"))) Field(*M,TEXT("Timber"),38,.86f,.44f,0,true);
        else if (Slot.Contains(TEXT("Steel")) || Slot.Contains(TEXT("Slide")) || Slot.Contains(TEXT("Brass")))
            Field(*M,TEXT("Alloy"),19,1.19f,.32f,1,true);
        else if (Slot.Contains(TEXT("Rubber")))
            Field(*M,TEXT("Weave"),17,.51f,.72f,0,true);
        else if (Slot.Contains(TEXT("Amber")) || Slot.Contains(TEXT("Ivory")))
            Field(*M,TEXT("Enamel"),15,.23f,.32f,0,true);
        else Field(*M,TEXT("Enamel"),36,.66f,.47f,0,true);
    }
    M->SetVectorParameterValue(TEXT("Color"),Tint);
    return M;
}

void Contact(ULightComponent& Light,float Length)
{
    // World centimetres, so contacts do not grow into a halo as the camera retreats.
    Light.ContactShadowLengthInWS=true;
    Light.ContactShadowLength=Length;
    Light.ContactShadowCastingIntensity=.88f;
    Light.ContactShadowNonCastingIntensity=.38f;
}

void Lighting(AActor& Owner,LightRig Rig)
{
    const bool Garage=Rig==LightRig::Workshop, Outside=Rig==LightRig::Training;
    auto* Sun=NewObject<UDirectionalLightComponent>(&Owner);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetWorldRotation(FRotator(Outside?-32.:-12.,26,0));
    Sun->SetAtmosphereSunLight(true);
    Sun->SetIntensity(Outside?6.8f:2.6f);
    Sun->SetLightColor(Outside?FLinearColor(1.f,.86f,.72f):FLinearColor(.56f,.69f,1.f));
    Sun->SetLightSourceAngle(1.4f);
    Sun->SetVolumetricScatteringIntensity(.45f);
    Contact(*Sun,13.f);
    Sun->RegisterComponent();
    NewObject<USkyAtmosphereComponent>(&Owner)->RegisterComponent();

    auto* Sky=NewObject<USkyLightComponent>(&Owner);
    Sky->SetMobility(EComponentMobility::Movable);
    // Precomputed radiance, convolved once by the engine. The visible sky
    // stays procedural. No per-frame environment capture or second sky dome.
    auto* Env=LoadObject<UTextureCube>(nullptr,Outside?
        TEXT("/Engine/MapTemplates/Sky/DaylightAmbientCubemap.DaylightAmbientCubemap"):
        TEXT("/Engine/MapTemplates/Sky/SunsetAmbientCubemap.SunsetAmbientCubemap"));
    if (Env)
    {
        Sky->SourceType=SLS_SpecifiedCubemap;
        Sky->SetCubemap(Env);
        Sky->SetSourceCubemapAngle(Outside?25.f:148.f);
    }
    Sky->SetIntensity(Outside?.68f:Garage?.22f:.31f);
    Sky->SetLightColor(Outside?FLinearColor(.73f,.85f,1.f):FLinearColor(.35f,.61f,1.f));
    Sky->SetWorldLocation(FVector(-1400,0,1600));
    Sky->RegisterComponent();

    auto* Haze=NewObject<UExponentialHeightFogComponent>(&Owner);
    Haze->SetWorldLocation(FVector(0,0,40));
    Haze->SetFogDensity(Garage?.009f:Outside?.012f:.018f);
    Haze->SetFogHeightFalloff(.4f);
    Haze->SetFogMaxOpacity(.38f);
    Haze->SetFogInscatteringColor(Outside?FLinearColor(.28f,.36f,.48f):FLinearColor(.055f,.092f,.17f));
    Haze->SetStartDistance(260.f);
    Haze->SetVolumetricFog(true);
    Haze->SetVolumetricFogDistance(Garage?2200.f:5800.f);
    Haze->SetVolumetricFogScatteringDistribution(.16f);
    Haze->SetVolumetricFogExtinctionScale(.55f);
    Haze->SetVolumetricFogStartDistance(80.f);
    Haze->SetVolumetricFogNearFadeInDistance(160.f);
    Haze->RegisterComponent();

    auto* Grade=NewObject<UPostProcessComponent>(&Owner);
    Grade->bUnbound=true;
    Grade->Priority=-1;
    auto& S=Grade->Settings;
    S.bOverride_AutoExposureBias=true;
    S.AutoExposureBias=Garage?-.43f:Outside?-.05f:-.25f;
    S.bOverride_AutoExposureSpeedUp=true;
    S.AutoExposureSpeedUp=5.f;
    S.bOverride_AutoExposureSpeedDown=true;
    S.AutoExposureSpeedDown=2.25f;
    S.bOverride_LocalExposureHighlightContrastScale=true;
    S.LocalExposureHighlightContrastScale=.68f;
    S.bOverride_LocalExposureShadowContrastScale=true;
    S.LocalExposureShadowContrastScale=.80f;
    S.bOverride_ColorSaturation=true;
    S.ColorSaturation=FVector4(1.,1.,1.,.93);
    S.bOverride_ColorContrast=true;
    S.ColorContrast=FVector4(1.,1.,1.,1.035);
    S.bOverride_FilmSlope=true;
    S.FilmSlope=.89f;
    S.bOverride_FilmToe=true;
    S.FilmToe=.50f;
    S.bOverride_FilmShoulder=true;
    S.FilmShoulder=.28f;
    S.bOverride_SceneFringeIntensity=true;
    S.SceneFringeIntensity=0.f;
    S.bOverride_BloomIntensity=true;
    S.BloomIntensity=.22f;
    S.bOverride_BloomThreshold=true;
    S.BloomThreshold=.98f;
    S.bOverride_VignetteIntensity=true;
    S.VignetteIntensity=.17f;
    S.bOverride_MotionBlurAmount=true;
    S.MotionBlurAmount=.18f;
    S.bOverride_MotionBlurMax=true;
    S.MotionBlurMax=1.6f;
    S.bOverride_MotionBlurTargetFPS=true;
    S.MotionBlurTargetFPS=60;
    S.bOverride_LumenReflectionQuality=true;
    S.LumenReflectionQuality=1.f;
    S.bOverride_LumenMaxRoughnessToTraceReflections=true;
    S.LumenMaxRoughnessToTraceReflections=.39f;
    Grade->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("Slice lighting rig=%d environment=%s shadow contact=13cm bias=%.2f blur=%.2f"),
        int(Rig),*GetNameSafe(Env),S.AutoExposureBias,S.MotionBlurAmount);
}
}
