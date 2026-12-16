// The cabin's four Entities (Claude, 2026-12-15; docs/regions/CABIN.md "The Entities"), after the 2D game's Phase 12: "exactly
// four seated NPCs", one on each couch and one in each chair, "a readable seated humanoid silhouette formed from the same smooth,
// changing gray/tie-dye light language as the City Day 6 planar portal", out of step with each other, casting a little light, still
// and harmless. Each says its one line from the 2D game's cabin.json, unaltered (SourceAssets/Setting/Cabin/entity_lines.json);
// the lines' glyphs (Yi syllables, stacked combining marks) are drawn beforehand (Tools/make_cabin_entity_lines.py) and shown in the
// subtitle's place. Talking to one marks it heard (Spoken, a bit each); what hearing all four wakes waits for the user's plan.
#include "CabinSetting.h"
#include "CabinKit.h"
#include "ChuckCharacter.h"
#include "DockNPC.h"
#include "CabinEntityLines.h"
#include "Components/MeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    // The plan's seats (CabinRoom.cpp): Hips over the seat, the seat's top over the floor, the way they face (the cabin's degrees,
    // 0 toward +X), the body, and the 2D game's line for that seat.
    // (2026-12-15, the user: "Entities should all read as male") four men's bodies.
    struct FEntitySeat { FVector2D Hips; float Top, Faces; EDockHuman Body; const TCHAR* Line; };
    const FEntitySeat EntitySeats[] = {
        {FVector2D(170.f, 312.f), 43.f, 90.f, EDockHuman::Worker, TEXT("cabin_entity_big_couch")},          // the long couch under the left window
        {FVector2D(470.f, 314.f), 47.f, 90.f, EDockHuman::HomelessMan, TEXT("cabin_entity_couch")},         // the futon
        {FVector2D(53.f, 455.f), 43.f, -5.f, EDockHuman::BusinessmanAsian, TEXT("cabin_entity_chair_north")},  // the rear mustard chair
        {FVector2D(54.f, 372.f), 43.f, 8.f, EDockHuman::Businessman, TEXT("cabin_entity_chair_south")},     // the front one
    };
    FLinearColor EntityHue(float T, int32 I) { return FLinearColor(360.f * FMath::Frac(T * .021f + I * .27f), .55f, 1.f).HSVToLinearRGB(); }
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
        const FVector Feet = CabinWorld(FVector(S.Hips.X, S.Hips.Y, 0.f)), Ahead = CabinWorld(FVector(S.Hips.X + FMath::Cos(FMath::DegreesToRadians(S.Faces)) * 300.f, S.Hips.Y + FMath::Sin(FMath::DegreesToRadians(S.Faces)) * 300.f, 120.f));
        const float Yaw = 90.f - S.Faces;   // (the cabin's frame is mirrored into the world's: Place, CabinWorld)
        ADockNPC* N = ADockNPC::SpawnHuman(World, S.Body, Feet, Yaw); if (!N) { ++Missing; continue; }
        N->SetActorLocation(Feet + FVector(0, 0, 90.f), false, nullptr, ETeleportType::TeleportPhysics);   // (DockNPC.cpp's HalfHeight)
        N->DisplayName = TEXT("Entity"); N->Tags.Add(TEXT("CabinEntity"));
        N->Lines = {FString(CabinEntityLines::Lines[I])};   // (the 2D game's, byte for byte: CabinEntityLines.h)
        N->EntityLineImage = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Art/Cabin/T_CabinEntityLine%d.T_CabinEntityLine%d"), I, I)); if (!N->EntityLineImage) ++Missing;
        N->SitOnCabinSeat(CabinGrow::Grow(FVector(S.Hips.X, S.Hips.Y, S.Top)).Z, Ahead);   // (the seat as tall as the room has grown)
        UMaterialInstanceDynamic* Mid = Light ? UMaterialInstanceDynamic::Create(Light, this) : nullptr; if (Mid) Mid->SetScalarParameterValue(TEXT("Phase"), I * .27f);
        Entities.Add(N); EntityGlow.Add(Mid);
        EntityLights.Add(Lamp(FVector(S.Hips.X, S.Hips.Y, 105.f), EntityHue(0.f, I), .7f, 240.f, false, 30.f));
    }
    EntityDressed = World->GetTimeSeconds() + 4.f;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_ENTITIES n=%d material=%d"), Entities.Num(), Light != nullptr);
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
    for (int32 I = 0; I < EntityLights.Num(); ++I) if (EntityLights[I]) EntityLights[I]->SetLightColor(EntityHue(T, I));
    const auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (const ADockNPC* Talk = Chuck ? Chuck->GetTalkingTo() : nullptr)
        for (int32 I = 0; I < Entities.Num(); ++I)
            if (Entities[I] == Talk && !(Spoken & (1 << I))) { Spoken |= 1 << I; UE_LOG(LogTemp, Display, TEXT("CHUCK_CABIN_ENTITY_HEARD %d spoken=%d"), I, Spoken); }
}
