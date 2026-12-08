#pragma once
#include "CoreMinimal.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"

/**
 * A pose solved in component space for a code-posed creature (Claude, 2026-12-06; AFeyZephyros, AFeyGriffon), the way
 * AFeyHare does it: each bone keeps its rest head and the direction to its child, and is turned about its own joint;
 * children follow their parent's turn. The rest transforms keep any mirroring scale an import left in them (composing
 * rotations through such scales sent the hare's limbs astray), so nothing here composes rotations through local
 * transforms.
 *
 * Use: Init once from the mesh; then each frame, for every bone in order, Begin(B), turn or aim it (Aim, Turn, Move),
 * and End(B); then Apply.
 */
struct FChuckBonePose
{
    TArray<int32> Parent;
    TArray<FName> Names;
    TArray<FTransform> RestT;      // component-space rest transforms
    TArray<FVector> RestHead, RestDir;
    TArray<float> Len;
    TArray<FVector> Head;          // this frame's joint positions (component space)
    TArray<FQuat> Turned;          // this frame's turn of each bone from its rest (component space)
    TArray<float> Scale;           // each bone's size (1 at rest; its children's joints move with it); set before Begin
    bool bReady = false;

    bool Init(const USkeletalMesh* Mesh)
    {
        bReady = false;
        if (!Mesh) return false;
        const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
        const int32 N = Ref.GetNum();
        if (!N) return false;
        const TArray<FTransform>& Local = Ref.GetRefBonePose();
        Parent.SetNum(N); Names.SetNum(N); RestT.SetNum(N); RestHead.SetNum(N); RestDir.SetNum(N); Len.SetNum(N);
        Head.SetNum(N); Turned.Init(FQuat::Identity, N); Scale.Init(1.f, N);
        for (int32 B = 0; B < N; ++B)
        {
            Parent[B] = Ref.GetParentIndex(B); Names[B] = Ref.GetBoneName(B);
            RestT[B] = Parent[B] >= 0 ? Local[B] * RestT[Parent[B]] : Local[B];
            RestHead[B] = RestT[B].GetTranslation();
        }
        // The direction to the child (the farthest-reaching one by component-space distance), else along the bone's own X.
        TArray<int32> Child; Child.Init(INDEX_NONE, N);
        TArray<float> Best; Best.Init(0.f, N);
        for (int32 B = 0; B < N; ++B)
            if (Parent[B] >= 0)
            {
                const float D = static_cast<float>(FVector::Dist(RestHead[B], RestHead[Parent[B]]));
                if (D > .5f && D > Best[Parent[B]]) { Best[Parent[B]] = D; Child[Parent[B]] = B; }
            }
        for (int32 B = 0; B < N; ++B)
        {
            RestDir[B] = Child[B] != INDEX_NONE ? RestHead[Child[B]] - RestHead[B] : RestT[B].GetRotation().GetAxisX() * 8.f;
            Len[B] = static_cast<float>(RestDir[B].Size());
        }
        bReady = true;
        return true;
    }
    int32 Find(const TCHAR* Name) const { return Names.IndexOfByKey(FName(Name)); }
    /** Prefer this child for B's direction (a chain's own next bone rather than a farther side branch). */
    void PreferChild(int32 B, int32 C) { if (B >= 0 && C >= 0) { RestDir[B] = RestHead[C] - RestHead[B]; Len[B] = static_cast<float>(RestDir[B].Size()); } }
    void SetDir(int32 B, const FVector& Dir) { if (B >= 0) { RestDir[B] = Dir; Len[B] = static_cast<float>(Dir.Size()); } }

    /** Start bone B this frame: it follows its parent. */
    void Begin(int32 B)
    {
        const int32 Pa = Parent[B];
        if (Pa >= 0) { Turned[B] = Turned[Pa]; Head[B] = Head[Pa] + Turned[Pa].RotateVector(RestHead[B] - RestHead[Pa]) * Scale[Pa]; }
        else { Turned[B] = FQuat::Identity; Head[B] = RestHead[B]; }
    }
    /** Turned by Q (component space) about its own joint. */
    void Turn(int32 B, const FQuat& Q) { Turned[B] = (Q * Turned[B]).GetNormalized(); }
    /** Turned so its rest direction points along Dir; Weight blends from where it is. */
    void Aim(int32 B, const FVector& Dir, float Weight = 1.f)
    {
        const FVector Cur = Turned[B].RotateVector(RestDir[B]).GetSafeNormal(), Want = Dir.GetSafeNormal();
        if (Cur.IsNearlyZero() || Want.IsNearlyZero()) return;
        const FQuat Q = FQuat::FindBetweenNormals(Cur, Want);
        Turn(B, Weight >= 1.f ? Q : FQuat::Slerp(FQuat::Identity, Q, FMath::Clamp(Weight, 0.f, 1.f)));
    }
    /** Turned so a vector fixed in the bone (rest, component space) points along Dir, keeping it about the bone's axis:
     *  the roll (a palm turned up, a wing's face). */
    void Roll(int32 B, const FVector& RestVec, const FVector& Dir, float Weight = 1.f)
    {
        const FVector Ax = Turned[B].RotateVector(RestDir[B]).GetSafeNormal();
        FVector Cur = Turned[B].RotateVector(RestVec); Cur -= Ax * FVector::DotProduct(Cur, Ax);
        FVector Want = Dir - Ax * FVector::DotProduct(Dir, Ax);
        if (!Cur.Normalize() || !Want.Normalize()) return;
        const float Ang = FMath::Atan2(static_cast<float>(FVector::DotProduct(FVector::CrossProduct(Cur, Want), Ax)), static_cast<float>(FVector::DotProduct(Cur, Want)));
        Turn(B, FQuat(Ax, Ang * FMath::Clamp(Weight, 0.f, 1.f)));
    }
    /** Where its tip is (its child's joint, or the end of its own direction). */
    FVector Tip(int32 B) const { return Head[B] + Turned[B].RotateVector(RestDir[B]) * Scale[B]; }
    void Apply(UPoseableMeshComponent* Mesh)
    {
        for (int32 B = 0; B < Names.Num(); ++B)
            Mesh->SetBoneTransformByName(Names[B], FTransform(Turned[B] * RestT[B].GetRotation(), Head[B], RestT[B].GetScale3D() * Scale[B]), EBoneSpaces::ComponentSpace);
        Mesh->MarkRefreshTransformDirty();
    }
    /** The middle joint of a two-bone reach from Root to Goal (lengths A, B), bent toward Pole. */
    static FVector Knee(const FVector& Root, const FVector& Goal, float A, float B, const FVector& Pole)
    {
        FVector U = Goal - Root; float D = static_cast<float>(U.Size());
        if (D < 1e-3f) return Root + Pole.GetSafeNormal() * A;
        U /= D; D = FMath::Clamp(D, FMath::Abs(A - B) + .01f, A + B - .01f);
        FVector P = Pole - U * FVector::DotProduct(Pole, U); if (!P.Normalize()) P = FVector::UpVector;
        const float Along = (A * A - B * B + D * D) / (2.f * D);
        return Root + U * Along + P * FMath::Sqrt(FMath::Max(0.f, A * A - Along * Along));
    }
};
