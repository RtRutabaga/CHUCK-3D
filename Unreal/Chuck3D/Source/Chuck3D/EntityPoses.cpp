// -ChuckEntityPoses (Claude, 2026-12-31; the user: "the entities move their hands into their heads when they do their hands up pose
// make it more natural, and legs are still intersecting with seats some"): each of the cabin's Entities held in each of his poses,
// and how deep his skin is where it should not be, worked out from the mesh and its pose: his hands in his own head (with what
// is built on it) and trunk, his legs and back in the seat. Stills in Saved/Screenshots/Entities. The editor only (the mesh's CPU data).
#include "CabinSetting.h"
#include "ChuckCharacter.h"
#include "DockGameMode.h"
#include "DockNPC.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
    enum EPart : uint8 { PNone, PHead, PTrunk, PArm, PHand, PThigh, PShin };
    struct FSkinPoint { FVector P, N; uint8 Part; };
    void ReadSkin(const ADockNPC* N, TArray<FSkinPoint>& Out)
    {
        Out.Reset(); const UPoseableMeshComponent* C = N->GetBody(); const USkeletalMesh* M = C ? Cast<USkeletalMesh>(C->GetSkinnedAsset()) : nullptr; const FSkeletalMeshRenderData* R = M ? M->GetResourceForRendering() : nullptr; if (!R || !R->LODRenderData.Num()) return;
        const FSkeletalMeshLODRenderData& L = R->LODRenderData[0]; const FSkinWeightVertexBuffer& Sw = *L.GetSkinWeightVertexBuffer(); const FReferenceSkeleton& Ref = M->GetRefSkeleton();
        TArray<FMatrix> To; TArray<uint8> Part; const FTransform W = C->GetComponentTransform();
        for (int32 B = 0; B < Ref.GetNum(); ++B)
        {
            To.Add(FMatrix(M->GetRefBasesInvMatrix()[B]) * (C->GetBoneTransform(B, FTransform::Identity) * W).ToMatrixWithScale());
            uint8 K = PNone; for (int32 A = B; A != INDEX_NONE && K == PNone; A = Ref.GetParentIndex(A))
            {
                const FString S = Ref.GetBoneName(A).ToString().ToLower();
                K = S.StartsWith(TEXT("hand")) ? PHand : S.StartsWith(TEXT("lowerarm")) || S.StartsWith(TEXT("upperarm")) ? PArm : S.StartsWith(TEXT("calf")) || S.StartsWith(TEXT("foot")) ? PShin : S.StartsWith(TEXT("thigh")) ? PThigh : S == TEXT("head") ? PHead : S.StartsWith(TEXT("spine")) || S == TEXT("pelvis") ? PTrunk : PNone;
            }
            Part.Add(K);
        }
        for (const FSkelMeshRenderSection& Sec : L.RenderSections) for (uint32 I = Sec.BaseVertexIndex; I < Sec.BaseVertexIndex + Sec.NumVertices; ++I)
        {
            const FVector P0(L.StaticVertexBuffers.PositionVertexBuffer.VertexPosition(I)), N0(FVector4(L.StaticVertexBuffers.StaticMeshVertexBuffer.VertexTangentZ(I))); FSkinPoint V{FVector::ZeroVector, FVector::ZeroVector, PNone}; float Most = 0.f, Sum = 0.f;
            for (int32 J = 0; J < 4; ++J) { const float Wt = Sw.GetBoneWeight(I, J) / 65535.f; if (Wt <= 0.f) continue; const int32 B = Sec.BoneMap[Sw.GetBoneIndex(I, J)]; Sum += Wt; V.P += Wt * To[B].TransformPosition(P0); V.N += Wt * To[B].TransformVector(N0); if (Wt > Most) { Most = Wt; V.Part = Part[B]; } }
            if (Sum < .01f || V.Part == PNone) continue; V.P /= Sum; V.N.Normalize(); Out.Add(V);
        }
        // what is built on his head counts as his head
        TInlineComponentArray<UProceduralMeshComponent*> Kits(N);
        for (UProceduralMeshComponent* K : Kits) for (int32 S = 0; S < K->GetNumSections(); ++S) for (const FProcMeshVertex& V : K->GetProcMeshSection(S)->ProcVertexBuffer) Out.Add({K->GetComponentTransform().TransformPosition(V.Position), K->GetComponentTransform().TransformVectorNoScale(V.Normal).GetSafeNormal(), PHead});
    }
}

void StartEntityPoses(UWorld* World)
{
    struct FRun { FTimerHandle Timer; int32 Who = 0, Act = 0, Step = 0, Bad = 0; double At = 0; bool bIn = false; ACameraActor* Cam = nullptr; };
    auto R = MakeShared<FRun>();
    World->GetTimerManager().SetTimer(R->Timer, [World, R]()
    {
        const double Now = World->GetTimeSeconds(), T = Now - R->At; auto* PC = World->GetFirstPlayerController(); if (!PC || !PC->GetPawn()) return;
        if (!R->bIn) { auto* Mode = World->GetAuthGameMode<ADockGameMode>(); if (Now < 2. || !Mode) return; R->bIn = Mode->StartFromMenu(TEXT("CabinFront")); R->At = Now; return; }
        ACabinSetting* C = nullptr; for (TActorIterator<ACabinSetting> It(World); It; ++It) C = *It;
        if (!C || C->GetEntityList().Num() < 4) { if (T > 60.) { UE_LOG(LogTemp, Error, TEXT("CHUCK_ENTITY_POSES_COMPLETE failures=99")); FPlatformMisc::RequestExitWithStatus(false, 1); } return; }
        if (!C->bHoldActs) { C->bHoldActs = true; R->At = Now; return; }
        if (!R->Cam && T < 6.5) return;
        struct FAct { const TCHAR* Name; float Talk, See, Hold; }; static const FAct Acts[] = {{TEXT("rest"), 0, 0, 0}, {TEXT("talk"), 1, 0, 0}, {TEXT("see_half"), 0, .5f, 0}, {TEXT("see"), 0, 1, 0}, {TEXT("hold_third"), 0, 0, .33f}, {TEXT("hold_two"), 0, 0, .67f}, {TEXT("hold"), 0, 0, 1}};
        if (R->Act >= int32(UE_ARRAY_COUNT(Acts))) { R->Act = 0; ++R->Who; R->Step = 0; }
        if (R->Who >= 4) { World->GetTimerManager().ClearTimer(R->Timer); UE_LOG(LogTemp, Display, TEXT("CHUCK_ENTITY_POSES_COMPLETE failures=%d"), R->Bad); FPlatformMisc::RequestExitWithStatus(false, R->Bad ? 1 : 0); return; }
        ADockNPC* N = C->GetEntityList()[R->Who]; const FAct& A = Acts[R->Act]; const FVector F = N->GetActorForwardVector(), Rt = N->GetActorRightVector(), At = N->GetActorLocation();
        ADockNPC::FEntityAct E; E.Talk = A.Talk; E.TalkSide = R->Who % 2; E.TalkPhase = 1.f; E.Vision = A.See; E.Despair = A.Hold; N->EntityAct = E;
        if (!R->Cam) { R->Cam = World->SpawnActor<ACameraActor>(); R->Cam->GetCameraComponent()->bConstrainAspectRatio = false; R->Cam->GetCameraComponent()->SetFieldOfView(50.f); PC->SetViewTarget(R->Cam); }
        const float Sd = R->Who == 1 || R->Who == 2 ? -1.f : 1.f; const FVector Mid = At + FVector(0, 0, 5.f) + F * 20.f, Eye = Mid + (R->Step < 2 ? F * 165.f + Rt * Sd * 30.f + FVector(0, 0, 18.f) : F * 125.f + Rt * Sd * 110.f + FVector(0, 0, -5.f));
        R->Cam->SetActorLocationAndRotation(Eye, (Mid - Eye).Rotation());
        if (R->Step == 0) { R->At = Now; R->Step = 1; return; }
        if (R->Step == 2) { if (T > .2) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("Entities/%d_%d_%s_side.png"), R->Who, R->Act, A.Name), false, false); R->Step = 3; R->At = Now; } return; }
        if (R->Step == 3) { if (T > .15) { R->Step = 0; ++R->Act; } return; }
        if (T < .5) return;
        FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("Entities/%d_%d_%s.png"), R->Who, R->Act, A.Name), false, false); R->Step = 2; R->At = Now;
        TArray<FSkinPoint> V; ReadSkin(N, V); const FTransform Me = N->GetActorTransform();
        // a hand's skin behind the nearest face of his head or trunk
        float InHead = 0.f, InTrunk = 0.f, Near = 99.f;
        for (int32 I = 0; I < V.Num(); I += 3) if (V[I].Part == PHand)
            for (const uint8 K : {uint8(PHead), uint8(PTrunk)})
            {
                float Best = 1e9f; int32 B = -1; for (int32 J = 0; J < V.Num(); ++J) if (V[J].Part == K) { const float D = float(FVector::DistSquared(V[J].P, V[I].P)); if (D < Best) { Best = D; B = J; } }
                if (B < 0) continue; const float In = -float((V[I].P - V[B].P) | V[B].N); if (In < .75f * FMath::Sqrt(Best)) { if (K == PHead) Near = FMath::Min(Near, FMath::Sqrt(Best)); continue; }   // (inside, its nearest face is square before it; else it is only beside an edge)
                if (K == PHead) Near = FMath::Min(Near, FMath::Sqrt(Best)); if (Best < 400.f) { float& X = K == PHead ? InHead : InTrunk; X = FMath::Max(X, In); }
            }
        // his legs and back in the seat: under its top and behind its front both, and by how much the nearer of the two
        float Seat[8] = {}; FVector Worst[8]; for (FVector& W : Worst) W = FVector::ZeroVector; int32 Count[8] = {}; FCollisionQueryParams Q(TEXT("EntitySeat"), true); for (ADockNPC* O : C->GetEntityList()) Q.AddIgnoredActor(O); Q.AddIgnoredActor(PC->GetPawn());
        for (int32 I = 0; I < V.Num(); I += 2)
        {
            const uint8 K = V[I].Part; if (K == PHead || K == PNone) continue; FHitResult H; const FVector P = V[I].P; float In = 1e9f;
            for (const FVector& D : {FVector(0, 0, 1), F}) { const FVector S = P + D * 45.f; if (!World->LineTraceSingleByChannel(H, S, P, ECC_Visibility, Q)) { In = 0.f; break; } In = FMath::Min(In, H.bStartPenetrating ? 45.f : 45.f - H.Distance); }
            if (In > .5f) ++Count[K]; if (In > Seat[K]) { Seat[K] = In; Worst[K] = Me.InverseTransformPosition(P); }
        }
        const bool bBad = InHead > 1.f || InTrunk > 2.f || Seat[PShin] > 1.f || Seat[PHand] > 1.f || Seat[PArm] > 2.f; R->Bad += bBad;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_ENTITY_POSE %d %s ok=%d hand_in_head=%.1f hand_to_head=%.1f hand_in_trunk=%.1f seat: shin=%.1f(%d)@%s thigh=%.1f(%d)@%s back=%.1f(%d)@%s arm=%.1f hand=%.1f"), R->Who, A.Name, !bBad, InHead, Near, InTrunk,
            Seat[PShin], Count[PShin], *Worst[PShin].ToCompactString(), Seat[PThigh], Count[PThigh], *Worst[PThigh].ToCompactString(), Seat[PTrunk], Count[PTrunk], *Worst[PTrunk].ToCompactString(), Seat[PArm], Seat[PHand]);
    }, 1.f / 60.f, true);
}
