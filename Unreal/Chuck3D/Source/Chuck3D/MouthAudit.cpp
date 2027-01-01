// -ChuckMouthAudit (Claude, 2026-12-31; the user: "make sure their mouths move and also audit centaur trio for the same"): every
// speaker of one region talked to, and how far the skin over the jaw really moves in the head's own frame while he speaks,
// worked out from the mesh and its pose (a jaw bone turning proves nothing if no skin hangs on it), with a close look at each at a
// loud moment. With -ChuckReturned the townsfolk of the return; with -ChuckChultTest the bus stop, the city by night and day,
// and the Crossroads trio, each on his own words.
#include "ChuckCharacter.h"
#include "DockGameMode.h"
#include "DockNPC.h"
#include "FeyTrio.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
    /** The skin that goes with someone's jaw. */
    struct FMouth
    {
        struct FV { FVector P; int32 B[4]; float W[4]; };
        TArray<FV> Vs; TArray<FMatrix> Inv; TArray<FVector> Shut; int32 Head = INDEX_NONE; float Most = 0.f; int32 Bridges = 0; FVector Lips = FVector::ZeroVector;
        void Read(const USkinnedMeshComponent* C)
        {
            Vs.Reset(); Shut.Reset(); Most = 0.f; Inv.Reset(); const USkeletalMesh* M = C ? Cast<USkeletalMesh>(C->GetSkinnedAsset()) : nullptr; const FSkeletalMeshRenderData* R = M ? M->GetResourceForRendering() : nullptr; if (!R || !R->LODRenderData.Num()) return;
            Head = C->GetBoneIndex(TEXT("head")); const int32 Jaw = C->GetBoneIndex(TEXT("jaw")); if (Head == INDEX_NONE || Jaw == INDEX_NONE) return;
            for (const FMatrix44f& X : M->GetRefBasesInvMatrix()) Inv.Add(FMatrix(X));
            const FSkeletalMeshLODRenderData& L = R->LODRenderData[0]; const FSkinWeightVertexBuffer& Sw = *L.GetSkinWeightVertexBuffer();
            TMap<uint32, float> Share; const auto At = [&](uint32 I) { return FVector(L.StaticVertexBuffers.PositionVertexBuffer.VertexPosition(I)); };
            for (const FSkelMeshRenderSection& Sec : L.RenderSections) for (uint32 I = Sec.BaseVertexIndex; I < Sec.BaseVertexIndex + Sec.NumVertices; ++I)
            {
                FV V; V.P = FVector(L.StaticVertexBuffers.PositionVertexBuffer.VertexPosition(I)); float On = 0.f, Sum = 0.f;
                for (int32 J = 0; J < 4; ++J) { V.B[J] = Sec.BoneMap[Sw.GetBoneIndex(I, J)]; V.W[J] = Sw.GetBoneWeight(I, J) / 65535.f; Sum += V.W[J]; if (V.B[J] == Jaw) On += V.W[J]; }
                Share.Add(I, On);
                if (On > .3f && Sum > .01f) { for (float& W : V.W) W /= Sum; Vs.Add(V); }
            }
            // Edges at the front of the mouth with one end on the jaw and the other off it: skin hung between the lips, or lips
            // that stay shut (Tools/fix_mouth_weights.py). None on a good mouth.
            if (!Vs.Num()) return; const FVector Skull = Inv[Head].InverseTransformPosition(FVector::ZeroVector); FVector Way = FVector::ZeroVector; for (const FV& V : Vs) Way += V.P - Skull;
            Way = Way.GetSafeNormal2D(); double Front = 0.; for (const FV& V : Vs) Front = FMath::Max(Front, (V.P - Skull) | Way); TSet<uint64> Seen;
            Bridges = 0; const FRawStaticIndexBuffer16or32Interface* Ix = L.MultiSizeIndexContainer.GetIndexBuffer();
            for (int32 I = 0; Ix && I + 2 < Ix->Num(); I += 3) for (int32 J = 0; J < 3; ++J)
            {
                const float* A = Share.Find(Ix->Get(I + J)); const float* B = Share.Find(Ix->Get(I + (J + 1) % 3)); if (!A || !B || FMath::Abs(*A - *B) <= .8f) continue;
                const uint32 U = Ix->Get(I + J), V = Ix->Get(I + (J + 1) % 3); if (((At(U) - Skull) | Way) > .86 * Front && ((At(V) - Skull) | Way) > .86 * Front) { Seen.Add(uint64(FMath::Min(U, V)) << 32 | FMath::Max(U, V)); Bridges = Seen.Num(); }
            }
        }
        void Look(const USkinnedMeshComponent* C, bool bShut)
        {
            if (!Vs.Num() || Head == INDEX_NONE) return; const FTransform H = C->GetBoneTransform(Head, FTransform::Identity); TArray<FVector> Now; Now.Reserve(Vs.Num()); FVector Mid = FVector::ZeroVector;
            for (const FV& V : Vs)
            {
                FVector P = FVector::ZeroVector; for (int32 J = 0; J < 4; ++J) if (V.W[J] > 0.f) P += V.W[J] * C->GetBoneTransform(V.B[J], FTransform::Identity).TransformPosition(Inv[V.B[J]].TransformPosition(V.P));
                Mid += P; Now.Add(H.GetRotation().UnrotateVector(P - H.GetTranslation()));   // (its scale left out: some skeletons carry 100)
            }
            Lips = C->GetComponentTransform().TransformPosition(Mid / Vs.Num());
            if (bShut || !Shut.Num()) { Shut = Now; return; }
            for (int32 I = 0; I < Now.Num(); ++I) Most = FMath::Max(Most, float(FVector::Dist(Now[I], Shut[I])));
        }
    };
}

void StartMouthAudit(UWorld* World)
{
    struct FRun
    {
        FTimerHandle Timer; int32 Stage = -1, At = -1, Failures = 0, Heard = 0, Take = 0, Tries = 0; double From = 0; bool bTalk = false, bShot = false; TArray<const TCHAR*> Stages; TArray<TWeakObjectPtr<ADockNPC>> Who; TSet<FString> Done;
        FMouth M[3]; float Widest = 0.f, Best[3] = {}; bool bTrioShot[3] = {}; ACameraActor* Cam = nullptr;
    };
    auto R = MakeShared<FRun>(); const bool bBack = FParse::Param(FCommandLine::Get(), TEXT("ChuckReturned"));
    if (bBack) R->Stages = {TEXT("")}; else R->Stages = {TEXT("PhlegAscent"), TEXT("CityArrival"), TEXT("CityDayPlaza"), TEXT("FeyCrossroads")};
    World->GetTimerManager().SetTimer(R->Timer, [World, R, bBack]()
    {
        auto* Chuck = Cast<AChuckCharacter>(World->GetFirstPlayerController() ? World->GetFirstPlayerController()->GetPawn() : nullptr); if (!Chuck) return;
        const double Now = World->GetTimeSeconds(), T = Now - R->From;
        const auto Say = [&](const FString& Name, bool bOk, float Skin, float Jaw, const FMouth* M) { const int32 Seams = M ? M->Bridges : 0; bOk &= Seams == 0; R->Failures += !bOk; ++R->Heard; UE_LOG(LogTemp, Display, TEXT("CHUCK_MOUTH %s ok=%d skin_cm=%.2f jaw=%.1f verts=%d seams=%d"), *Name, bOk ? 1 : 0, Skin, Jaw, M ? M->Vs.Num() : 0, Seams); };
        const auto Close = [&](const FVector& Face, const FVector& Way, const FString& Name)
        {
            if (!R->Cam) { R->Cam = World->SpawnActor<ACameraActor>(); R->Cam->GetCameraComponent()->bConstrainAspectRatio = false; R->Cam->GetCameraComponent()->SetFieldOfView(30.f); }
            World->GetFirstPlayerController()->SetViewTarget(R->Cam); const FVector Eye = Face + Way * 75.f + FVector(0, 0, 4.f) + (Way ^ FVector::UpVector) * 26.f; R->Cam->SetActorLocationAndRotation(Eye, (Face + FVector(0, 0, 4.f) - Eye).Rotation());
            if (!Name.IsEmpty()) FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / FString::Printf(TEXT("Mouths/%s.png"), *Name), false, false);
        };
        const auto NextStage = [&]()
        {
            if (++R->Stage >= R->Stages.Num())
            {
                World->GetTimerManager().ClearTimer(R->Timer); UE_LOG(LogTemp, Display, TEXT("CHUCK_MOUTH_AUDIT failures=%d heard=%d voices=%d"), R->Failures, R->Heard, R->Done.Num());
                const int32 F = R->Failures; static FTimerHandle Q; World->GetTimerManager().SetTimer(Q, [F]() { FPlatformMisc::RequestExitWithStatus(false, F ? 1 : 0); }, 1.f, false); return;
            }
            R->From = Now; R->At = -1; R->Who.Reset(); R->Take = 0; R->bTalk = false;
            if (*R->Stages[R->Stage]) if (auto* Mode = World->GetAuthGameMode<ADockGameMode>(); !Mode || !Mode->StartFromMenu(R->Stages[R->Stage])) { ++R->Failures; UE_LOG(LogTemp, Error, TEXT("CHUCK_MOUTH_NO_START %s"), R->Stages[R->Stage]); }
        };
        if (R->Stage < 0) { NextStage(); return; }
        if (R->Stage >= R->Stages.Num()) return;
        if (!bBack && R->Stage == 3)   // ---- the trio: each on his own words, all three recordings
        {
            AFeyTrio* Trio = nullptr; for (TActorIterator<AFeyTrio> It(World); It; ++It) { Trio = *It; break; }
            if (!Trio || Trio->GetLoaded() < 3) { if (T > 40.) { ++R->Failures; NextStage(); } return; }
            if (T < 5.) return;
            static const TCHAR* const Names[3] = {TEXT("Centaur"), TEXT("Satyr"), TEXT("Gnome")};
            if (!R->bTalk)
            {
                if (R->Take == 3) { NextStage(); return; }
                for (int32 I = 0; I < 3; ++I) { R->M[I].Read(Trio->GetPart(I)); R->M[I].Look(Trio->GetPart(I), true); R->Best[I] = 0.f; R->bTrioShot[I] = false; }
                Trio->Talk(Chuck); R->bTalk = true; R->From = Now - 5.; return;   // (from his first word)
            }
            if (!Trio->IsSpeaking() || Trio->GetTake() < 0)
            {
                for (int32 I = 0; I < 3; ++I) Say(FString::Printf(TEXT("Trio_%s_%d"), Names[I], R->Take), R->M[I].Most > .5f, R->M[I].Most, R->Best[I], &R->M[I]);
                ++R->Take; R->bTalk = false; R->From = Now - 5.; return;
            }
            for (int32 I = 0; I < 3; ++I)
            {
                UFeyTalkerMesh* P = Trio->GetPart(I); if (I == Trio->GetTurn() || P->JawOpen < .15f) R->M[I].Look(P, P->JawOpen < .15f); R->Best[I] = FMath::Max(R->Best[I], P->JawOpen);
                if (I == Trio->GetTurn()) { const bool bNow = P->JawOpen > 4.5f && !R->bTrioShot[I] && Trio->GetVoiceTime() > 1.5f; R->bTrioShot[I] |= bNow; const FVector Way = Trio->GetFaceWay(I); Close(R->M[I].Lips, Way, bNow ? FString::Printf(TEXT("Trio_%s_%d"), Names[I], R->Take) : FString()); }
            }
            return;
        }
        if (T < (R->At < 0 ? (bBack ? 6. : 9.) : 0.)) return;
        if (R->At < 0)
        {
            for (TActorIterator<ADockNPC> It(World); It; ++It) if (It->GetVoiceSoundCount() && It->CanTalk() && (bBack ? It->ActorHasTag(TEXT("Townsfolk")) || It->ActorHasTag(TEXT("DockGuard")) || It->ActorHasTag(TEXT("DockGuardB")) || It->ActorHasTag(TEXT("Dwarf")) || It->ActorHasTag(TEXT("Alchemist")) : R->Stage == 0 ? It->ActorHasTag(TEXT("PhlegBusinessman")) : R->Stage == 1 ? It->ActorHasTag(TEXT("CityPerson")) : It->ActorHasTag(TEXT("CityStroller")) || It->ActorHasTag(TEXT("CityLadyInRed")))) R->Who.Add(*It);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_MOUTH_STAGE %s speakers=%d"), R->Stages[R->Stage], R->Who.Num()); if (!R->Who.Num()) { if (T < 40.) return; ++R->Failures; NextStage(); return; }
            R->At = 0; R->bTalk = false; R->From = Now; R->Tries = 0;
        }
        ADockNPC* N = R->Who.IsValidIndex(R->At) ? R->Who[R->At].Get() : nullptr;
        if (R->At >= R->Who.Num()) { NextStage(); return; }
        const FString Key = N ? FString::Printf(TEXT("%s_%d"), *N->GetVoiceName(), int32(N->GetKind())) : FString();
        if (!N || R->Done.Contains(Key) || N->ActorHasTag(TEXT("BobertAwake"))) { ++R->At; R->bTalk = false; R->From = Now; R->Tries = 0; return; }
        if (!R->bTalk)
        {
            // before him, turned to him, and the talk key
            if (R->Tries == 0 || T < .01)
            {
                R->Tries = FMath::Max(R->Tries, 1); N->SetActorHiddenInGame(false); N->SetActorTickEnabled(true); const FVector F = N->GetActorForwardVector().GetSafeNormal2D(); FHitResult H; FCollisionQueryParams Q(TEXT("MouthSpot"), false, Chuck); Q.AddIgnoredActor(N); FVector Spot = N->GetActorLocation() + F * 80.f;
                for (const float Deg : {0.f, 50.f, -50.f, 100.f, -100.f, 180.f}) { const FVector P = N->GetActorLocation() + FRotator(0, Deg + 25.f * (R->Tries - 1), 0).RotateVector(F) * 85.f; if (World->LineTraceSingleByChannel(H, P + FVector(0, 0, 40.f), P - FVector(0, 0, 200.f), ECC_Visibility, Q) && !H.bStartPenetrating && FMath::Abs(H.ImpactPoint.Z - (N->GetActorLocation().Z - 90.f)) < 40.f) { Spot = H.ImpactPoint + FVector(0, 0, 38.f); break; } }
                Chuck->ResetAtLocation(Spot); Chuck->SetActorRotation(FRotator(0, (N->GetActorLocation() - Spot).Rotation().Yaw, 0)); return;
            }
            Chuck->SetActorRotation(FRotator(0, (N->GetActorLocation() - Chuck->GetActorLocation()).Rotation().Yaw, 0));
            if (T > .35 && Chuck->GetTalkPrompt() == N) { R->M[0].Read(N->GetBody()); R->M[0].Look(N->GetBody(), true); Chuck->Interact(); R->bTalk = true; R->bShot = false; R->Widest = 0.f; R->From = Now; return; }
            if (T > 1.6) { R->From = Now; if (++R->Tries > 7) { Say(Key + TEXT("_NOT_REACHED"), false, 0.f, 0.f, nullptr); R->Done.Add(Key); } }
            return;
        }
        const float Jaw = N->GetJawOpen(); R->M[0].Look(N->GetBody(), Jaw < .15f); R->Widest = FMath::Max(R->Widest, Jaw);
        const bool bShoot = !R->bShot && Jaw > 4.f; R->bShot |= bShoot; const FVector Way = FVector(Chuck->GetActorLocation() - N->GetActorLocation()).GetSafeNormal2D(); Close(R->M[0].Lips, Way, bShoot ? Key : FString());
        if (T > .4 && (!N->IsSpeaking() || T > 8.))
        {
            FString Sp, Tx; Chuck->GetDialogue(Sp, Tx); Say(Key + TEXT("_") + N->DisplayName.Replace(TEXT(" "), TEXT("")), R->M[0].Most > .5f && T > .7, R->M[0].Most, R->Widest, &R->M[0]); UE_LOG(LogTemp, Display, TEXT("CHUCK_MOUTH_WORDS %s: %s"), *Sp, *Tx);
            R->Done.Add(Key); Chuck->Interact(); ++R->At; R->bTalk = false; R->From = Now; R->Tries = 0;
        }
    }, 1.f / 60.f, true);
}
