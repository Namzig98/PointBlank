#pragma once

#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "SceneFinish.h"

// Both range rigs drive the same four sibling influences. Only transforms
// cross the animation worker boundary, never component or asset writes.
struct FOperatorHeadFit
{
    inline static const FName Bones[] = { "spine_05", "neck_01", "neck_02", "head" };
    FTransform Delta[UE_ARRAY_COUNT(Bones)];

    static void Initialize(UPoseableMeshComponent& Part)
    {
        Part.SetHiddenInGame(true);
        Part.SetCastShadow(false);
        Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part.SetGenerateOverlapEvents(false);
        auto* Asset = LoadObject<USkeletalMesh>(nullptr,
            TEXT("/Game/PointBlank/Characters/OperatorA/SK_PB_OperatorA.SK_PB_OperatorA"));
        if (!Asset) return;
        const auto& Rig = Asset->GetRefSkeleton();
        const int Root = Rig.FindBoneIndex("fit_root");
        if (Root < 0 || Rig.GetParentIndex(Root) != INDEX_NONE) return;
        for (FName Name : Bones)
        {
            const int Joint = Rig.FindBoneIndex(Name);
            if (Joint < 0 || Rig.GetParentIndex(Joint) != Root) return;
        }
        Part.SetSkinnedAssetAndUpdate(Asset, true);
        SceneFinish::Art(Part);
        if (SceneFinish::Active()) Part.SetCastShadow(true);
    }

    // Preserve the original animated joint positions inside the collar.
    static void Tuck(FTransform& Neck, FTransform& Upper, FTransform& Head)
    {
        constexpr double InnerNeck = .25;
        Neck.SetScale3D(FVector(InnerNeck));
        Upper.ScaleTranslation(1. / InnerNeck);
        Head.ScaleTranslation(1. / InnerNeck);
        Head.SetScale3D(FVector::ZeroVector);
    }

    void Apply(UPoseableMeshComponent& Part) const
    {
        const auto& Rig = Part.GetSkinnedAsset()->GetRefSkeleton();
        const auto& Bind = Rig.GetRefBonePose();
        const int Root = Rig.FindBoneIndex("fit_root");
        auto& Pose = Part.BoneSpaceTransforms;
        for (int I = 0; I < UE_ARRAY_COUNT(Bones); ++I)
        {
            const int Joint = Rig.FindBoneIndex(Bones[I]);
            Pose[Joint] = (Bind[Joint] * Bind[Root] * Delta[I]).GetRelativeTransform(Pose[Root]);
        }
        Part.MarkRefreshTransformDirty();
        Part.SetHiddenInGame(false);
    }
};
