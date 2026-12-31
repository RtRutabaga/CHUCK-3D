// -ChuckZephyrosClip (Claude, 2026-12-31; the user: "zephyros's hands and beard and body sometimes intersect in wrong ways"): his
// skin worked out from the pose every tenth of a second, and how deep each hand and forearm is in his trunk, his head and his
// other arm, how much of the hands is in the beard, and how deep the beard is in his chest. All in cm of the world.
#include "FeyZephyros.h"
#include "CityThrow.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Rendering/SkeletalMeshRenderData.h"

void AFeyZephyros::AuditClip(float Dt)
{
    static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("ChuckZephyrosClip"));
    if (!bOn || !Pose.bReady) return;
    static float Wait = 0.f; if ((Wait -= Dt) > 0.f) return; Wait = .15f;
    enum { KTrunk, KHead, KArmL, KArmR, KHandL, KHandR, KNone };
    struct FV { FVector P, N; int32 B[4]; float W[4]; int32 Kind; };
    static TArray<FV> Vs;
    if (!Vs.Num())
    {
        const USkeletalMesh* Mesh = Cast<USkeletalMesh>(Body->GetSkinnedAsset()); const FSkeletalMeshRenderData* R = Mesh ? Mesh->GetResourceForRendering() : nullptr; if (!R || !R->LODRenderData.Num()) return;
        const FSkeletalMeshLODRenderData& L = R->LODRenderData[0]; const FSkinWeightVertexBuffer& Sw = *L.GetSkinWeightVertexBuffer();
        TArray<int32> Kinds;
        for (int32 B = 0; B < Pose.Names.Num(); ++B)
        {
            const FString N = Pose.Names[B].ToString().ToLower(); const bool bR = N.EndsWith(TEXT("_r")); int32 K = KNone;
            if (FingerOf[B] != INDEX_NONE || N.StartsWith(TEXT("hand"))) K = bR ? KHandR : KHandL; else if (N.StartsWith(TEXT("lowerarm"))) K = bR ? KArmR : KArmL;
            else if (N.StartsWith(TEXT("spine")) || N == TEXT("pelvis") || N.StartsWith(TEXT("thigh")) || N.StartsWith(TEXT("calf"))) K = KTrunk;
            else if (N == TEXT("head") || N == TEXT("jaw") || N == TEXT("neck_01")) K = KHead;
            Kinds.Add(K);
        }
        for (const FSkelMeshRenderSection& Sec : L.RenderSections) for (uint32 I = Sec.BaseVertexIndex; I < Sec.BaseVertexIndex + Sec.NumVertices; ++I)
        {
            FV V; V.P = FVector(L.StaticVertexBuffers.PositionVertexBuffer.VertexPosition(I)); V.N = FVector(FVector4(L.StaticVertexBuffers.StaticMeshVertexBuffer.VertexTangentZ(I))); float Sum = 0.f, Most = 0.f; V.Kind = KNone;
            for (int32 J = 0; J < 4; ++J) { V.B[J] = Sec.BoneMap[Sw.GetBoneIndex(I, J)]; V.W[J] = Sw.GetBoneWeight(I, J) / 65535.f; Sum += V.W[J]; if (V.W[J] > Most) { Most = V.W[J]; V.Kind = Kinds[V.B[J]]; } }
            if (Sum > .01f) { for (float& W : V.W) W /= Sum; if (V.Kind != KNone) Vs.Add(V); }
        }
        // the trunk's rest profile along his front: for the code's own shape of him
        for (float Z = 60.f; Z < 170.f; Z += 8.f) { float F = -99.f, S = -99.f; for (const FV& V : Vs) if (V.Kind == KTrunk && FMath::Abs(V.P.Z - Z) < 4.f) { F = FMath::Max(F, float(V.P | Fw)); S = FMath::Max(S, float(V.P | Out[0])); } UE_LOG(LogTemp, Display, TEXT("CHUCK_ZCLIP_PROFILE z=%.0f front=%.1f side=%.1f"), Z, F, S); }
        for (const int32 B : {Bone[BPelvis], Bone[BSpine1], Bone[BSpine2], Bone[BSpine3], Bone[BNeck], Bone[BHead], Bone[BUpL], Bone[BLoL], Bone[BHandL]}) UE_LOG(LogTemp, Display, TEXT("CHUCK_ZCLIP_BONE %s front=%.1f side=%.1f z=%.1f"), *Pose.Names[B].ToString(), Pose.RestHead[B] | Fw, Pose.RestHead[B] | Out[0], Pose.RestHead[B].Z);
        UE_LOG(LogTemp, Display, TEXT("CHUCK_ZCLIP_MESH verts=%d"), Vs.Num());
    }
    TArray<FVector> P, N; P.SetNumUninitialized(Vs.Num()); N.SetNumUninitialized(Vs.Num());
    constexpr float Cell = 6.f; TMultiMap<FIntVector, int32> Grid; const auto At = [](const FVector& X) { return FIntVector(FMath::FloorToInt(X.X / Cell), FMath::FloorToInt(X.Y / Cell), FMath::FloorToInt(X.Z / Cell)); };
    for (int32 I = 0; I < Vs.Num(); ++I)
    {
        const FV& V = Vs[I]; P[I] = N[I] = FVector::ZeroVector;
        for (int32 J = 0; J < 4; ++J) if (V.W[J] > 0.f) { const int32 B = V.B[J]; P[I] += V.W[J] * (Pose.Head[B] + Pose.Turned[B].RotateVector(V.P - Pose.RestHead[B])); N[I] += V.W[J] * Pose.Turned[B].RotateVector(V.N); }
        N[I].Normalize(); Grid.Add(At(P[I]), I);
    }
    // how far behind the nearest face of the wanted kind a point is
    const auto Depth = [&](const FVector& X, TFunctionRef<bool(int32)> Of)
    {
        const FIntVector C = At(X); float Best = 1e9f; int32 Near = -1; TArray<int32> In;
        for (int32 A = -1; A < 2; ++A) for (int32 B = -1; B < 2; ++B) for (int32 D = -1; D < 2; ++D) { In.Reset(); Grid.MultiFind(C + FIntVector(A, B, D), In); for (const int32 I : In) if (Of(Vs[I].Kind)) { const float Q = float(FVector::DistSquared(P[I], X)); if (Q < Best) { Best = Q; Near = I; } } }
        return Near < 0 ? 0.f : FMath::Max(0.f, -float((X - P[Near]) | N[Near])) * Scale;
    };
    const FTransform C = Body->GetComponentTransform(); const FVector Bt = C.InverseTransformPosition(BeardAt), Bd = C.InverseTransformVectorNoScale(BeardHang.RotateVector(C.TransformVectorNoScale(FVector(0, 0, -1)))).GetSafeNormal();
    const FVector BdNow = BeardDir.IsZero() ? Bd : C.InverseTransformVectorNoScale(BeardDir).GetSafeNormal();
    float Hand[2][4] = {}, Fore[2] = {}, InBeard[2] = {}; int32 Tick = 0;
    for (int32 I = 0; I < Vs.Num(); ++I)
    {
        const int32 K = Vs[I].Kind; if (K < KArmL || K > KHandR || (++Tick % 3)) continue; const int32 S = (K == KArmR || K == KHandR) ? 1 : 0; const bool bHand = K >= KHandL;
        const float Tr = Depth(P[I], [](int32 Q) { return Q == KTrunk; });
        if (!bHand) { Fore[S] = FMath::Max(Fore[S], Tr); continue; }
        Hand[S][0] = FMath::Max(Hand[S][0], Tr); Hand[S][1] = FMath::Max(Hand[S][1], Depth(P[I], [](int32 Q) { return Q == KHead; }));
        Hand[S][2] = FMath::Max(Hand[S][2], Depth(P[I], [S](int32 Q) { return S ? Q == KArmL || Q == KHandL : Q == KArmR || Q == KHandR; }));
        const float U = float((P[I] - Bt) | BdNow); if (U > 0.f && U < 58.f) InBeard[S] = FMath::Max(InBeard[S], (FMath::Lerp(5.f, 2.f, U / 58.f) - float((P[I] - Bt - BdNow * U).Size())) * Scale);
    }
    // the beard's middle line against the furthest-out of his trunk at its height, straight before him
    float Chest = 0.f; const FVector Side = FVector::UpVector ^ Fw;
    for (float U = 7.f; U < 58.f; U += 4.f) { const FVector X = Bt + BdNow * U; float F = -1e6f; for (int32 I = 0; I < Vs.Num(); ++I) if (Vs[I].Kind == KTrunk && FMath::Abs(P[I].Z - X.Z) < 2.5f && FMath::Abs((P[I] - X) | Side) < 3.f) F = FMath::Max(F, float((P[I] - X) | Fw)); if (F > -1e5f) Chest = FMath::Max(Chest, F * Scale); }
    const float V = State == EState::Throw ? ThrowClock - ACityThrow::Speech : -StateClock;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_ZCLIP state=%s v=%.1f trunk=%.0f,%.0f head=%.0f,%.0f other=%.0f,%.0f fore=%.0f,%.0f in_beard=%.0f,%.0f beard_in_chest=%.0f"), GetStateName(), V, Hand[0][0], Hand[1][0], Hand[0][1], Hand[1][1], Hand[0][2], Hand[1][2], Fore[0], Fore[1], InBeard[0], InBeard[1], Chest);
}
