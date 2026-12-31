#include "FeyTowerLife.h"
#include "FeyTower.h"
#include "FeyTowerInside.h"
#include "FeyMesh.h"
#include "FeyMap.h"
#include "FeywildSetting.h"
#include "ChuckClimbable.h"
#include "ChuckCharacter.h"
#include "CigarettePickup.h"
#include "FeyZephyros.h"
#include "FeyGriffon.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    constexpr float RibbonTop = FeyTower::AerieFloor + 1500.f;   // the wind rises on into the hat's cone
    FColor Kc(int32 Kind, float R, float G, float B) { return FColor(uint8(FMath::Clamp(R, 0.f, 1.f) * 255), uint8(FMath::Clamp(G, 0.f, 1.f) * 255), uint8(FMath::Clamp(B, 0.f, 1.f) * 255), uint8(Kind * 25 + 12)); }
    float Smooth(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }

    UProceduralMeshComponent* MakeMesh(AActor* Owner, USceneComponent* Parent, const TCHAR* Name, FMapSurf& S, UMaterialInterface* M)
    {
        auto* Mesh = NewObject<UProceduralMeshComponent>(Owner, FName(Name)); Mesh->SetupAttachment(Parent);
        Mesh->bUseAsyncCooking = false; Mesh->RegisterComponent();
        Mesh->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false);
        Mesh->SetMaterial(0, M); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mesh->SetCastShadow(false);
        return Mesh;
    }

    // Bands of wind wound round the axis from the hall's floor up into the hat: each a strip along a helix, its width upright.
    void Helices(FMapSurf& S, int32 Count, float R0, float R1, float Pitch0, float Pitch1, float W0, float W1, float Alpha, int32 Seed)
    {
        FRandomStream Rs(Seed);
        for (int32 B = 0; B < Count; ++B)
        {
            const float R = FMath::Lerp(R0, R1, Rs.FRand()), Pitch = FMath::Lerp(Pitch0, Pitch1, Rs.FRand()), W = FMath::Lerp(W0, W1, Rs.FRand());
            const float Phase = 2 * PI * B / Count + Rs.FRandRange(-.3f, .3f), Z0 = Rs.FRandRange(-60.f, 120.f), Z1 = RibbonTop - Rs.FRandRange(0.f, 500.f);
            const float Strength = Alpha * Rs.FRandRange(.55f, 1.f);
            const FColor Tint(uint8(Rs.FRandRange(150.f, 200.f)), uint8(Rs.FRandRange(195.f, 230.f)), 255, 0);
            int32 Prev0 = -1, Prev1 = -1; float Arc = 0.f; FVector PrevP = FVector::ZeroVector;
            for (float Z = Z0; Z <= Z1; Z += 30.f)
            {
                const float A = Phase + 2 * PI * Z / Pitch;
                const float Wobble = 1.f + .12f * FMath::Sin(Z * .0021f + B);
                const FVector P(R * Wobble * FMath::Cos(A), R * Wobble * FMath::Sin(A), Z);
                if (Prev0 >= 0) Arc += static_cast<float>(FVector::Dist(P, PrevP)); PrevP = P;
                const FVector Nn(FMath::Cos(A), FMath::Sin(A), 0.f);
                // Fading in off the floor and out at its ends, and breathing along its length.
                const float Fade = Smooth(Z0, Z0 + 300.f, Z) * Smooth(Z1, Z1 - 600.f, Z) * (.6f + .4f * FMath::Sin(Z * .0013f + B * 2.1f));
                FColor Col = Tint; Col.A = uint8(FMath::Clamp(Strength * Fade, 0.f, 1.f) * 255);
                const int32 V0 = S.Vert(P - FVector(0, 0, W * .5f), Nn, FVector2D(Arc / 600.f, 0.f), Col);
                const int32 V1 = S.Vert(P + FVector(0, 0, W * .5f), Nn, FVector2D(Arc / 600.f, 1.f), Col);
                if (Prev0 >= 0) S.Quad(Prev0, Prev1, V1, V0);
                Prev0 = V0; Prev1 = V1;
            }
        }
    }

    void Ring(FMapSurf& S, float R, float Thick, const FColor& Col)
    {
        constexpr int32 Segs = 48, Sides = 8;
        TArray<int32> Idx;
        for (int32 I = 0; I <= Segs; ++I)
            for (int32 J = 0; J <= Sides; ++J)
            {
                const float A = 2 * PI * I / Segs, B = 2 * PI * J / Sides;
                const FVector Out(FMath::Cos(A), FMath::Sin(A), 0.f);
                const FVector Nn = Out * FMath::Cos(B) + FVector(0, 0, FMath::Sin(B));
                Idx.Add(S.Vert(Out * R + Nn * Thick, Nn, FVector2D(I / float(Segs), J / float(Sides)), Col));
            }
        for (int32 I = 0; I < Segs; ++I)
            for (int32 J = 0; J < Sides; ++J)
            {
                const int32 A = Idx[I * (Sides + 1) + J], B = Idx[(I + 1) * (Sides + 1) + J], C = Idx[(I + 1) * (Sides + 1) + J + 1], D = Idx[I * (Sides + 1) + J + 1];
                S.Quad(A, D, C, B);
            }
    }

    // A loose feather, 30-55 cm (a griffon's, from the Aerie): a curved vane either side of its quill.
    void Feather(FMapSurf& S, float L, const FColor& Col, const FColor& Quill)
    {
        constexpr int32 Steps = 8;
        TArray<int32> Mid, Left, Right;
        for (int32 I = 0; I <= Steps; ++I)
        {
            const float T = I / float(Steps), X = (T - .5f) * L, Bend = 6.f * FMath::Sin(T * PI);
            const float W = (T < .15f ? T / .15f * .5f : 1.f) * FMath::Sin(FMath::Min(T, .97f) * PI * .5f + .2f) * L * .11f * (1.f - .7f * T * T);
            const FVector Q(X, 0.f, Bend);
            Mid.Add(S.Vert(Q, FVector::UpVector, FVector2D(T, .5f), Quill));
            Left.Add(S.Vert(Q + FVector(-W * .25f, W, -W * .15f), FVector::UpVector, FVector2D(T, 0.f), Col));
            Right.Add(S.Vert(Q + FVector(-W * .25f, -W * .8f, -W * .12f), FVector::UpVector, FVector2D(T, 1.f), Col));
        }
        for (int32 I = 0; I < Steps; ++I) { S.Quad(Mid[I], Mid[I + 1], Left[I + 1], Left[I]); S.Quad(Mid[I], Right[I], Right[I + 1], Mid[I + 1]); }
    }
}

AFeyTowerLife::AFeyTowerLife()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Quad(TEXT("/Engine/BasicShapes/Plane.Plane"));
    Motes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Motes"));
    Motes->SetupAttachment(RootComponent); Motes->SetStaticMesh(Quad.Object); Motes->NumCustomDataFloats = 2;
    Motes->SetCollisionEnabled(ECollisionEnabled::NoCollision); Motes->SetCastShadow(false);
    Motes->SetAbsolute(true, true, true);
}

void AFeyTowerLife::Build()
{
    const FeyTowerInside::FLayout& L = FeyTowerInside::Layout();
    const FVector H = L.Hub;   // the actor stands here: everything below is relative to it
    UMaterialInterface* VortexMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/Tower/M_FeyVortex.M_FeyVortex"));
    UMaterialInterface* InMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/Tower/M_FeyTowerIn.M_FeyTowerIn"));
    if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyMote.M_FeyMote"))) Motes->SetMaterial(0, M);

    // The column he rides.
    Top = FeyTower::AerieFloor;
    FChuckWindColumn Column;
    Column.Base = GetActorLocation(); Column.Radius = ColumnR;
    Column.BottomZ = Column.Base.Z + 32.5f + 45.f;              // (his centre: his soles 45 cm over the hall's floor)
    Column.TopZ = Column.Base.Z + FeyTower::AerieFloor + 32.5f + 120.f;   // (his soles 1.2 m over the Aerie's)
    SetChuckWindColumn(&Column);

    // The wind: two layers of bands, the inner quick, the outer wide and slow.
    if (VortexMat)
    {
        FMapSurf A, B;
        Helices(A, 9, 110.f, 250.f, 900.f, 1500.f, 70.f, 190.f, .85f, 7);
        Helices(B, 6, 230.f, 285.f, 1800.f, 2600.f, 160.f, 340.f, .55f, 11);
        RibbonMid = UMaterialInstanceDynamic::Create(VortexMat, this);
        RibbonMid->SetScalarParameterValue(TEXT("Strength"), 1.3f); RibbonMid->SetScalarParameterValue(TEXT("Flow"), 1.f);
        Ribbons = MakeMesh(this, RootComponent, TEXT("VortexRibbons"), A, RibbonMid);
        RibbonsSlow = MakeMesh(this, RootComponent, TEXT("VortexRibbonsSlow"), B, RibbonMid);
        Ribbons->SetTranslucentSortPriority(2); RibbonsSlow->SetTranslucentSortPriority(1);
    }
    // The navigation orb, and two gold rings turning round it.
    if (InMat)
    {
        FMapSurf S;
        const float R = L.OrbR;
        TArray<FVector2D> Profile; for (int32 I = 0; I <= 12; ++I) { const float A = PI * I / 12.f; Profile.Add(FVector2D(R * FMath::Sin(A), R - R * FMath::Cos(A))); }
        S.LatheSmooth(FVector(0, 0, -R), Profile, 32, Kc(6, .5f, .38f, 1.f), 2);
        Orb = MakeMesh(this, RootComponent, TEXT("Orb"), S, InMat);
        Orb->SetRelativeLocation(L.Orb - H);
        for (int32 I = 0; I < 3; ++I)
        {
            FMapSurf Rs; Ring(Rs, R + 40.f + 26.f * I, 4.5f - I, Kc(5, .95f, .72f, .3f));
            UProceduralMeshComponent* M = MakeMesh(this, RootComponent, *FString::Printf(TEXT("OrbRing%d"), I), Rs, InMat);
            M->SetRelativeLocation(L.Orb - H);
            OrbRings.Add(M);
        }
        // Feathers in the wind.
        FRandomStream Fr(31);
        for (int32 I = 0; I < 9; ++I)
        {
            FMapSurf Fs; const bool bBrown = I % 3 == 0;
            Feather(Fs, Fr.FRandRange(30.f, 55.f), bBrown ? Kc(9, .55f, .38f, .22f) : Kc(9, .92f, .9f, .85f), Kc(9, .85f, .8f, .65f));
            UProceduralMeshComponent* M = MakeMesh(this, RootComponent, *FString::Printf(TEXT("WindFeather%d"), I), Fs, InMat);
            Feathers.Add(M);
            FFeather F; F.A = Fr.FRandRange(0.f, 2 * PI); F.R = Fr.FRandRange(60.f, 250.f); F.Z = Fr.FRandRange(0.f, RibbonTop); F.Vz = Fr.FRandRange(140.f, 260.f);
            F.Spin = Fr.FRandRange(-1.f, 1.f); F.Phase = Fr.FRandRange(0.f, 6.f);
            FeatherState.Add(F);
        }
    }
    // Lights. The hall's six spheres (cool), the orb (violet), lanterns and candles (warm, flickering), the stained glass, and a
    // soft fill on each floor so its far walls read (none casts shadows: the tower's stone shades itself by its own walls).
    auto Light = [&](const FVector& Local, const FLinearColor& Col, float Cd, float Radius, bool bFlicker)
    {
        auto* P = NewObject<UPointLightComponent>(this); P->SetupAttachment(RootComponent); P->SetRelativeLocation(Local - H);
        P->SetLightColor(Col); P->SetIntensityUnits(ELightUnits::Candelas); P->SetIntensity(Cd); P->SetAttenuationRadius(Radius);
        P->SetCastShadows(false); P->SetSourceRadius(20.f); P->RegisterComponent();
        Lights.Add(P);
        if (bFlicker) { Flicker.Add(P); FlickerBase.Add(Cd); }
    };
    for (const FVector& C : L.Crystals) Light(C, FLinearColor(.45f, .75f, 1.f), 260.f, 1900.f, false);
    Light(L.Orb, FLinearColor(.65f, .45f, 1.f), 160.f, 1300.f, false);
    for (const FVector& C : L.HallLamps) Light(C, FLinearColor(1.f, .66f, .35f), 60.f, 900.f, true);
    // (2026-12-07) The desk candle is dimmer: Zephyros bends over it to greet Chuck, and at 45 cd a metre from his face it bleached his
    // grey skin white.
    for (const FVector& C : L.StudyLamps)
        Light(C, FLinearColor(1.f, .66f, .35f), FVector::Dist2D(C, L.DeskC) < 450.f ? 8.f : 45.f, 800.f, true);
    for (const FVector& C : L.AerieLamps) Light(C, FLinearColor(1.f, .7f, .4f), 50.f, 900.f, true);
    for (int32 I = 0; I < L.StudyWindows.Num(); ++I)
        Light(L.StudyWindows[I], I % 2 ? FLinearColor(.5f, .35f, 1.f) : FLinearColor(1.f, .55f, .3f), 70.f, 1100.f, false);
    Light(H + FVector(0, 0, 1500.f), FLinearColor(.75f, .82f, 1.f), 120.f, 2600.f, false);                       // the hall's fill
    Light(H + FVector(0, 0, FeyTower::StudyFloor + 1300.f), FLinearColor(1.f, .85f, .7f), 90.f, 2100.f, false);   // the study's
    // The wind's sound: loud in the column, a hush across each floor; the Aerie's stronger wind under the hat.
    if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FallWind_00.SFX_FallWind_00")))
    {
        auto* F = NewObject<USoundAttenuation>(this); F->Attenuation.bAttenuate = true; F->Attenuation.AttenuationShape = EAttenuationShape::Capsule;
        F->Attenuation.AttenuationShapeExtents = FVector(RibbonTop * .5f, 350.f, 0.f); F->Attenuation.FalloffDistance = 1800.f;
        Wind = NewObject<UAudioComponent>(this); Wind->SetupAttachment(RootComponent); Wind->SetRelativeLocation(FVector(0, 0, RibbonTop * .5f));
        Wind->SetRelativeRotation(FRotator(90.f, 0, 0));   // (a capsule's long axis is its X)
        Wind->SetSound(Sound); Wind->AttenuationSettings = F; Wind->SetVolumeMultiplier(.35f); Wind->bAutoActivate = false; Wind->RegisterComponent(); Wind->Play();
    }
    if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_StormWind_00.SFX_StormWind_00")))
    {
        auto* F = NewObject<USoundAttenuation>(this); F->Attenuation.bAttenuate = true; F->Attenuation.AttenuationShape = EAttenuationShape::Box;
        F->Attenuation.AttenuationShapeExtents = FVector(FeyTower::AerieEdge, FeyTower::AerieEdge, 900.f); F->Attenuation.FalloffDistance = 1500.f;
        AerieWind = NewObject<UAudioComponent>(this); AerieWind->SetupAttachment(RootComponent); AerieWind->SetRelativeLocation(FVector(0, 0, FeyTower::AerieFloor + 900.f));
        AerieWind->SetSound(Sound); AerieWind->AttenuationSettings = F; AerieWind->SetVolumeMultiplier(.22f); AerieWind->bAutoActivate = false; AerieWind->RegisterComponent(); AerieWind->Play();
    }
    // The giant ladders and the bed's blanket; the cigarette packs.
    for (const FeyTowerInside::FClimb& C : L.Climbs)
    {
        FChuckClimbable Cl;
        Cl.Foot = FeyWorld(C.Foot); Cl.TopZ = static_cast<float>(FeyWorld(C.Top).Z); Cl.Lip = FeyWorld(C.Lip);
        Cl.Out = C.Out.GetSafeNormal2D(); Cl.HalfWidth = C.HalfWidth; Cl.SideTravel = Cl.TopSideTravel = C.Side;
        // Slanted (a ladder leant on a shelf, the blanket's fall): his centre's line from the foot up to just out from the lip,
        // its top his hang's height under it (ChuckClipData::HangDrop).
        const FVector LineTop = FeyWorld(C.Lip) + Cl.Out * 26.f - FVector(0, 0, 22.f);
        Cl.Line = {Cl.Foot + FVector(0, 0, 33.5f), LineTop};
        AddChuckClimbable(Cl);
    }
    for (const FVector& C : L.Cigarettes)
        if (ACigarettePickup* Cg = ACigarettePickup::Spawn(GetWorld(), FeyWorld(C + FVector(0, 0, 30.f)), FVector::ZeroVector, static_cast<float>(FeyWorld(C).Z))) Spawned.Add(Cg);
    // Zephyros at his desk; a griffon in each of the Aerie's nests, and two flying round the tower under the hat.
    FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    if (AFeyZephyros* Z = GetWorld()->SpawnActor<AFeyZephyros>(AFeyZephyros::StaticClass(), FeyWorld(L.Zephyros), FRotator(0.f, L.ZephyrosYaw, 0.f), Sp))
    {
        Z->Init(FeyWorld(L.Zephyros), L.ZephyrosYaw, FeyWorld(L.DeskTop)); Zephyros = Z;
    }
    for (int32 I = 0; I < L.Nests.Num(); ++I)
        if (AFeyGriffon* G = GetWorld()->SpawnActor<AFeyGriffon>(AFeyGriffon::StaticClass(), FeyWorld(L.Nests[I].C), FRotator(0.f, L.Nests[I].Yaw, 0.f), Sp))
        {
            G->InitNest(FeyWorld(L.Nests[I].C), L.Nests[I].R, L.Nests[I].Yaw + (I % 2 ? 25.f : -25.f), 4100 + I * 37); Griffons.Add(G);
        }
    const FVector Aerie = FeyWorld(L.Hub + FVector(0, 0, FeyTower::AerieFloor));
    const struct { float R, Up, Speed, Start; } Fl[] = {{2700.f, 650.f, 950.f, 0.f}, {3400.f, 1250.f, -780.f, 2.4f}};
    for (int32 I = 0; I < 2; ++I)
        if (AFeyGriffon* G = GetWorld()->SpawnActor<AFeyGriffon>(AFeyGriffon::StaticClass(), Aerie + FVector(Fl[I].R, 0, Fl[I].Up), FRotator::ZeroRotator, Sp))
        {
            G->InitFlying(Aerie + FVector(0, 0, Fl[I].Up), Fl[I].R, Fl[I].Speed, Fl[I].Start, 5200 + I * 53); Griffons.Add(G);
        }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TOWER_LIFE lights=%d climbs=%d cigs=%d column=%s r=%.0f bottom=%.0f top=%.0f"), Lights.Num(), L.Climbs.Num(), Spawned.Num(),
        *Column.Base.ToCompactString(), Column.Radius, Column.BottomZ, Column.TopZ);
}

void AFeyTowerLife::EndPlay(const EEndPlayReason::Type Reason)
{
    SetChuckWindColumn(nullptr);
    for (ACigarettePickup* C : Spawned) if (IsValid(C)) C->Destroy();
    Spawned.Reset();
    if (IsValid(Zephyros)) Zephyros->Destroy();
    Zephyros = nullptr;
    for (AFeyGriffon* G : Griffons) if (IsValid(G)) G->Destroy();
    Griffons.Reset();
    Super::EndPlay(Reason);
}

void AFeyTowerLife::Tick(float Dt)
{
    Super::Tick(Dt);
    Clock += Dt;
    // The wind turns: the inner bands quickly, the outer slowly (the streaks run up them in the material).
    if (Ribbons) Ribbons->SetRelativeRotation(FRotator(0, Clock * 55.f, 0));
    if (RibbonsSlow) RibbonsSlow->SetRelativeRotation(FRotator(0, Clock * 22.f, 0));
    const FeyTowerInside::FLayout& Lay = FeyTowerInside::Layout();
    for (int32 I = 0; I < OrbRings.Num(); ++I)
        OrbRings[I]->SetRelativeRotation(FRotator(25.f + 30.f * I + 6.f * FMath::Sin(Clock * .3f + I), Clock * (18.f + 11.f * I) * (I % 2 ? -1.f : 1.f), 15.f * I));
    if (Orb) Orb->SetRelativeLocation(Lay.Orb - Lay.Hub + FVector(0, 0, 14.f * FMath::Sin(Clock * .8f)));
    for (int32 I = 0; I < Flicker.Num(); ++I)
        Flicker[I]->SetIntensity(FlickerBase[I] * (.85f + .15f * FMath::Sin(Clock * 7.f + I * 2.3f) * FMath::Sin(Clock * 3.1f + I)));
    // Feathers ride up the column, tumbling, and shrink away under the hat (and start again beneath the hall's floor).
    for (int32 I = 0; I < Feathers.Num(); ++I)
    {
        FFeather& F = FeatherState[I];
        F.Z += F.Vz * Dt; F.A += Dt * (1.1f + 150.f / FMath::Max(F.R, 60.f));
        if (F.Z > RibbonTop) { F.Z = -60.f; F.R = FMath::FRandRange(60.f, 250.f); }
        const float S = Smooth(-60.f, 20.f, F.Z) * Smooth(RibbonTop, RibbonTop - 500.f, F.Z);
        Feathers[I]->SetRelativeLocationAndRotation(FVector(F.R * FMath::Cos(F.A), F.R * FMath::Sin(F.A), F.Z),
            FRotator(30.f * FMath::Sin(Clock * 1.3f + F.Phase), FMath::RadiansToDegrees(F.A) + 90.f, Clock * 140.f * F.Spin + F.Phase * 50.f));
        Feathers[I]->SetRelativeScale3D(FVector(FMath::Max(S, .01f)));
    }
    // Motes and cloud specks spiralling up, turned to the eye.
    const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
    if (Motes && Cam)
    {
        const FVector Eye = Cam->GetCameraLocation(), Base = GetActorLocation();
        while (MoteState.Num() < 120)
        {
            FMote M; M.A = FMath::FRandRange(0.f, 2 * PI); M.R = FMath::FRandRange(30.f, 280.f);
            M.P = FVector(0, 0, MoteState.Num() < 119 && Clock < .1f ? FMath::FRandRange(0.f, RibbonTop) : FMath::FRandRange(-50.f, 400.f));
            M.Vz = FMath::FRandRange(180.f, 420.f); M.Life = FMath::FRandRange(8.f, 20.f); M.Size = FMath::FRandRange(2.f, 5.f);
            MoteState.Add(M);
        }
        TArray<FTransform> Xf; Xf.Reserve(MoteState.Num()); TArray<float> Data; Data.Reserve(MoteState.Num() * 2);
        for (int32 I = MoteState.Num() - 1; I >= 0; --I)
        {
            FMote& M = MoteState[I]; M.Age += Dt;
            M.A += Dt * (1.4f + 120.f / FMath::Max(M.R, 30.f)); M.P.Z += M.Vz * Dt;
            if (M.Age > M.Life || M.P.Z > RibbonTop) { MoteState.RemoveAtSwap(I); continue; }
            const FVector W = Base + FVector(M.R * FMath::Cos(M.A), M.R * FMath::Sin(M.A), M.P.Z);
            FVector Z = Eye - W; if (!Z.Normalize()) Z = FVector::UpVector;
            const FVector X = FVector::CrossProduct(FMath::Abs(Z.Z) > .98f ? FVector::ForwardVector : FVector::UpVector, Z).GetSafeNormal(), Y = FVector::CrossProduct(Z, X);
            Xf.Add(FTransform(FMatrix(X, Y, Z, FVector::ZeroVector).ToQuat(), W, FVector(M.Size / 100.f)));
            const float Fade = Smooth(0.f, 1.f, M.Age) * Smooth(M.Life, M.Life - 1.5f, M.Age) * Smooth(RibbonTop, RibbonTop - 400.f, M.P.Z) * Smooth(60.f, 300.f, static_cast<float>(FVector::Dist(W, Eye)));
            Data.Add(2.5f * Fade); Data.Add(1.f);
        }
        if (Motes->GetInstanceCount() != Xf.Num()) { Motes->ClearInstances(); Motes->AddInstances(Xf, false, true); }
        else Motes->BatchUpdateInstancesTransforms(0, Xf, true, true);
        for (int32 I = 0; I < Xf.Num(); ++I) { Motes->SetCustomDataValue(I, 0, Data[I * 2], false); Motes->SetCustomDataValue(I, 1, Data[I * 2 + 1], I == Xf.Num() - 1); }
    }
    // The wind's sound louder while he is in it.
    if (const AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        WindLevel = FMath::FInterpTo(WindLevel, Chuck->IsInVortex() ? 1.f : 0.f, Dt, 2.f);
        // (2026-12-30, the user: "for Zephyros cut scene audio mute the wind vortex") silent from his taking Chuck up until the scene ends
        const bool bScene = Zephyros && IsValid(Zephyros) && Zephyros->GetState() == AFeyZephyros::EState::Throw;
        WindShare = FMath::FInterpConstantTo(WindShare, bScene ? 0.f : 1.f, Dt, bScene ? 2.5f : .5f);
        if (Wind) { Wind->SetVolumeMultiplier(FMath::Max(.0001f, (.35f + .5f * WindLevel) * WindShare)); Wind->SetPitchMultiplier(.95f + .1f * WindLevel); if (!Wind->IsPlaying()) Wind->Play(); }
        if (AerieWind) { AerieWind->SetVolumeMultiplier(FMath::Max(.0001f, .22f * WindShare)); if (!AerieWind->IsPlaying()) AerieWind->Play(); }
    }
}
