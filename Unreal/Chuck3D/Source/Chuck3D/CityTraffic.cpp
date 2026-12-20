#include "CityTraffic.h"
#include "CitySetting.h"
#include "CityTrike.h"
#include "ChuckCharacter.h"
#include "FeyMesh.h"
#include "ProceduralMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

// The night city's highway traffic (Claude, 2026-12-09). See CityTraffic.h.
using namespace City;

namespace
{
    // M_CityCar's surfaces (Tools/create_city_assets.py): vertex alpha the kind, RGB the tint.
    enum ECarKind : uint8 { CPaint, CGlass, CGlow, CRubber, CChrome, CTrim };
    FColor KC(ECarKind Kind, float R, float G, float B)
    {
        return FColor(uint8(R * 255.f + .5f), uint8(G * 255.f + .5f), uint8(B * 255.f + .5f), uint8(12 + 25 * Kind));
    }
    // The lanes, west to east (CitySetting.cpp's lane lines): three southbound, three northbound between the medians, two
    // northbound past the viaduct. Each its speed (cm/s) and its pattern: S sedan, T taxi, V van, B bus, in order along it.
    struct FLaneSpec { float X, Dir, Speed; const TCHAR* Pattern; };
    const FLaneSpec LaneSpecs[] = {
        {17575.f, -1.f, 900.f, TEXT("SVSBST")},
        {17925.f, -1.f, 1150.f, TEXT("STSSVS")},
        {18275.f, -1.f, 1450.f, TEXT("SSTSS")},
        {18925.f, 1.f, 1400.f, TEXT("STSSS")},
        {19275.f, 1.f, 1150.f, TEXT("SVSTSS")},
        {19625.f, 1.f, 880.f, TEXT("SBSVTS")},
        {20275.f, 1.f, 760.f, TEXT("TSVS")},
        {20625.f, 1.f, 1000.f, TEXT("SSBST")},
    };
    // (2026-12-12) The day avenue D1's lanes (day-local Y), driving on the right: eastbound south of the centre line, the
    // slower lane by the curb; townish speeds, more taxis, no buses' worth of gaps.
    const FLaneSpec DayLaneSpecs[] = {
        {-675.f, 1.f, 720.f, TEXT("STVSTS")},
        {-225.f, 1.f, 950.f, TEXT("TSSBTS")},
        {225.f, -1.f, 1000.f, TEXT("STTSS")},
        {675.f, -1.f, 780.f, TEXT("SVTSTS")},
    };
    // Past D1's broken ends: how far on the cars go (down into the Astral, hidden past it) and how they go down.
    constexpr float DaySink = 1500.f;
    float SinkZ(float D) { return D <= 0.f ? 0.f : -(.43f * D + 600.f * FMath::Square(D / DaySink)); }
    float SinkSlope(float D) { return D <= 0.f ? 0.f : .43f + 1200.f * D / FMath::Square(DaySink); }
    // Where the loop starts and ends (the bores' back walls, a bus' half length behind them).
    constexpr float WallS = EndS - TunnelBack, WallN = EndN + TunnelBack, Behind = 650.f;
    const FLinearColor Paints[] = {{.012f, .012f, .014f}, {.05f, .052f, .056f}, {.32f, .33f, .34f}, {.015f, .025f, .07f}, {.12f, .015f, .018f},
                                   {.02f, .05f, .03f}, {.6f, .6f, .58f}, {.3f, .25f, .17f}, {.07f, .08f, .1f}};

    // A vehicle body lofted along X (forward) from stations: its roof line, its belt (glass above it), the glass's run, its
    // width and ground clearance, wheel arches; then wheels, lights, grille and trim. Local: X forward, Y right, Z up, the
    // origin on the road under its middle.
    struct FBody
    {
        float Len = 460.f, HalfW = 90.f, Clear = 28.f, Belt = 98.f, G0 = -120.f, G1 = 98.f, WheelR = 32.f;
        TArray<FVector2D> Roof;   // (x, top z), rear to front
        TArray<float> Wheels;     // x of each axle
        TArray<float> Pillars;    // x of the side pillars between windows
        bool bBox = false;        // a van's or bus' near-flat sides (a squarer section)
        bool bLitInside = false;  // a bus: its side windows lit from within
        bool bDark = false;       // (2026-12-19) abandoned: head and tail lamps unlit lenses
        FColor Paint = FColor::Black, Glass = KC(CGlass, .25f, .3f, .33f);
    };
    float RoofAt(const FBody& B, float X)
    {
        if (X <= B.Roof[0].X) return B.Roof[0].Y;
        for (int32 I = 0; I + 1 < B.Roof.Num(); ++I)
            if (X <= B.Roof[I + 1].X) return FMath::Lerp(B.Roof[I].Y, B.Roof[I + 1].Y, (X - B.Roof[I].X) / FMath::Max(1.f, B.Roof[I + 1].X - B.Roof[I].X));
        return B.Roof.Last().Y;
    }
    float FloorAt(const FBody& B, float X)
    {
        float Z = B.Clear;
        for (const float Wx : B.Wheels)
        {
            const float U = (X - Wx) / (B.WheelR * 1.25f);
            if (FMath::Abs(U) < 1.f) Z = FMath::Max(Z, B.Clear + (B.WheelR * 1.12f + 4.f - B.Clear) * FMath::Sqrt(1.f - U * U));
        }
        return Z;
    }
    void Wheel(FMapSurf& S, const FVector& C, float R, float W, float Side)
    {
        constexpr int32 N = 16;
        const FColor Tyre = KC(CRubber, .03f, .03f, .03f), Hub = KC(CChrome, .55f, .56f, .58f);
        for (int32 I = 0; I < N; ++I)
        {
            const float A0 = 2.f * PI * I / N, A1 = 2.f * PI * (I + 1) / N;
            const FVector D0(FMath::Cos(A0), 0, FMath::Sin(A0)), D1(FMath::Cos(A1), 0, FMath::Sin(A1));
            const FVector In(0, -Side * W * .5f, 0), Out(0, Side * W * .5f, 0);
            const int32 I0 = S.Vert(C + D0 * R + In, D0, FVector2D::ZeroVector, Tyre), I1 = S.Vert(C + D1 * R + In, D1, FVector2D::ZeroVector, Tyre);
            const int32 I2 = S.Vert(C + D1 * R + Out, D1, FVector2D::ZeroVector, Tyre), I3 = S.Vert(C + D0 * R + Out, D0, FVector2D::ZeroVector, Tyre);
            S.TriFacing(I0, I1, I2, (D0 + D1) * .5f); S.TriFacing(I0, I2, I3, (D0 + D1) * .5f);
            // the side wall to the rim, the rim to the hub
            const FVector Fn(0, Side, 0);
            S.Face(C + Out + D0 * R, C + Out + D1 * R, C + Out + D1 * R * .68f, C + Out + D0 * R * .68f, Fn, Tyre);
            const int32 H0 = S.Vert(C + Out + D0 * R * .68f, (Fn + D0 * .3f).GetSafeNormal(), FVector2D::ZeroVector, Hub), H1 = S.Vert(C + Out + D1 * R * .68f, (Fn + D1 * .3f).GetSafeNormal(), FVector2D::ZeroVector, Hub);
            const int32 Hc = S.Vert(C + Out + Fn * 2.f, Fn, FVector2D::ZeroVector, Hub);
            S.TriFacing(H0, H1, Hc, Fn);
        }
    }
    void Lamp(FMapSurf& S, const FVector& C, const FVector& H, const FColor& Col)
    {
        S.Box(C, H, 0.f, Col);
    }
    void BuildBody(FMapSurf& S, const FBody& B)
    {
        constexpr int32 NS = 30, NR = 24;
        const float X0 = -B.Len * .5f, X1 = B.Len * .5f;
        TArray<FVector> P; P.SetNum((NS + 1) * NR);
        const float Ex = B.bBox ? 8.f : 3.2f;   // the section's superellipse exponent: rounder for a car, squarer for a box
        for (int32 I = 0; I <= NS; ++I)
        {
            const float U = float(I) / NS;
            const float X = FMath::Lerp(X0, X1, .5f - .5f * FMath::Cos(PI * U));    // closer stations at the ends
            const float End = FMath::Min(X - X0, X1 - X);
            const float Taper = B.bBox ? FMath::Clamp(End / 12.f, 0.f, 1.f) : FMath::Clamp(End / 30.f, 0.f, 1.f);
            const float Zt = RoofAt(B, X), Zb = FloorAt(B, X);
            const float Hz = FMath::Max(2.f, (Zt - Zb) * .5f * FMath::Lerp(.6f, 1.f, FMath::Sqrt(Taper))), Zc = Zb + (Zt - Zb) * .5f;
            const float W = B.HalfW * FMath::Lerp(.82f, 1.f, FMath::Sqrt(Taper));
            const bool bHouse = X > B.G0 - 20.f && X < B.G1 + 20.f;
            for (int32 K = 0; K < NR; ++K)
            {
                const float A = 2.f * PI * K / NR;
                const float C = FMath::Cos(A), Sn = FMath::Sin(A);
                float Y = W * FMath::Sign(C) * FMath::Pow(FMath::Abs(C), 2.f / Ex);
                const float Z = Zc + Hz * FMath::Sign(Sn) * FMath::Pow(FMath::Abs(Sn), 2.f / Ex);
                if (bHouse && Z > B.Belt) Y *= FMath::Lerp(1.f, B.bBox ? .96f : .8f, FMath::Clamp((Z - B.Belt) / FMath::Max(10.f, Zt - B.Belt), 0.f, 1.f));   // the glasshouse leans in
                P[I * NR + K] = FVector(X, Y, Z);
            }
        }
        auto At = [&](int32 I, int32 K) -> const FVector& { return P[FMath::Clamp(I, 0, NS) * NR + ((K % NR) + NR) % NR]; };
        auto Normal = [&](int32 I, int32 K)
        {
            const FVector Dk = At(I, K + 1) - At(I, K - 1), Di = At(I + 1, K) - At(I - 1, K);
            FVector Nn = FVector::CrossProduct(Di, Dk).GetSafeNormal();
            const FVector Out = At(I, K) - FVector(At(I, K).X, 0, (RoofAt(B, At(I, K).X) + FloorAt(B, At(I, K).X)) * .5f);
            if (FVector::DotProduct(Nn, Out) < 0) Nn = -Nn;
            if (Nn.IsNearlyZero()) Nn = Out.GetSafeNormal();
            return Nn;
        };
        for (int32 I = 0; I < NS; ++I)
            for (int32 K = 0; K < NR; ++K)
            {
                const FVector Q[4] = {At(I, K), At(I + 1, K), At(I + 1, K + 1), At(I, K + 1)};
                const FVector Ce = (Q[0] + Q[1] + Q[2] + Q[3]) * .25f;
                const FVector Nc = (Normal(I, K) + Normal(I + 1, K + 1)).GetSafeNormal();
                const float Zt = RoofAt(B, Ce.X);
                FColor Col = B.Paint;
                const bool bAbove = Ce.Z > B.Belt + 3.f && Ce.X > B.G0 && Ce.X < B.G1;
                bool bPillar = false; for (const float Px : B.Pillars) bPillar |= FMath::Abs(Ce.X - Px) < 7.f;
                // (2026-12-15, the user: "give the cars in the city front and back windshields") Where the roof line slopes down
                // to the hood or the trunk, its top faces are the screens, framed by the roof's edge, the pillars and the belt.
                auto Slope = [&](float X) { return FMath::Abs(RoofAt(B, X + 5.f) - RoofAt(B, X - 5.f)) / 10.f; };
                const bool bScreen = Ce.X > B.G0 && Ce.X < B.G1 && Ce.Z > B.Belt + 6.f && FMath::Min3(Slope(Ce.X - 10.f), Slope(Ce.X), Slope(Ce.X + 10.f)) > .3f;
                if (bScreen && FMath::Abs(Nc.Y) < .42f) Col = B.Glass;
                else if (bScreen && FMath::Abs(Nc.Y) < .8f) Col = B.Paint;
                else if (bAbove && Nc.Z < .8f && Ce.Z < Zt - 3.f && !(bPillar && FMath::Abs(Nc.Y) > .5f))
                    Col = B.bLitInside && FMath::Abs(Nc.Y) > .5f ? KC(CGlow, .3f, .24f, .14f) : B.Glass;
                else if (Ce.Z < FloorAt(B, Ce.X) + 16.f && Nc.Z < .3f) Col = KC(CTrim, .03f, .03f, .032f);   // bumpers and sills
                const int32 V[4] = {S.Vert(Q[0], Normal(I, K), FVector2D::ZeroVector, Col), S.Vert(Q[1], Normal(I + 1, K), FVector2D::ZeroVector, Col),
                                    S.Vert(Q[2], Normal(I + 1, K + 1), FVector2D::ZeroVector, Col), S.Vert(Q[3], Normal(I, K + 1), FVector2D::ZeroVector, Col)};
                S.TriFacing(V[0], V[1], V[2], Nc); S.TriFacing(V[0], V[2], V[3], Nc);
            }
        // the ends' caps (the bumper faces)
        for (const int32 I : {0, NS})
        {
            const FVector Fn(I == 0 ? -1.f : 1.f, 0, 0);
            FVector Ce = FVector::ZeroVector; for (int32 K = 0; K < NR; ++K) Ce += At(I, K); Ce /= NR;
            const int32 C = S.Vert(Ce, Fn, FVector2D::ZeroVector, B.Paint);
            for (int32 K = 0; K < NR; ++K) S.TriFacing(C, S.Vert(At(I, K), Fn, FVector2D::ZeroVector, B.Paint), S.Vert(At(I, K + 1), Fn, FVector2D::ZeroVector, B.Paint), Fn);
        }
        // a box's flat ends (the van's back, the bus' front and back): their glass set on the end caps
        if (B.bBox)
            for (const int32 I : {0, NS})
            {
                const float X = I == 0 ? X0 : X1, Zt = RoofAt(B, X), Zb = FloorAt(B, X), Zc = Zb + (Zt - Zb) * .5f, Hz = (Zt - Zb) * .5f * .6f;
                const bool bFront = I == NS; if (bFront && B.Len < 700.f) continue;   // (the van's front is its sloped screen)
                const float Lo = FMath::Max(B.Belt + 8.f, Zc - Hz * .2f), Hi = Zc + Hz * .88f;
                if (Hi > Lo + 10.f) Lamp(S, FVector(X + (bFront ? .8f : -.8f), 0.f, (Lo + Hi) * .5f), FVector(1.f, B.HalfW * .82f * .78f, (Hi - Lo) * .5f), B.Glass);
            }
        for (const float Wx : B.Wheels)
            for (const float Side : {-1.f, 1.f}) Wheel(S, FVector(Wx, Side * (B.HalfW - 12.f), B.WheelR), B.WheelR, 22.f, Side);
        // lights: head (warm white), tail (red); the grille between the headlights; a dark underside
        const float Hz = B.bBox ? B.Clear + 45.f : B.Clear + 44.f, Tz = B.bBox ? B.Clear + 60.f : B.Clear + 50.f;
        for (const float Side : {-1.f, 1.f})
        {
            Lamp(S, FVector(X1 - 3.f, Side * (B.HalfW - 26.f), Hz), FVector(4.f, 14.f, 7.f), B.bDark ? KC(CTrim, .5f, .5f, .48f) : KC(CGlow, 1.f, .9f, .72f));
            Lamp(S, FVector(X0 + 3.f, Side * (B.HalfW - 22.f), Tz), FVector(4.f, 15.f, 8.f), B.bDark ? KC(CTrim, .22f, .02f, .015f) : KC(CGlow, .5f, .008f, .004f));
        }
        Lamp(S, FVector(X1 - 2.f, 0.f, Hz - 6.f), FVector(4.f, B.HalfW - 46.f, 9.f), KC(CTrim, .02f, .02f, .022f));
        Lamp(S, FVector(0.f, 0.f, B.Clear + 2.f), FVector(B.Len * .5f - 20.f, B.HalfW - 6.f, 2.f), KC(CTrim, .01f, .01f, .01f));
    }
    FBody Spec(ACityTraffic::EType Type, const FColor& Paint)
    {
        FBody B; B.Paint = Paint;
        switch (Type)
        {
        case ACityTraffic::Van:
            B.Len = 520.f; B.HalfW = 100.f; B.Clear = 32.f; B.Belt = 120.f; B.G0 = 150.f; B.G1 = 200.f; B.WheelR = 34.f; B.bBox = true;
            B.Roof = {{-260.f, 205.f}, {150.f, 210.f}, {205.f, 150.f}, {260.f, 110.f}};
            B.Wheels = {-170.f, 175.f}; B.Pillars = {};
            break;
        case ACityTraffic::Bus:
            B.Len = 1200.f; B.HalfW = 127.f; B.Clear = 34.f; B.Belt = 150.f; B.G0 = -560.f; B.G1 = 597.f; B.WheelR = 50.f; B.bBox = true; B.bLitInside = true;
            B.Roof = {{-600.f, 300.f}, {580.f, 305.f}, {600.f, 285.f}};
            B.Wheels = {-330.f, 410.f}; B.Pillars = {-420.f, -280.f, -140.f, 0.f, 140.f, 280.f, 420.f};
            break;
        default:   // a saloon (and the taxi on the same body)
            B.Roof = {{-232.f, 62.f}, {-226.f, 92.f}, {-200.f, 98.f}, {-150.f, 100.f}, {-118.f, 106.f}, {-64.f, 140.f}, {38.f, 142.f}, {96.f, 104.f}, {150.f, 95.f}, {214.f, 88.f}, {232.f, 62.f}};
            B.Wheels = {-140.f, 135.f}; B.Pillars = {-8.f};
            break;
        }
        return B;
    }
}

ACityTraffic::ACityTraffic()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

ACityTraffic* ACityTraffic::Get(UWorld* World)
{
    for (TActorIterator<ACityTraffic> It(World); It; ++It) return *It;
    return nullptr;
}

void ACityTraffic::BeginPlay()
{
    Super::BeginPlay();
    Build();
}

FColor ACityTraffic::BodyPaint(EType Type, int32 Paint)
{
    const FLinearColor& Pc = Paints[FMath::Clamp(Paint, 0, static_cast<int32>(UE_ARRAY_COUNT(Paints)) - 1)];
    return Type == Taxi ? KC(CPaint, .75f, .52f, .04f) : Type == Bus ? KC(CPaint, .55f, .1f, .07f) : KC(CPaint, Pc.R, Pc.G, Pc.B);
}

void ACityTraffic::Shape(FMapSurf& S, EType Type, int32 Paint, bool bDark, bool bCrazed)
{
    FBody B = Spec(Type, BodyPaint(Type, Paint));
    B.bLitInside = false; B.bDark = bDark;
    if (bCrazed) B.Glass = KC(CGlass, .5f, .53f, .55f);   // (a crash: the glass crazed white)
    BuildBody(S, B);
    if (Type == Taxi) { Lamp(S, FVector(-20.f, 0.f, 150.f), FVector(16.f, 26.f, 7.f), KC(CTrim, .5f, .42f, .2f)); Lamp(S, FVector(-20.f, 0.f, 142.f), FVector(10.f, 20.f, 2.f), KC(CTrim, .02f, .02f, .02f)); }
    if (Type == Bus) Lamp(S, FVector(597.f, 0.f, 268.f), FVector(3.f, 85.f, 16.f), KC(CTrim, .02f, .02f, .02f));
}

void ACityTraffic::Build()
{
    UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityCar.M_CityCar"));
    Missing += !Mat;
    Loop = (WallN + Behind) - (WallS - Behind);
    FRandomStream R(1209);
    const float DayLo = static_cast<float>(DayAt.X) + D1X0 - DaySink - Behind, DayLoop = (D1X1 - D1X0) + 2.f * (DaySink + Behind);
    for (int32 Li = 0; Li < UE_ARRAY_COUNT(LaneSpecs) + UE_ARRAY_COUNT(DayLaneSpecs); ++Li)
    {
        const bool bDay = Li >= UE_ARRAY_COUNT(LaneSpecs);
        const FLaneSpec& L = bDay ? DayLaneSpecs[Li - UE_ARRAY_COUNT(LaneSpecs)] : LaneSpecs[Li];
        const float LaneLoop = bDay ? DayLoop : Loop;
        const int32 LaneIndex = Lanes.Add(FLane{bDay ? static_cast<float>(DayAt.Y) + L.X : L.X, L.Dir, L.Speed, bDay, bDay ? DayLo : WallS - Behind, LaneLoop});
        // The pattern's vehicles in order, the gaps between them sharing out what is left of the loop unevenly (seeded).
        TArray<EType> Types;
        for (const TCHAR* C = L.Pattern; *C; ++C) Types.Add(*C == 'T' ? Taxi : *C == 'V' ? Van : *C == 'B' ? Bus : Sedan);
        float Used = 0; TArray<float> Weights;
        for (const EType Ty : Types) { Used += Ty == Bus ? 1200.f : Ty == Van ? 520.f : 460.f; Weights.Add(R.FRandRange(.55f, 1.6f)); }
        float WSum = 0; for (const float W : Weights) WSum += W;
        float S = R.FRandRange(0.f, LaneLoop);
        for (int32 I = 0; I < Types.Num(); ++I)
        {
            FCar Car; Car.Lane = LaneIndex; Car.Type = Types[I]; Car.Start = FMath::Fmod(S, LaneLoop);
            const FColor Paint = Car.Type == Taxi ? KC(CPaint, .75f, .52f, .04f) : Car.Type == Bus ? KC(CPaint, .55f, .1f, .07f)
                : [&]() { const FLinearColor& Pc = Paints[R.RandRange(0, static_cast<int32>(UE_ARRAY_COUNT(Paints)) - 1)]; return KC(CPaint, Pc.R, Pc.G, Pc.B); }();
            const FBody B = Spec(Car.Type, Paint);
            Car.Len = B.Len; Car.HalfW = B.HalfW; Car.H = 0.f; for (const FVector2D& Rp : B.Roof) Car.H = FMath::Max(Car.H, Rp.Y);
            FMapSurf Surf;
            BuildBody(Surf, B);
            if (Car.Type == Taxi)
            {
                Lamp(Surf, FVector(-20.f, 0.f, 150.f), FVector(16.f, 26.f, 7.f), KC(CGlow, 1.f, .78f, .3f));   // the roof sign, lit
                Lamp(Surf, FVector(-20.f, 0.f, 142.f), FVector(10.f, 20.f, 2.f), KC(CTrim, .02f, .02f, .02f));
            }
            if (Car.Type == Bus) Lamp(Surf, FVector(597.f, 0.f, 268.f), FVector(3.f, 85.f, 16.f), KC(CGlow, 1.f, .55f, .1f));   // the route board
            auto* Mesh = NewObject<UProceduralMeshComponent>(this);
            Mesh->SetupAttachment(RootComponent); Mesh->bUseAsyncCooking = false;
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->RegisterComponent();
            Mesh->CreateMeshSection(0, Surf.V, Surf.T, Surf.N, Surf.UV, Surf.C, Surf.Tan, false);
            Mesh->SetMaterial(0, Mat);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCastShadow(true);
            Mesh->SetRelativeRotation(FRotator(0, bDay ? (L.Dir > 0 ? 0.f : 180.f) : (L.Dir > 0 ? 90.f : -90.f), 0));
            Triangles += Surf.T.Num() / 3;
            Car.Mesh = Mesh; Meshes.Add(Mesh);
            Cars.Add(Car);
            S += Car.Len + (LaneLoop - Used) * Weights[I] / WSum;
        }
    }
    // The headlight beams on the nearest vehicles coming, and the voices of the nearest.
    for (int32 I = 0; I < 6; ++I)
    {
        auto* Beam = NewObject<USpotLightComponent>(this);
        Beam->SetupAttachment(RootComponent); Beam->SetMobility(EComponentMobility::Movable);
        Beam->SetIntensityUnits(ELightUnits::Candelas); Beam->SetIntensity(1400.f);
        Beam->SetAttenuationRadius(2600.f); Beam->SetInnerConeAngle(16.f); Beam->SetOuterConeAngle(32.f);
        Beam->SetLightColor(FLinearColor(1.f, .9f, .75f)); Beam->SetCastShadows(false); Beam->SetVolumetricScatteringIntensity(1.5f);
        Beam->SetSourceRadius(20.f); Beam->SetVisibility(false);
        Beam->RegisterComponent();
        Beams.Add(Beam); BeamCar.Add(INDEX_NONE);
    }
    auto LoadSfx = [this](const TCHAR* Name) { USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s.%s"), Name, Name)); Missing += !S; return S; };
    Loops = {LoadSfx(TEXT("SFX_CarWet_00")), LoadSfx(TEXT("SFX_CarWet_01")), LoadSfx(TEXT("SFX_BusWet_00"))};
    DryLoops = {LoadSfx(TEXT("SFX_CarDry_00")), LoadSfx(TEXT("SFX_CarDry_01")), LoadSfx(TEXT("SFX_BusDry_00"))};
    HornSounds = {LoadSfx(TEXT("SFX_CarHorn_00")), LoadSfx(TEXT("SFX_CarHorn_01")), LoadSfx(TEXT("SFX_CarHorn_02"))};
    HitSound = LoadSfx(TEXT("SFX_CarHit_00"));
    SkidSound = LoadSfx(TEXT("SFX_CarSkid_00"));
    PassSounds = {LoadSfx(TEXT("SFX_CarPass_00")), LoadSfx(TEXT("SFX_CarPass_01"))};
    // the highway's own roar (a recording 50 m from a road), louder the nearer he is to it (no spatialising: it's all round)
    Highway = NewObject<UAudioComponent>(this);
    Highway->SetupAttachment(RootComponent); Highway->bAutoActivate = false; Highway->bAllowSpatialization = false;
    Highway->RegisterComponent();
    Highway->SetSound(LoadSfx(TEXT("SFX_HighwayWet_00")));
    auto* Att = NewObject<USoundAttenuation>(this);
    Att->Attenuation.bAttenuate = true; Att->Attenuation.bSpatialize = true;
    Att->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
    Att->Attenuation.AttenuationShapeExtents = FVector(300.f, 0.f, 0.f);
    Att->Attenuation.FalloffDistance = 4500.f;
    for (int32 I = 0; I < 6; ++I)
    {
        auto* V = NewObject<UAudioComponent>(this);
        V->SetupAttachment(RootComponent); V->bAutoActivate = false; V->AttenuationSettings = Att;
        V->RegisterComponent();
        Voices.Add(V); VoiceCar.Add(INDEX_NONE);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRAFFIC lanes=%d vehicles=%d triangles=%d loop=%.0f missing=%d"), Lanes.Num(), Cars.Num(), Triangles, Loop, Missing);
}

FVector ACityTraffic::CarAt(int32 I, double Seconds) const
{
    const FCar& C = Cars[I];
    const FLane& L = Lanes[C.Lane];
    const float S = static_cast<float>(FMath::Fmod(C.Start + L.Speed * Seconds, static_cast<double>(L.Loop)));
    const float A = L.Dir > 0 ? L.Lo + S : L.Lo + L.Loop - S;
    if (!L.bDay) return FVector(L.X, A, 0.f);
    // the day's: along X; past D1's ends, down into the Astral
    const float Past = FMath::Max(static_cast<float>(DayAt.X) + D1X0 - A, A - (static_cast<float>(DayAt.X) + D1X1));
    return FVector(A, L.X, SinkZ(Past));
}

void ACityTraffic::Assign(const FVector& Listener)
{
    // The nearest vehicles get the beams (those coming toward him, or near) and the voices.
    TArray<TPair<float, int32>> Near;
    for (int32 I = 0; I < Cars.Num(); ++I)
    {
        if (!Cars[I].Mesh->IsVisible()) continue;
        Near.Add({static_cast<float>(FVector::Dist2D(Cars[I].Pos, Listener)), I});
    }
    Near.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
    // (the beams only on the night's cars: the day's drive in daylight)
    TArray<TPair<float, int32>> NearNight = Near.FilterByPredicate([this](const TPair<float, int32>& P) { return !Lanes[Cars[P.Value].Lane].bDay; });
    for (int32 I = 0; I < Beams.Num(); ++I) BeamCar[I] = I < NearNight.Num() && NearNight[I].Key < 6000.f ? NearNight[I].Value : INDEX_NONE;
    for (int32 I = 0; I < Voices.Num(); ++I)
    {
        const int32 Want = I < Near.Num() && Near[I].Key < 5000.f ? Near[I].Value : INDEX_NONE;
        if (Want == VoiceCar[I]) continue;
        VoiceCar[I] = Want;
        if (Want == INDEX_NONE) { Voices[I]->Stop(); continue; }
        const TArray<USoundBase*>& Set = Lanes[Cars[Want].Lane].bDay ? DryLoops : Loops;
        Voices[I]->SetSound(Cars[Want].Type == Bus ? Set[2] : Set[Want % 2]);
        Voices[I]->Play(FMath::FRandRange(0.f, 2.5f));
    }
}

void ACityTraffic::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Cars.Num()) return;
    const double Now = GetWorld()->GetTimeSeconds();
    if (bFrozen) { if (FrozenAt <= 0) FrozenAt = Now; return; }
    if (FrozenAt > 0) { Shift += Now - FrozenAt; FrozenAt = 0; }
    const double T = Now - Shift;
    const FVector Origin = CityOrigin();
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    FVector ChuckL = FVector(1e9f);
    float Radius = 20.f, Feet = 0.f;
    if (Chuck)
    {
        ChuckL = CityLocal(Chuck->GetActorLocation());
        Radius = Chuck->GetCapsuleComponent()->GetScaledCapsuleRadius();
        Feet = static_cast<float>(ChuckL.Z) - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    }
    for (int32 I = 0; I < Cars.Num(); ++I)
    {
        FCar& C = Cars[I];
        const FLane& L = Lanes[C.Lane];
        C.Pos = CarAt(I, T);
        // out of sight entirely behind a bore's back wall (the day's: down in the Astral past D1's ends): not drawn
        bool bShown = C.Pos.Y > WallS - C.Len * .5f && C.Pos.Y < WallN + C.Len * .5f;
        if (L.bDay)
        {
            const float A = static_cast<float>(C.Pos.X), E0 = static_cast<float>(DayAt.X) + D1X0, E1 = static_cast<float>(DayAt.X) + D1X1;
            const float Past = FMath::Max(E0 - A, A - E1);
            bShown = Past < DaySink;
            // nose down going in, nose up coming out
            const float Pitch = FMath::RadiansToDegrees(FMath::Atan(SinkSlope(Past))) * ((A > E1) == (L.Dir > 0) ? -1.f : 1.f);
            C.Mesh->SetRelativeRotation(FRotator(Pitch, L.Dir > 0 ? 0.f : 180.f, 0.f));
        }
        if (C.Mesh->IsVisible() != bShown) C.Mesh->SetVisibility(bShown);
        C.Mesh->SetRelativeLocation(C.Pos);
        if (!Chuck || !bShown || Chuck->IsAstral()) continue;
        // across the lane and along it (the highway's lanes run along Y, the day avenue's along X)
        const float ChA = static_cast<float>(L.bDay ? ChuckL.X : ChuckL.Y), CarA = static_cast<float>(L.bDay ? C.Pos.X : C.Pos.Y);
        const float Dx = static_cast<float>(FMath::Abs((L.bDay ? ChuckL.Y : ChuckL.X) - L.X)), Dy = (ChA - CarA) * L.Dir;   // Dy > 0: ahead of it
        const float CarFeet = Feet - static_cast<float>(C.Pos.Z);
        const bool bInLane = Dx < C.HalfW + Radius && CarFeet < C.H - 5.f && CarFeet > -60.f;   // (2026-12-09: on the road, not in the sewer under it)
        // Going by him close (within a lane or two, at his level): its recorded pass, pitched with its speed.
        if (!L.bDay && C.PrevDy > 0.f && Dy <= 0.f && Dx < 900.f && Feet < 400.f && Feet > -60.f && Now - C.PassAt > 4.0 && PassSounds.Num() && PassSounds[I % 2])
        {
            C.PassAt = Now; ++Passes;
            UGameplayStatics::PlaySoundAtLocation(this, PassSounds[I % 2], Origin + C.Pos + FVector(0, 0, 50.f), FMath::Lerp(.75f, .35f, Dx / 900.f) * (C.Type == Bus ? 1.f : .85f),
                FMath::Clamp(L.Speed / 1390.f, .85f, 1.2f) * (C.Type == Bus ? .8f : 1.f), 2.f);   // (from 2 s in: the recording's approach is cut)
        }
        C.PrevDy = Dy;
        // Bearing down on him in its lane: the horn, once.
        if (bInLane && Dy > C.Len * .5f && Dy < C.Len * .5f + L.Speed * 1.3f && Now - C.HornAt > 6.0 && CarFeet < 40.f)
        {
            C.HornAt = Now; ++Horns;
            if (USoundBase* Horn = HornSounds[C.Type == Bus ? 1 : (I % 2 ? 2 : 0)]) UGameplayStatics::PlaySoundAtLocation(this, Horn, Origin + C.Pos + FVector(0, 0, 80.f), .8f, C.Type == Bus ? 1.f : FMath::RandRange(.94f, 1.06f));
        }
        // The hit: thrown clear of the lane, tumbling, two Sanity.
        if (bInLane && FMath::Abs(Dy) < C.Len * .5f + Radius && !Chuck->IsThrown())
        {
            // Thrown onto the nearest place out of the lanes (a median, the east walk, the building side), drifting on the
            // way it was going: the flight is about .78 s at 380 cm/s up. Thrown first (its tumble is out of his hands: the
            // hurt then only costs Sanity); in the air, the hurt alone shoves him.
            // (2026-12-12) on the day avenue: onto the nearer sidewalk; off the tricycle first if he was riding it
            const float Across = static_cast<float>(L.bDay ? ChuckL.Y : ChuckL.X);
            float Safe = 17340.f;
            if (L.bDay) Safe = static_cast<float>(DayAt.Y) + (Across > DayAt.Y ? 1.f : -1.f) * (DRoadHalf + CurbW + 160.f);
            else for (const float Sx : {18600.f, 19950.f, 20950.f}) if (FMath::Abs(Sx - Across) < FMath::Abs(Safe - Across)) Safe = Sx;
            const float Side0 = FMath::Clamp((Safe - Across) / .78f, -760.f, 760.f);
            const float Side = FMath::Abs(Side0) < 150.f ? (Side0 < 0 ? -150.f : 150.f) : Side0;
            const FVector Fling = L.bDay ? FVector(L.Dir * 250.f, Side, 0.f) : FVector(Side, L.Dir * 250.f, 0.f);
            if (ACityTrike* Trike = Chuck->GetTrikeMount()) Trike->Dismount();
            const FVector From = Chuck->GetActorLocation() - Fling.GetSafeNormal() * 100.f;
            const bool bThrown = Chuck->Blasted(From, static_cast<float>(Fling.Size()), 380.f);
            Chuck->TakeBite(From, static_cast<int32>(HitSanity), !bThrown, true, true);
            ++Hits;
            if (HitSound) UGameplayStatics::PlaySoundAtLocation(this, HitSound, Chuck->GetActorLocation(), 1.f);
            if (SkidSound) UGameplayStatics::PlaySoundAtLocation(this, SkidSound, Origin + C.Pos, .7f, C.Type == Bus ? .85f : 1.f);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TRAFFIC_HIT lane=%d type=%d thrown=%d sanity=%d at=%s"), C.Lane, static_cast<int32>(C.Type), bThrown ? 1 : 0, Chuck->GetSanity(), *ChuckL.ToCompactString());
        }
    }
    // (2026-12-13, the user: "make it so you don't hear super loud day traffic prior to exiting the manhole ... it gets real
    // loud right before the last ladder out of the sewer then it quiets to a good volume") The sewer's copy of the manhole
    // stands under the NIGHT's highway, whose wet cars and roar came in at full volume on its landing and were gone when he
    // was moved into the day's copy. None of the night's is heard in that chamber; the day's comes in faint at the shift and
    // rises to its full at the street. Elsewhere below the street the night's fades with depth, no step at 3 m.
    FVector Mh;
    const FVector ChuckW = Chuck ? Chuck->GetActorLocation() : FVector(1e7);
    const bool bShaftNight = InCityManhole(ChuckW, false, &Mh), bShaftDay = InCityManhole(ChuckW, true, &Mh);
    const float NightK = bShaftNight || InCityDay(ChuckW) ? 0.f : FMath::Lerp(.12f, 1.f, FMath::SmoothStep(-320.f, -60.f, static_cast<float>(ChuckL.Z)));
    const float DayK = bShaftDay ? FMath::Lerp(.06f, 1.f, FMath::SmoothStep(-170.f, 30.f, static_cast<float>(Mh.Z))) : 1.f;
    // The highway's roar: by his distance from the carriageways (inside them, full).
    if (Highway && Highway->Sound)
    {
        const float Off = Chuck ? FMath::Max(0.f, FMath::Max(static_cast<float>(HwyX0 - ChuckL.X), static_cast<float>(ChuckL.X - HwyX1))) : 1e9f;
        // (2026-12-10) none below the street: under the highway, in the sewer's canal B, it was full and deafening
        const float Above = FMath::Clamp(1.f + static_cast<float>(ChuckL.Z) / 300.f, 0.f, 1.f);
        const float Vol = Chuck && !Chuck->IsAstral() && !bShaftNight ? .34f * Above * FMath::Square(FMath::Clamp(1.f - Off / 5000.f, 0.f, 1.f)) : 0.f;
        RoarNow = Vol;
        if (Vol > .01f && !Highway->IsPlaying()) Highway->Play();
        Highway->SetVolumeMultiplier(FMath::Max(Vol, .001f));
    }
    // Every quarter second: who is lit and heard.
    const FVector Listener = Chuck ? ChuckL : FVector::ZeroVector;
    if ((AssignIn -= DeltaSeconds) <= 0.f) { AssignIn = .25f; Assign(Listener); }
    for (int32 I = 0; I < Beams.Num(); ++I)
    {
        const int32 Ci = BeamCar[I];
        Beams[I]->SetVisibility(Ci != INDEX_NONE);
        if (Ci == INDEX_NONE) continue;
        const FCar& C = Cars[Ci]; const float Dir = Lanes[C.Lane].Dir;
        Beams[I]->SetRelativeLocationAndRotation(C.Pos + FVector(0, Dir * (C.Len * .5f + 10.f), C.Type == Bus ? 90.f : 72.f), FRotator(-7.f, Dir > 0 ? 90.f : -90.f, 0));
    }
    VoiceNow = 0.f;
    for (int32 I = 0; I < Voices.Num(); ++I)
    {
        const int32 Ci = VoiceCar[I];
        if (Ci == INDEX_NONE) continue;
        const FCar& C = Cars[Ci]; const FLane& L = Lanes[C.Lane];
        Voices[I]->SetRelativeLocation(C.Pos + FVector(0, 0, 60.f));
        // Doppler: its speed toward him over sound's
        const FVector To = (Listener - C.Pos).GetSafeNormal();
        const float Closing = L.Speed * L.Dir * static_cast<float>(L.bDay ? To.X : To.Y);
        Voices[I]->SetPitchMultiplier(FMath::Clamp(34300.f / (34300.f - Closing), .85f, 1.15f) * (C.Type == Bus ? .95f : 1.f + .03f * (Ci % 5)));
        Voices[I]->SetVolumeMultiplier((C.Type == Bus ? 1.f : FMath::Lerp(.55f, .85f, L.Speed / 1450.f)) * (L.bDay ? .8f * DayK : NightK));
        VoiceNow = FMath::Max(VoiceNow, Voices[I]->VolumeMultiplier);
    }
}
