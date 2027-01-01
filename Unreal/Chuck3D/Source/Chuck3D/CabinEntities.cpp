// The cabin's four Entities (Claude, 2026-12-15; docs/regions/CABIN.md "The Entities"), after the 2D game's Phase 12: "exactly
// four seated NPCs", one on each couch and one in each chair, "a readable seated humanoid silhouette formed from the same smooth,
// changing gray/tie-dye light language as the City Day 6 planar portal", out of step with each other, casting a little light, still
// and harmless. Each says its one line from the 2D game's cabin.json, unaltered (SourceAssets/Setting/Cabin/entity_lines.json);
// the lines' glyphs (Yi syllables, stacked combining marks) are drawn beforehand (Tools/make_cabin_entity_lines.py) and shown in the
// subtitle's place. Talking to one marks it heard (Spoken, a bit each); hearing all four arms the activation (CabinAwakening.cpp).
//
// (2026-12-16, the user, with four photographs) each vaguely like one of four real people, in the same light (no hair or beard
// colours): the man with the dark beard and glasses on the couch by the television (the futon), his legs natural over its edge; the
// bald man in glasses and the plaid shirt in the chair nearest the fire; the man in the cap on the fire's couch; the man with the long
// beard and his hood up in the chair nearest the couch, a little thinner than in his picture. Their likeness is only their shapes:
// glasses, beards, a cap, a hood, the build. Through the activation they nod to the track, talk among themselves, react to visions.
#include "CabinSetting.h"
#include "CabinAwakening.h"
#include "CabinAwakenedBeat.h"
#include "CabinMusicBeat.h"
#include "CabinKit.h"
#include "ChuckCharacter.h"
#include "DockGameMode.h"
#include "DockNPC.h"
#include "CabinEntityLines.h"
#include "FeyMesh.h"
#include "Components/MeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
    // The look of each: what is built on his head, his build.
    enum class EEntityLook : uint8 { Cap, DarkBeard, Bald, Hood };
    // The plan's seats (CabinRoom.cpp): Hips over the seat, the seat's top over the floor, the way they face (the cabin's degrees,
    // 0 toward +X), the body, the 2D game's line for that seat; where the seat's front edge is ahead of Hips (2026-12-31, all
    // four: he is moved so that his shins hang clear of it), how far he sits back (deg), his look, his build (1 as the body is).
    // (2026-12-15, the user: "Entities should all read as male") four men's bodies.
    struct FEntitySeat { FVector2D Hips; float Top, Faces; EDockHuman Body; const TCHAR* Line; float Front, Recline; EEntityLook Look; float Build; };
    const FEntitySeat EntitySeats[] = {
        {FVector2D(170.f, 312.f), 43.f, 90.f, EDockHuman::Worker, TEXT("cabin_entity_big_couch"), 36.f, 28.f, EEntityLook::Cap, 1.f},             // the long couch by the fire
        {FVector2D(470.f, 314.f), 47.f, 90.f, EDockHuman::Businessman, TEXT("cabin_entity_couch"), 48.f, 28.f, EEntityLook::DarkBeard, 1.f},       // the futon, by the television
        {FVector2D(53.f, 455.f), 45.5f, -5.f, EDockHuman::BusinessmanAsian, TEXT("cabin_entity_chair_north"), 34.5f, 10.f, EEntityLook::Bald, 1.f},    // the rear mustard chair, nearest the fire
        {FVector2D(54.f, 372.f), 45.f, 8.f, EDockHuman::HomelessMan, TEXT("cabin_entity_chair_south"), 33.5f, 10.f, EEntityLook::Hood, 1.07f},        // the front one, nearest the couch
    };
    FLinearColor EntityHue(float T, int32 I) { return FLinearColor(360.f * FMath::Frac(T * .021f + I * .27f), .55f, 1.f).HSVToLinearRGB(); }

    // What each does through the activation, by the song's clock: talking to another (1), a vision (2), his head in his hands (3),
    // listening to another, turned to him (4). Toward: whom (-1 nobody). Between, they nod.
    struct FEntityBeat { float From, To; uint8 Kind; int8 Toward; };
    const FEntityBeat EntityBeats[4][4] = {
        {{24.f, 30.f, 4, 3}, {32.f, 39.f, 1, 1}, {41.f, 47.f, 3, -1}, {50.f, 55.5f, 2, -1}},   // the cap
        {{24.f, 29.5f, 2, -1}, {32.f, 39.f, 4, 0}, {43.f, 49.f, 1, 0}, {51.f, 55.5f, 3, -1}},  // the dark beard
        {{26.f, 33.f, 1, 3}, {36.f, 41.f, 2, -1}, {44.f, 50.f, 4, 3}, {52.f, 55.5f, 3, -1}},   // the bald man
        {{24.f, 30.f, 1, 0}, {30.5f, 34.f, 4, 2}, {37.f, 42.f, 3, -1}, {44.f, 50.f, 1, 2}},    // the hood
    };
    float Ramp(float From, float To, float T, float Over) { return FMath::SmoothStep(From, From + Over, T) * (1.f - FMath::SmoothStep(To - Over, To, T)); }

    // ---- what is built on their heads, in a frame at the head's pivot: X ahead, Y to his right, Z up (as the actor faces) ----
    const FColor Lit(200, 200, 200, 255);
    void Ring(FMapSurf& S, const FVector& C, float R, float Tube)
    {
        constexpr int32 N = 18;
        for (int32 I = 0; I < N; ++I)
        {
            const float A = UE_TWO_PI * I / N, B = UE_TWO_PI * (I + 1) / N;
            CabinKit::Rod(S, C + FVector(0.f, FMath::Cos(A) * R, FMath::Sin(A) * R * .82f), C + FVector(0.f, FMath::Cos(B) * R, FMath::Sin(B) * R * .82f), Tube, Tube, Lit, 6);
        }
    }
    // an ellipsoid with its front (a face's opening) and its bottom left open: a hood
    void Hood(FMapSurf& S, const FVector& C, const FVector& H)
    {
        constexpr int32 Nu = 32, Nv = 18; const int32 Base = S.V.Num();
        for (int32 I = 0; I <= Nv; ++I)
            for (int32 J = 0; J <= Nu; ++J)
            {
                const float Th = PI * (float(I) / Nv - .5f), Ph = UE_TWO_PI * J / Nu; const FVector D(FMath::Cos(Th) * FMath::Cos(Ph), FMath::Cos(Th) * FMath::Sin(Ph), FMath::Sin(Th));
                S.Vert(C + D * H, FVector(D.X / H.X, D.Y / H.Y, D.Z / H.Z).GetSafeNormal(), FVector2D(float(J) / Nu, float(I) / Nv), Lit);
            }
        for (int32 I = 0; I < Nv; ++I) for (int32 J = 0; J < Nu; ++J)
        {
            const int32 A = Base + I * (Nu + 1) + J, B = A + 1, Cc = A + Nu + 1, Dd = Cc + 1;
            const FVector D = ((S.V[A] + S.V[Dd]) * .5f - C) / H;
            if ((D.X > .3f && D.Z > -.8f) || D.Z < -.78f) continue;   // the opening round his face; the neck
            const FVector Nm = S.N[A] + S.N[B] + S.N[Cc] + S.N[Dd];
            S.TriFacing(A, B, Dd, Nm); S.TriFacing(A, Dd, Cc, Nm);
        }
    }
    void BuildLook(FMapSurf& S, EEntityLook Look, const FVector& EyeL, const FVector& EyeR)
    {
        using CabinKit::Puff; using CabinKit::Rod;
        const FVector E = (EyeL + EyeR) * .5f; const float K = FMath::Clamp(static_cast<float>(FVector::Dist(EyeL, EyeR)) / 6.3f, .8f, 1.25f);
        const FQuat None = FQuat::Identity;
        auto Glasses = [&](float R)
        {
            FVector Rim[2];
            for (int32 Side = 0; Side < 2; ++Side) { const FVector Lid = Side ? EyeR : EyeL; Rim[Side] = Lid + FVector(1.6f * K, 0.f, -.7f * K); Ring(S, Rim[Side], R * K, .34f * K); }
            const float Sgn = FMath::Sign(static_cast<float>(Rim[1].Y - Rim[0].Y));   // (+Y his right)
            Rod(S, Rim[0] + FVector(0.f, Sgn * R * K, .4f * K), Rim[1] - FVector(0.f, Sgn * R * K, -.4f * K), .3f * K, .3f * K, Lit, 6);   // the bridge
            for (int32 Side = 0; Side < 2; ++Side)
            {
                const float Out = Side ? Sgn : -Sgn; const FVector Hinge = Rim[Side] + FVector(0.f, Out * R * K, .5f * K);
                Rod(S, Hinge, Hinge + FVector(-9.5f * K, Out * 1.4f * K, .2f * K), .3f * K, .3f * K, Lit, 6);   // a temple, back to his ear
            }
        };
        switch (Look)
        {
        case EEntityLook::Cap:   // a cap, its brim ahead; a stud in his right ear (2026-12-17, the user: no beard)
            Puff(S, E + FVector(-3.4f, 0.f, 6.2f) * K, FVector(10.6f, 9.4f, 5.4f) * K, Lit, 2.1f, None, 28, 14);
            Puff(S, E + FVector(7.8f, 0.f, 4.6f) * K, FVector(6.6f, 7.6f, .55f) * K, Lit, 3.f, FQuat(FVector::YAxisVector, FMath::DegreesToRadians(10.f)), 24, 6);
            Puff(S, E + FVector(-7.4f, 7.4f, -3.6f) * K, FVector(.6f, .6f, .6f) * K, Lit, 2.f, None, 10, 6);
            break;
        case EEntityLook::DarkBeard:   // short hair, glasses (2026-12-17, the user: his beard taken off)
            Puff(S, E + FVector(-3.6f, 0.f, 5.6f) * K, FVector(10.3f, 9.1f, 5.8f) * K, Lit, 2.2f, None, 28, 14);
            Glasses(2.4f);
            break;
        case EEntityLook::Bald:   // only his glasses
            Glasses(2.2f);
            break;
        case EEntityLook::Hood:   // his hood up, a long full beard down his chest, the hood's two strings
            Hood(S, E + FVector(-3.8f, 0.f, 1.4f) * K, FVector(12.6f, 11.4f, 15.2f) * K);
            Puff(S, E + FVector(1.2f, 0.f, -15.5f) * K, FVector(5.8f, 7.6f, 12.f) * K, Lit, 2.2f, FQuat(FVector::YAxisVector, FMath::DegreesToRadians(-10.f)), 24, 16);
            for (const float Sd : {-1.f, 1.f}) Rod(S, E + FVector(4.f, Sd * 3.6f, -14.f) * K, E + FVector(7.f, Sd * 3.f, -34.f) * K, .35f * K, .35f * K, Lit, 6);
            break;
        }
    }
}

void ACabinSetting::SpawnEntities()
{
    if (Entities.Num()) return;
    UWorld* World = GetWorld();
    static_assert(UE_ARRAY_COUNT(CabinEntityLines::Lines) == UE_ARRAY_COUNT(EntitySeats), "a line for each seat");
    UMaterialInterface* Light = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Cabin/M_CabinEntity.M_CabinEntity")); if (!Light) ++Missing;
    for (int32 I = 0; I < UE_ARRAY_COUNT(EntitySeats); ++I)
    {
        const FEntitySeat& S = EntitySeats[I];
        const float Yaw = 90.f - S.Faces;   // (the cabin's frame is mirrored into the world's: Place, CabinWorld)
        ADockNPC* N = ADockNPC::SpawnHuman(World, S.Body, CabinWorld(FVector(S.Hips.X, S.Hips.Y, 0.f)), Yaw); if (!N) { ++Missing; continue; }
        if (S.Build != 1.f) if (UPoseableMeshComponent* B = N->GetBody()) B->SetRelativeScale3D(B->GetRelativeScale3D() * FVector(S.Build, S.Build, 1.f));
        // on a couch, sat back so that his knees come just past its front edge and his shins hang clear of it (the user: the futon's
        // man's legs "sit naturally on couch")
        const FVector2D Hips = S.Hips;
        const FVector Feet = CabinWorld(FVector(Hips.X, Hips.Y, 0.f)), Ahead = CabinWorld(FVector(Hips.X + FMath::Cos(FMath::DegreesToRadians(S.Faces)) * 300.f, Hips.Y + FMath::Sin(FMath::DegreesToRadians(S.Faces)) * 300.f, 120.f));
        N->SetActorLocation(Feet + FVector(0, 0, 90.f), false, nullptr, ETeleportType::TeleportPhysics);   // (DockNPC.cpp's HalfHeight)
        N->DisplayName = TEXT("Entity"); N->Tags.Add(TEXT("CabinEntity"));
        N->SetupVoice(*FString::Printf(TEXT("CabinEntity%d"), I + 1));   // (2026-12-31, the user's recordings; the words shown stay as they were)
        N->Lines = {FString(CabinEntityLines::Lines[I])};   // (the 2D game's, byte for byte: CabinEntityLines.h)
        N->EntityLineImage = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Art/Cabin/T_CabinEntityLine%d.T_CabinEntityLine%d"), I, I)); if (!N->EntityLineImage) ++Missing;
        N->SitOnCabinSeat(CabinGrow::Grow(FVector(Hips.X, Hips.Y, S.Top)).Z, Ahead);   // (the seat as tall as the room has grown)
        // (2026-12-17, the user: "have the entities legs naturally on the couches") the couches grew with the room, deeper than a thigh:
        // on one he sits back into the backrest, knees at its edge, rather than perched upright on its front
        N->SeatRecline = S.Recline; N->HoldWide = S.Look == EEntityLook::Hood ? 16.8f : S.Look == EEntityLook::Cap ? 13.f : S.Look == EEntityLook::Bald ? 12.6f : 14.6f;
        // (2026-12-31, the user: "legs are still intersecting with seats some") the old rule reckoned in the plan before the room
        // grew, so his knees stopped short of the edge and his shins stood in the seat. Now from the grown seat and his own legs: his
        // knee's joint ShinClear past the front edge, and the hips wherever that puts them
        {
            constexpr float ShinClear = 9.f; const float Ang = FMath::DegreesToRadians(S.Faces); const FVector Edge = CabinWorld(FVector(S.Hips.X + FMath::Cos(Ang) * S.Front, S.Hips.Y + FMath::Sin(Ang) * S.Front, 0.f)), F = N->GetActorForwardVector();
            const float Move = static_cast<float>((Edge - N->GetActorLocation()) | F) + ShinClear - N->GetSeatKnee(); N->SetActorLocation(N->GetActorLocation() + F * Move, false, nullptr, ETeleportType::TeleportPhysics);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_ENTITY_SEAT %d moved=%.1f knee=%.1f"), I, Move, N->GetSeatKnee());
        }
        UMaterialInstanceDynamic* Mid = Light ? UMaterialInstanceDynamic::Create(Light, this) : nullptr; if (Mid) Mid->SetScalarParameterValue(TEXT("Phase"), I * .27f);
        Entities.Add(N); EntityGlow.Add(Mid);
        EntityLights.Add(Lamp(FVector(Hips.X, Hips.Y, 105.f), EntityHue(0.f, I), .7f, 240.f, false, 30.f));
        UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_ENTITY %d look=%d hips=(%.0f,%.0f) thigh=%.1f"), I, int32(S.Look), Hips.X, Hips.Y, N->GetThighLength());
    }
    EntityDressed = World->GetTimeSeconds() + 4.f;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_ENTITIES n=%d material=%d"), Entities.Num(), Light != nullptr);
}

// Their likenesses, built once they have sat down: a mesh on each head, carried by it.
void ACabinSetting::DressEntities()
{
    bEntityKit = true; int32 Built = 0;
    for (int32 I = 0; I < Entities.Num() && I < UE_ARRAY_COUNT(EntitySeats); ++I)
    {
        ADockNPC* N = Entities[I]; UPoseableMeshComponent* Body = N ? N->GetBody() : nullptr; if (!Body) continue;
        const FTransform Frame(N->GetActorRotation(), Body->GetBoneLocation(TEXT("head")));
        const FVector EyeL = Frame.InverseTransformPosition(Body->GetBoneLocation(TEXT("lid_upper_l"))), EyeR = Frame.InverseTransformPosition(Body->GetBoneLocation(TEXT("lid_upper_r")));
        if (EyeL.IsNearlyZero() || EyeR.IsNearlyZero()) { UE_LOG(LogTemp, Warning, TEXT("CHUCK_CABIN_ENTITY_LOOK %d no_eyes"), I); continue; }
        FMapSurf S; BuildLook(S, EntitySeats[I].Look, EyeL, EyeR); if (!S.V.Num()) continue;
        auto* M = NewObject<UProceduralMeshComponent>(N); M->RegisterComponent(); M->SetWorldTransform(Frame);
        M->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false);
        if (EntityGlow.IsValidIndex(I) && EntityGlow[I]) M->SetMaterial(0, EntityGlow[I]);
        M->AttachToComponent(Body, FAttachmentTransformRules::KeepWorldTransform, TEXT("head"));
        ++Built;
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_ENTITY_LOOKS built=%d"), Built);
}

void ACabinSetting::ShowEntities(bool bShow)
{
    if (bEntitiesShown == bShow) return;
    bEntitiesShown = bShow;
    for (ADockNPC* N : Entities) if (N) N->SetActorHiddenInGame(!bShow);
    for (UPointLightComponent* L : EntityLights) if (L) L->SetVisibility(bShow);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_ENTITIES_SHOWN %d"), bShow);
}

void ACabinSetting::TickEntities(float T)
{
    if (!Entities.Num()) return;
    // dressed in their light: every mesh on them (the body, the face's parts), the hair hidden; again for the first seconds, for
    // whatever an NPC adds to itself once it is going
    if (T < EntityDressed)
        for (int32 I = 0; I < Entities.Num(); ++I)
        {
            ADockNPC* N = Entities[I]; if (!N || !EntityGlow.IsValidIndex(I) || !EntityGlow[I]) continue;
            TInlineComponentArray<UActorComponent*> Parts(N);
            for (UActorComponent* P : Parts)
            {
                if (P->GetClass()->GetName().Contains(TEXT("Groom"))) { if (auto* G = Cast<USceneComponent>(P)) G->SetVisibility(false); continue; }
                if (auto* M = Cast<UMeshComponent>(P)) { for (int32 K = 0; K < M->GetNumMaterials(); ++K) if (M->GetMaterial(K) != EntityGlow[I]) M->SetMaterial(K, EntityGlow[I]); M->SetCastShadow(false); }
            }
        }
    else if (!bEntityKit) DressEntities();
    for (int32 I = 0; I < EntityLights.Num(); ++I) if (EntityLights[I]) EntityLights[I]->SetLightColor(EntityHue(T, I));
    const auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (const ADockNPC* Talk = Chuck ? Chuck->GetTalkingTo() : nullptr)
        for (int32 I = 0; I < Entities.Num(); ++I)
            if (Entities[I] == Talk && !(Spoken & (1 << I))) { Spoken |= 1 << I; UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_ENTITY_HEARD %d spoken=%d"), I, Spoken); }

    // (2026-12-16, the user) through the activation: nodding to the track from its first beats, then one by one talking, seeing
    // things, holding their heads; once the cabin is whole again they nod on to its own track under the light show
    const ACabinAwakening* A = ACabinAwakening::Get(GetWorld());
    const bool bRunning = A && A->GetState() == ACabinAwakening::EState::Running, bDone = A && A->GetState() == ACabinAwakening::EState::Done;
    const float S = bRunning ? A->GetSongTime() : 0.f; const float Music = bDone ? ADockGameMode::CabinMusicNow() : -1.f;
    // (2026-12-19) once whole, the awakened track plays on alone (no more SW_Cabin over it): they nod to its beat
    const float After = bDone && Music < 0.f && A->IsSongPlaying() ? A->GetAfterSongTime() : -1.f;
    for (int32 I = 0; I < Entities.Num() && I < 4; ++I)
    {
        ADockNPC* N = Entities[I]; if (!N) continue;
        ADockNPC::FEntityAct E;
        if (bRunning || bDone)
        {
            float Talk = 0.f, See = 0.f, Hold = 0.f, Listen = 0.f; int32 Toward = -1;
            if (bRunning)
                for (const FEntityBeat& B : EntityBeats[I])
                {
                    const float W = Ramp(B.From, B.To, S, B.Kind == 3 ? 1.7f : 1.2f);   // (slower down into his hands)
                    if (W <= 0.f) continue;
                    if (B.Kind == 1) Talk = W; else if (B.Kind == 2) See = W; else if (B.Kind == 3) Hold = W; else Listen = W;
                    if (B.Toward >= 0 && (B.Kind == 1 || B.Kind == 4)) Toward = B.Toward;
                }
            // the nod: on the beat (the bald man and the hood every other beat, the slower nodders), deepest on the track's own beat
            const bool bHalf = I >= 2;
            float Beat = 0.f, Groove = 0.f;
            if (bRunning)
            {
                const float P = CabinAwakenedBeat::BeatPeriod * (bHalf ? 2.f : 1.f);
                Beat = .5f + .5f * FMath::Cos(UE_TWO_PI * (S - CabinAwakenedBeat::BeatPhase) / P); Groove = FMath::SmoothStep(7.f, 14.f, S) * (S >= 118.f && S < 130.f ? .3f : 1.f);
            }
            else if (After >= 0.f)
            {
                const float P = CabinAwakenedBeat::BeatPeriod * (bHalf ? 2.f : 1.f);
                Beat = .5f + .5f * FMath::Cos(UE_TWO_PI * (After - CabinAwakenedBeat::BeatPhase) / P); Groove = .8f;
            }
            else if (Music >= 0.f)
            {
                const float P = CabinMusicBeat::BeatPeriod * (bHalf ? 2.f : 1.f);
                Beat = .5f + .5f * FMath::Cos(UE_TWO_PI * (Music - CabinMusicBeat::BeatPhase) / P); Groove = FMath::SmoothStep(0.f, 3.f, Music) * .8f;
            }
            E.Nod = (bHalf ? 10.f : 8.f) * Groove * Beat * (1.f - .7f * Talk - .85f * See - .8f * Hold - .35f * Listen);
            E.Talk = Talk; E.TalkSide = I % 2; E.TalkPhase = S * 2.4f + I * 1.3f; E.Vision = See; E.Despair = Hold;
            if (Toward >= 0 && Entities.IsValidIndex(Toward) && Entities[Toward])
            {
                const FVector L = N->GetActorTransform().InverseTransformVectorNoScale(Entities[Toward]->GetActorLocation() - N->GetActorLocation());
                E.Turn = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(L.Y), static_cast<float>(L.X))), -70.f, 70.f) * FMath::Max(Talk, Listen);
                E.Lean = .6f * FMath::Max(Talk, Listen);
            }
            if (bDone) E.Turn = 10.f * FMath::Sin(T * .11f + I * 1.9f);   // (an easy look about, the show on the walls)
        }
        if (!bHoldActs) N->EntityAct = E;
    }
}
