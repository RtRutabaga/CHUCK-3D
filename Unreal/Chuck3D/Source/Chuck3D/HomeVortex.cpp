// The vortex he is carried home in (Claude, 2027-01-01; HomeVortex.h).
#include "HomeVortex.h"
#include "HomeFilm.h"
#include "FeyMesh.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MediaTexture.h"

namespace HomeVortexData
{
    using namespace HomeTime;
    float HvE(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
    float HvSp(float T, float A, float B) { return FMath::Clamp((T - A) / (B - A), 0.f, 1.f); }
    float HvRn(float A, float B) { const float V = FMath::Sin(A * 91.7f + B * 247.3f) * 43758.5453f; return V - FMath::FloorToFloat(V); }
    // the shots: his fall into it; his face; the first rent; then between the films, one or two at each of the song's hits; the calm; home
    constexpr float V1 = Flight, V2 = Bar(-7), V3 = Bar(-6) + .9f, V4 = Bar(0), V4b = Bar(1), V5 = Bar(8), V5b = Bar(9), V6 = Bar(16), V6b = Bar(17), V7 = Bar(20), V7b = Bar(21), V8 = Bar(24), V8b = V8 + 1.5f * BarLen, V9 = Home;
    const float HvHits[] = {V4, V5, V6, V7, V8};
    float Pulse(float T, float K) { float S = 0.f; for (const float H : HvHits) if (T >= H) S += FMath::Exp(-(T - H) * K); return S; }
    struct FHvKey { float T, Speed, Twist, Bright, Rush, Bolt, Core; FLinearColor A, B, C; };
    const FHvKey HvKeys[] = {
        {6.5f, 3.4f, .55f, 1.f, 1.3f, .2f, 5.f, {.26f, .09f, .95f}, {.35f, .8f, 1.f}, {1.f, .82f, .62f}}, {V2, 1.5f, .45f, .95f, .6f, .1f, 2.f, {.34f, .1f, .95f}, {.3f, .85f, 1.f}, {.9f, .8f, 1.f}}, {V4 - .1f, 2.6f, .4f, 1.f, 1.f, .1f, 4.f, {.3f, .1f, .9f}, {.4f, .85f, 1.f}, {1.f, .82f, .62f}},
        {V4, 5.5f, .7f, 1.25f, 1.6f, .7f, 7.f, {.75f, .03f, .42f}, {1.f, .4f, .1f}, {1.f, .66f, .34f}}, {V5 - .1f, 2.4f, .5f, 1.1f, .8f, .2f, 4.f, {.6f, .05f, .6f}, {1.f, .42f, .2f}, {1.f, .7f, .45f}},
        {V5, 1.3f, .35f, 1.f, .5f, .1f, 2.5f, {.03f, .3f, .7f}, {.45f, 1.f, .8f}, {.7f, 1.f, .95f}}, {V6 - .1f, 1.9f, .5f, 1.f, .7f, .3f, 3.f, {.1f, .25f, .8f}, {.5f, .9f, 1.f}, {.8f, .9f, 1.f}},
        {V6, 4.2f, .85f, 1.05f, 1.2f, 1.4f, 5.f, {.3f, .03f, .9f}, {.5f, .26f, 1.f}, {.72f, .7f, 1.f}}, {V7 - .1f, 3.4f, .7f, 1.05f, 1.f, .9f, 5.f, {.45f, .04f, .8f}, {.85f, .3f, .95f}, {1.f, .7f, .85f}},
        {V7, 6.5f, .6f, 1.3f, 2.2f, .5f, 9.f, {.7f, .04f, .3f}, {1.f, .4f, .08f}, {1.f, .7f, .36f}}, {V8 - .1f, 6.f, .5f, 1.2f, 2.f, .3f, 8.f, {.65f, .06f, .36f}, {1.f, .48f, .14f}, {1.f, .74f, .42f}},
        {V8, 1.5f, .35f, 1.05f, .5f, 0.f, 6.f, {.55f, .12f, .3f}, {1.f, .62f, .24f}, {1.f, .78f, .45f}}, {V8b, .5f, .3f, 1.f, .22f, 0.f, 6.f, {.42f, .13f, .2f}, {1.f, .62f, .22f}, {1.f, .8f, .48f}}, {V9, .55f, .25f, .95f, .2f, 0.f, 6.f, {.3f, .14f, .26f}, {1.f, .66f, .3f}, {1.f, .84f, .56f}}, {Leave, 2.6f, .2f, 1.1f, .8f, 0.f, 10.f, {.6f, .36f, .22f}, {1.f, .84f, .55f}, {1.f, .9f, .7f}}};
    FHvKey KeyAt(float T)
    {
        constexpr int32 N = UE_ARRAY_COUNT(HvKeys); if (T <= HvKeys[0].T) return HvKeys[0]; for (int32 I = 0; I + 1 < N; ++I) if (T < HvKeys[I + 1].T) { const FHvKey &P = HvKeys[I], &Q = HvKeys[I + 1]; const float U = HvE(HvSp(T, P.T, Q.T)); auto L = [U](float X, float Y) { return FMath::Lerp(X, Y, U); };
            return {T, L(P.Speed, Q.Speed), L(P.Twist, Q.Twist), L(P.Bright, Q.Bright), L(P.Rush, Q.Rush), L(P.Bolt, Q.Bolt), L(P.Core, Q.Core), FMath::Lerp(P.A, Q.A, U), FMath::Lerp(P.B, Q.B, U), FMath::Lerp(P.C, Q.C, U)}; }
        return HvKeys[N - 1];
    }
    FVector Bend(float X) { const float U = X / 30000.f, A = X / 8200.f; return FVector(X, 3600.f * U * U * FMath::Cos(A), 3600.f * U * U * FMath::Sin(A)); }   // (it winds away out of sight both ways)
    constexpr float HvFront = 17000.f, HvBehind = -5200.f, WinX = 1600.f, WinY = 900.f;
    const TCHAR* const HvWorlds[] = {TEXT("chult"), TEXT("temple"), TEXT("ship"), TEXT("phlegethos"), TEXT("feywild"), TEXT("city"), TEXT("cabin"), TEXT("desert"), TEXT("waterdeep")};
}
using namespace HomeVortexData;

AHomeVortex::AHomeVortex() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
void AHomeVortex::Cuts(TArray<float>& At) { At.Append({V1, V2, V3, V4, V4b, V5, V5b, V6, V6b, V7, V7b, V8, V8b, V9}); for (const auto& R : AHomeFilm::Rows()) if (R.From < 900.f) { At.Add(R.From); At.Add(R.To); } }

UMaterialInstanceDynamic* AHomeVortex::Mat(const TCHAR* Name)
{
    auto* B = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Art/Home/%s.%s"), Name, Name)); if (!B) { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING %s"), Name); return nullptr; } auto* M = UMaterialInstanceDynamic::Create(B, this); Kept.Add(M); return M;
}

AHomeVortex* AHomeVortex::Make(UWorld* World, const FVector& At, AActor* Setting)
{
    const double T0 = FPlatformTime::Seconds(); auto* V = World->SpawnActor<AHomeVortex>(At, FRotator::ZeroRotator); if (!V) return nullptr; V->Rand.Initialize(270101);
    auto Proc = [V](const TCHAR* Name) { auto* M = NewObject<UProceduralMeshComponent>(V, Name); M->SetupAttachment(V->RootComponent); M->SetMobility(EComponentMobility::Movable); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->bNeverDistanceCull = true; M->SetBoundsScale(3.f); M->RegisterComponent(); return M; };
    auto Tube = [](float R, float X0, float X1, int32 Rings, int32 Segs, float Flare)
    {
        FMapSurf S; for (int32 I = 0; I <= Rings; ++I) for (int32 J = 0; J <= Segs; ++J) { const float X = FMath::Lerp(X0, X1, float(I) / Rings), A = UE_TWO_PI * J / Segs, Rr = R * (1.f + Flare * FMath::Square(X / 30000.f)); S.Vert(Bend(X) + FVector(0, Rr * FMath::Cos(A), Rr * FMath::Sin(A)), FVector(0, -FMath::Cos(A), -FMath::Sin(A)), FVector2D(float(J) / Segs, X / 1000.f), FColor::White); }
        for (int32 I = 0; I < Rings; ++I) for (int32 J = 0; J < Segs; ++J) { const int32 A = I * (Segs + 1) + J; S.Quad(A, A + 1, A + Segs + 2, A + Segs + 1); } return S;
    };
    V->Throat = Proc(TEXT("HomeThroat")); { const FMapSurf S = Tube(2700.f, -30000.f, 30000.f, 120, 72, .2f); V->Throat->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); V->ThroatMat = V->Mat(TEXT("M_HomeThroat")); V->Throat->SetMaterial(0, V->ThroatMat);
        // (its two ends closed by the light it runs to)
        for (int32 K = 0; K < 2; ++K) { FMapSurf E; const float X = K ? 30000.f : -30000.f; const FVector C = Bend(X); const int32 M = E.Vert(C, FVector(K ? -1 : 1, 0, 0), {0.f, X / 1000.f}, FColor::White); for (int32 J = 0; J <= 48; ++J) { const float A = UE_TWO_PI * J / 48; E.Vert(C + FVector(0, 3400.f * FMath::Cos(A), 3400.f * FMath::Sin(A)), FVector(K ? -1 : 1, 0, 0), {float(J) / 48, X / 1000.f}, FColor::White); } for (int32 J = 0; J < 48; ++J) E.T.Append({M, M + 1 + J, M + 2 + J}); V->Throat->CreateMeshSection(1 + K, E.V, E.T, E.N, E.UV, E.C, E.Tan, false); V->Throat->SetMaterial(1 + K, V->ThroatMat); } }
    V->Veils = Proc(TEXT("HomeVeils")); V->VeilMat = V->Mat(TEXT("M_HomeVeil")); for (int32 K = 0; K < 2; ++K) { const FMapSurf S = Tube(K ? 620.f : 1350.f, -15000.f, 15000.f, 90, 56, 1.2f); V->Veils->CreateMeshSection(K, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); V->Veils->SetMaterial(K, V->VeilMat); } V->Veils->SetTranslucentSortPriority(1);
    // the ribbons: wide slow ones, and thin quick ones close to him
    for (int32 K = 0; K < 9; ++K) { FRibbon R; const bool bNear = K > 4; R.R = bNear ? V->Rand.FRandRange(34.f, 62.f) : V->Rand.FRandRange(95.f, 210.f); R.Turns = V->Rand.FRandRange(1.1f, 2.4f) * (bNear ? 1.5f : 1.f); R.Rate = V->Rand.FRandRange(1.1f, 2.2f) * (bNear ? 1.5f : 1.f); R.Ph = V->Rand.FRandRange(0.f, 6.28f); R.Half = bNear ? 230.f : V->Rand.FRandRange(520.f, 1100.f); R.Width = bNear ? V->Rand.FRandRange(4.f, 9.f) : V->Rand.FRandRange(18.f, 44.f); R.Lean = V->Rand.FRandRange(-.5f, .5f); V->Ribbons.Add(R); }
    constexpr int32 Ns = 180; TArray<int32> Ti; for (int32 K = 0; K < V->Ribbons.Num(); ++K) for (int32 I = 0; I <= Ns; ++I) for (int32 J = 0; J < 2; ++J) { V->Sv.Add(FVector::ZeroVector); V->Sn.Add(FVector::UpVector); V->Su.Add(FVector2D(I / 22.5f + K * 3.7f, J)); V->Sc.Add(FColor::Black); if (I < Ns && !J) { const int32 A = K * (Ns + 1) * 2 + I * 2; Ti.Append({A, A + 1, A + 3, A, A + 3, A + 2}); } }
    V->Silk = Proc(TEXT("HomeSilk")); V->Silk->SetBoundsScale(50.f); V->SilkMat = V->Mat(TEXT("M_HomeRibbon")); V->Silk->CreateMeshSection(0, V->Sv, Ti, V->Sn, V->Su, V->Sc, TArray<FProcMeshTangent>(), false); V->Silk->SetMaterial(0, V->SilkMat); V->Silk->SetTranslucentSortPriority(3);
    // the splinters
    TArray<UMaterialInstanceDynamic*> Glass; for (const TCHAR* W : HvWorlds) { auto* M = V->Mat(TEXT("M_HomeShard")); const FString N = FString(TEXT("T_Home_")) + W; auto* T = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Art/Home/%s.%s"), *N, *N)); if (!T) { ++V->Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING %s"), *N); } else if (M) M->SetTextureParameterValue(TEXT("Tex"), T); if (M) M->SetScalarParameterValue(TEXT("Seed"), Glass.Num() * 3.1f); Glass.Add(M); }
    for (int32 K = 0; K < 84; ++K)
    {
        const int32 N = V->Rand.RandRange(4, 7); const float R = 70.f + 380.f * FMath::Pow(V->Rand.FRand(), 2.f); TArray<FVector2D> P; const float A0 = V->Rand.FRandRange(0.f, 6.28f); for (int32 I = 0; I < N; ++I) { const float A = A0 + UE_TWO_PI * (I + V->Rand.FRandRange(-.33f, .33f)) / N, D = V->Rand.FRandRange(.5f, 1.f); P.Add({D * FMath::Cos(A) * 1.35f, D * FMath::Sin(A) * .85f}); }
        TArray<FVector> Vv, Nn; TArray<FVector2D> U0, U1, U2; TArray<int32> T; TArray<FLinearColor> C; auto Put = [&](const FVector2D& Q, float E) { Vv.Add(FVector(0, Q.X * R, Q.Y * R)); Nn.Add(FVector::ForwardVector); U0.Add({.5 + Q.X * .36, .5 - Q.Y * .56}); U1.Add({E, 0}); C.Add(FLinearColor::White); }; Put({0, 0}, 0.f); for (const FVector2D& Q : P) Put(Q * .86, .55f); for (const FVector2D& Q : P) Put(Q, 1.f);
        for (int32 I = 0; I < N; ++I) { const int32 J = (I + 1) % N; T.Append({0, 1 + I, 1 + J, 1 + I, 1 + N + I, 1 + N + J, 1 + I, 1 + N + J, 1 + J}); }
        auto* M = Proc(nullptr); M->CreateMeshSection_LinearColor(0, Vv, T, Nn, U0, U1, U2, U2, C, TArray<FProcMeshTangent>(), false, false); M->SetMaterial(0, Glass[K % Glass.Num()]); FShard S; S.C = M; S.R = R; S.Pace = V->Rand.FRandRange(.85f, 1.2f); S.Spin = FRotator(V->Rand.FRandRange(-1.f, 1.f), V->Rand.FRandRange(-1.f, 1.f), V->Rand.FRandRange(-1.f, 1.f)) * 20.f; V->Lane(S); S.P.X = V->Rand.FRandRange(HvBehind, HvFront); V->Shards.Add(S);
    }
    V->Window = Proc(TEXT("HomeWindow")); { FMapSurf S; const FVector N(-1, 0, 0); S.Vert({0, -WinX, WinY}, N, {0, 0}, FColor::White); S.Vert({0, WinX, WinY}, N, {1, 0}, FColor::White); S.Vert({0, WinX, -WinY}, N, {1, 1}, FColor::White); S.Vert({0, -WinX, -WinY}, N, {0, 1}, FColor::White); S.Quad(0, 1, 2, 3); V->Window->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); V->WindowMat = V->Mat(TEXT("M_HomeWindow")); V->Window->SetMaterial(0, V->WindowMat); V->Window->SetVisibility(false); V->Window->SetTranslucentSortPriority(2); }
    V->Warp = V->Mat(TEXT("M_HomeWarp")); V->Light.Init(V, V->RootComponent, FVector::ZeroVector, 1100);
    for (int32 K = 0; K < 3; ++K) { auto* L = NewObject<UPointLightComponent>(V); L->SetupAttachment(V->RootComponent); L->SetMobility(EComponentMobility::Movable); L->SetIntensityUnits(ELightUnits::Candelas); L->SetAttenuationRadius(700.f); L->SetSourceRadius(18.f); L->SetCastShadows(K == 0); L->RegisterComponent(); V->Lamps.Add(L); }
    if (Setting) V->Sun = Setting->FindComponentByClass<UDirectionalLightComponent>();
    UE_LOG(LogTemp, Display, TEXT("CHUCK_HOME_VORTEX shards=%d ribbons=%d missing=%d seconds=%.2f"), V->Shards.Num(), V->Ribbons.Num(), V->Missing, FPlatformTime::Seconds() - T0); return V;
}

void AHomeVortex::Show(bool bIn) { if (bIn == bShown) return; bShown = bIn; RootComponent->SetVisibility(bIn, true); if (bIn) Window->SetVisibility(false); }

void AHomeVortex::Lane(FShard& S)
{
    const float A = Rand.FRandRange(0.f, UE_TWO_PI), D = S.R + 210.f + 1150.f * FMath::Pow(Rand.FRand(), 1.3f); S.P.Y = D * FMath::Cos(A); S.P.Z = D * FMath::Sin(A);
    if (S.C) S.C->SetRelativeRotation(FRotator(Rand.FRandRange(-38.f, 38.f), Rand.FRandRange(-48.f, 48.f), Rand.FRandRange(-60.f, 60.f)));
}

// ---------------------------------------------------------------------------- him
void AHomeVortex::Him(float T, FVector& At, FRotator& Turn, bool& bFlail, float& Pace) const
{
    const float Calm = HvE(HvSp(T, V8, V8b)); At = GetActorLocation() + FVector(22.f * FMath::Sin(T * .8f), 26.f * FMath::Sin(T * .63f), 18.f * FMath::Sin(T * 1.1f)) * (1.f - .6f * Calm); const float W1 = FMath::Sin(T * .9f), W2 = FMath::Sin(T * 1.37f + 1.f); bFlail = true; Pace = .55f;
    if (T < V2) { const float S = T - V1, Over = 1.f - HvE(HvSp(S, .3f, 2.8f)); At += FVector(-60.f * Over, 0, 90.f * Over); Turn = (FQuat(FVector::RightVector, -Over * 2.6f * UE_TWO_PI) * FRotator(-62.f + 8.f * W1, 18.f * W2, 22.f * W1).Quaternion()).Rotator(); Pace = .8f; }
    else if (T < V3) { Turn = FRotator(-26.f + 5.f * W1, 10.f - 22.f * HvSp(T, V2, V3), 14.f * W2); bFlail = false; Pace = .45f; }                 // his face: drawn forward into it, turning
    else if (T < V4) { Turn = FRotator(-74.f + 6.f * W1, 0.f, 16.f * W2); bFlail = false; Pace = .4f; }                         // straight at the rent
    else if (T < V4b) { Turn = FRotator(-48.f + 14.f * W1, 0.f, 30.f * W2 + 200.f * HvE(HvSp(T, V4, V4b))); Pace = .9f; }
    else if (T < V5) Turn = FRotator(-70.f + 7.f * W1, 0.f, 24.f * W2);
    else if (T < V5b) { Turn = FRotator(-40.f, 8.f * W1, -12.f + 8.f * W2); bFlail = false; Pace = .3f; }                                    // his paw, slow
    else if (T < V6) { Turn = FRotator(-16.f + 4.f * W1, -14.f + 8.f * W2, 7.f * W2); bFlail = false; Pace = .3f; }
    else if (T < V6b) { Turn = (FQuat(FVector::RightVector, -(T - V6) * 3.1f) * FRotator(-40.f, 0.f, 40.f * W1).Quaternion()).Rotator(); Pace = .9f; }   // tiny, over and over
    else if (T < V7) { Turn = FRotator(-72.f + 8.f * W1, 0.f, 30.f * W2); Pace = .7f; }
    else if (T < V8) { Turn = FRotator(-58.f + 6.f * W1, 0.f, 18.f * W2); Pace = .6f; }
    else if (T < V8b) { Turn = FRotator(FMath::Lerp(-44.f, -12.f, Calm) + 3.f * W1, 0.f, 5.f * W2); bFlail = false; Pace = .22f; }   // let down gently, upright
    else if (T < V9) { Turn = FRotator(24.f + 3.f * W1, 4.f * W2, 5.f * W1); bFlail = false; Pace = .16f; }                        // lying back in it, at rest
    else { Turn = FRotator(FMath::Lerp(-30.f, -58.f, HvE(HvSp(T, V9, Out))) + 3.f * W1, 0.f, 6.f * W2); bFlail = false; Pace = .25f; }
}

// ---------------------------------------------------------------------------- the lens
AHomeVortex::FLens AHomeVortex::Lens(float T, const FVector& B, const FVector& Head, const FVector& Hand) const
{
    FLens L; const float Hit_ = Pulse(T, 3.2f); auto U = [T](float A, float Z) { return HvSp(T, A, Z); }; auto Orbit = [&](float Az, float El, float D) { Az = FMath::DegreesToRadians(Az); El = FMath::DegreesToRadians(El); return B + FVector(FMath::Cos(Az) * FMath::Cos(El), FMath::Sin(Az) * FMath::Cos(El), FMath::Sin(El)) * D; };
    L.Twist = .35f; L.Zoom = .05f; L.Chroma = .006f; L.Ripple = .1f;
    if (T < V2)      // out of the white: he drops away from the lens, down it
    { const float K = U(V1, V2), E = 1.f - FMath::Pow(1.f - K, 3.f); L.At = B + FMath::Lerp(FVector(-120, -46, 40), FVector(-560, -150, 210), double(E)); L.To = B + FVector(FMath::Lerp(60.f, 900.f, E), 0, 0); L.Focal = FMath::Lerp(16.f, 21.f, K); L.Stop = 9.f; L.Roll = FMath::Lerp(-38.f, 9.f, E); L.Twist = FMath::Lerp(1.5f, .4f, E); L.Zoom = FMath::Lerp(.3f, .06f, K); L.Chroma = .014f; }
    else if (T < V3) // his face, the whole of it running away behind him
    { const float K = U(V2, V3); L.At = Head + FMath::Lerp(FVector(98, -44, -12), FVector(70, 18, 2), double(HvE(K))); L.To = Head + FVector(0, 0, FMath::Lerp(-6.f, 1.f, K)); L.Focal = FMath::Lerp(34.f, 46.f, K); L.Stop = 2.2f; L.Roll = FMath::Lerp(-14.f, 7.f, HvE(K)); L.Twist = .55f; }
    else if (T < V4) // over him, past him, into the first rent
    { const float K = U(V3, Bar(-4)), E = K * K * (1.7f - .7f * K); const FVector W = GetActorLocation() + FVector(4200, 0, 0), End = W - FVector(WinX * 22.f / 18.f, 0, 0); L.At = FMath::Lerp(B + FVector(-250, -70, 62), End, double(E)); L.To = FMath::Lerp(B + FVector(1500, 30, 0), W, double(HvE(K * 1.4f))); if (K > .7f) L.To.Y = FMath::Lerp(L.To.Y, L.At.Y, double(HvSp(K, .7f, .98f))), L.To.Z = FMath::Lerp(L.To.Z, L.At.Z, double(HvSp(K, .7f, .98f))); L.Focal = 22.f; L.Stop = 11.f; L.Focus = float(FVector::Dist(L.At, W)) * FMath::Lerp(.1f, 1.f, K); L.Roll = -11.f * (1.f - HvE(K)); L.Zoom = .1f * (1.f - K); L.Twist = .7f * (1.f - HvE(K * 1.05f)); L.Chroma = .012f * (1.f - K); L.Ripple = 0.f; }
    else if (T < V4b) // the hit: round him, fast, then hanging
    { const float K = U(V4, V4b), E = 1.f - FMath::Pow(1.f - K, 2.6f); L.At = Orbit(FMath::Lerp(-170.f, 62.f, E), FMath::Lerp(-24.f, 14.f, E), FMath::Lerp(330.f, 165.f, E)); L.To = B; L.Focal = 26.f; L.Stop = 3.2f; L.Roll = FMath::Lerp(30.f, -8.f, E); L.Twist = .6f + .9f * (1.f - E); L.Zoom = .06f + .22f * Hit_; L.Chroma = .008f + .02f * Hit_; L.Ripple = Hit_; }
    else if (T < V5)  // and away down it beside him
    { const float K = U(V4b, Bar(2)); L.At = B + FMath::Lerp(FVector(210, -190, -46), FVector(-190, -215, 30), double(HvE(K))); L.To = B + FVector(FMath::Lerp(0.f, 140.f, K), 20, 0); L.Focal = FMath::Lerp(30.f, 20.f, K); L.Stop = 4.5f; L.Roll = FMath::Lerp(8.f, -16.f, K); L.Zoom = .05f + .16f * K * K; L.Twist = .5f; }
    else if (T < V5b) // his face from beside, the light of it on him, the sparks going by
    { const float K = U(V5, V5b); L.At = Head + FMath::Lerp(FVector(6, -78, 9), FVector(34, -66, 3), double(K)); L.To = Head + FMath::Lerp(FVector(16, 0, 3), FVector(6, 0, 5), double(K)); L.Focal = FMath::Lerp(40.f, 46.f, K); L.Stop = 2.f; L.Roll = FMath::Lerp(9.f, -2.f, K); L.Twist = .3f; L.Chroma = .006f; }
    else if (T < V6)  // his eyes; then the lens falls back from him
    { const float K = U(V5b, Bar(10)), E = FMath::Pow(K, 2.4f); L.At = Head + FMath::Lerp(FVector(60, -18, 7), FVector(330, -60, -40), double(E)); L.To = Head + FVector(0, 0, 7.f - 17.f * E); L.Focal = FMath::Lerp(52.f, 20.f, E); L.Stop = FMath::Lerp(1.8f, 5.f, E); L.Roll = FMath::Lerp(-4.f, 12.f, E); L.Zoom = .04f + .2f * E; L.Twist = .3f + .6f * E; }
    else if (T < V6b) // the whole storm, and him in it
    { const float K = U(V6, V6b); L.At = B + FMath::Lerp(FVector(-760, -250, 170), FVector(-420, 150, 150), double(HvE(K))); L.To = B + FVector(FMath::Lerp(200.f, 420.f, K), 0, 0); L.Focal = 18.f; L.Stop = 14.f; L.Roll = FMath::Lerp(24.f, -20.f, K); L.Twist = 1.2f; L.Zoom = .08f + .2f * Hit_; L.Chroma = .008f + .016f * Hit_; L.Ripple = .7f * Hit_; }
    else if (T < V7)  // beside him, the worlds going by between
    { const float K = U(V6b, Bar(18)); L.At = B + FMath::Lerp(FVector(60, -400, -60), FVector(-40, -330, 70), double(K)); L.To = B + FVector(20, 0, 0); L.Focal = 40.f; L.Stop = 2.6f; L.Roll = FMath::Lerp(-9.f, 6.f, K); L.Zoom = .07f; }
    else if (T < V7b) // ahead of him, nothing but speed; then he is there, against the light
    { const float K = U(V7, V7b), E = FMath::Pow(K, .55f); L.At = B + FMath::Lerp(FVector(-2600, 260, 120), FVector(-210, -58, -58), double(E)); L.To = B + FVector(260, 0, 26); L.Focal = FMath::Lerp(15.f, 26.f, E); L.Stop = 5.f; L.Roll = FMath::Lerp(70.f, 6.f, E); L.Zoom = .34f * (1.f - E) + .08f; L.Twist = 1.4f * (1.f - E) + .3f; L.Chroma = .02f; }
    else if (T < V8)  // through the middle of it
    { const float K = U(V7b, Bar(22)); L.At = Orbit(FMath::Lerp(150.f, 20.f, HvE(K)), FMath::Lerp(-30.f, -6.f, K), FMath::Lerp(150.f, 120.f, K)); L.To = FMath::Lerp(B, Head, double(K)); L.Focal = 30.f; L.Stop = 3.f; L.Roll = FMath::Lerp(-26.f, 10.f, K); L.Zoom = .1f + .22f * K * K; L.Twist = .6f; L.Chroma = .012f; }
    else if (T < V8b) // the last hit: it lets go of him
    { const float K = U(V8, V8b), E = 1.f - FMath::Square(1.f - K); L.At = B + FMath::Lerp(FVector(190, -60, -78), FVector(232, 46, -34), double(E)); L.To = B + FVector(0, 0, 8); L.Focal = FMath::Lerp(25.f, 32.f, E); L.Stop = 3.2f; L.Roll = FMath::Lerp(-9.f, 0.f, E); L.Zoom = .02f + .2f * Hit_; L.Twist = .5f * (1.f - E) + .12f; L.Chroma = .004f + .012f * Hit_; L.Ripple = .8f * Hit_; }
    else if (T < V9)  // down on him from above, turning, at the eye of it
    { const float K = U(V8b, V9); L.At = B + FVector(FMath::Lerp(150.f, 420.f, HvE(K)), 8, 22); L.To = B + FVector(0, 0, 4); L.Focal = FMath::Lerp(34.f, 28.f, K); L.Stop = 4.f; L.Roll = FMath::Lerp(-36.f, 34.f, K); L.Twist = .3f; L.Zoom = .015f; L.Chroma = .003f; L.Ripple = 0.f; }
    else              // over his shoulder: the harbour
    { const float K = U(V9, Out); L.At = B + FMath::Lerp(FVector(-215, 62, 34), FVector(-330, 20, 26), double(HvE(K))); L.To = B + FVector(4000, FMath::Lerp(-500.f, 0.f, HvE(K)), FMath::Lerp(160.f, 0.f, HvE(K))); L.Focal = 24.f; L.Stop = 8.f; L.Roll = 5.f * (1.f - HvE(K)); L.Twist = .12f; L.Zoom = .01f + .12f * K * K * K; L.Chroma = .003f; L.Ripple = 0.f; }
    L.Gain = 1.f + .4f * Pulse(T, 10.f); if (L.Focus <= 0.f) L.Focus = float(FVector::Dist(L.At, T < V3 || (T >= V5b && T < V6) ? Head : B));
    // (the hand that holds it)
    const float Sh = (T < V8 ? 1.f : .25f) * FMath::Clamp(26.f / L.Focal, .35f, 1.5f); L.At += FVector(FMath::Sin(T * 7.1f), FMath::Sin(T * 5.3f + 1.f), FMath::Sin(T * 6.3f + 2.f)) * 1.6f * Sh + FVector(FMath::Sin(T * 61.f), FMath::Sin(T * 53.f), FMath::Sin(T * 71.f)) * (T < V8 ? 5.f * Hit_ : 1.5f * Hit_); return L;
}

void AHomeVortex::SetWarp(const FLens& L, const FVector2D& Centre, float Aspect)
{
    if (!Warp) return; Warp->SetVectorParameterValue(TEXT("Centre"), FLinearColor(Centre.X, Centre.Y, 0, 0)); auto S = [this](const TCHAR* N, float V) { Warp->SetScalarParameterValue(N, V); }; S(TEXT("Aspect"), Aspect); S(TEXT("Twist"), L.Twist * .3f); S(TEXT("Zoom"), L.Zoom); S(TEXT("Chroma"), L.Chroma); S(TEXT("Ripple"), L.Ripple); S(TEXT("Phase"), Phase);
}

// ---------------------------------------------------------------------------- all round him
void AHomeVortex::Silks(float T, const FVector& Body, const FVector& Eye, float Close)
{
    const FHvKey K = KeyAt(T); constexpr int32 Ns = 180; const int32 N = Ribbons.Num(); const float Calm = HvE(HvSp(T, V8, V8b)), Gone = HvE(HvSp(T, V9 + .8f, Out)); const FVector E = Eye - GetActorLocation(), B = Body - GetActorLocation(); const float Db = FMath::Clamp(float(FVector::Dist(E, B)), 60.f, 420.f);
    for (int32 I = 0; I < N; ++I)
    {
        const FRibbon& R = Ribbons[I]; const float Sp = FMath::Lerp(1.f, .3f, Calm), Rad = R.R * FMath::Lerp(1.f, I > 4 ? 1.25f : .8f, Calm) * (1.f + .12f * FMath::Sin(T * 1.7f + R.Ph)) * (1.f + 2.2f * Gone); const FLinearColor C = FMath::Lerp(I % 3 == 0 ? K.A * 1.6f : K.B, I % 3 == 1 ? K.C : K.B, .35f);
        for (int32 J = 0; J <= Ns; ++J)
        {
            const float S = float(J) / Ns * 2.f - 1.f, Env = FMath::Pow(FMath::Max(0.f, 1.f - S * S), .8f), A = S * R.Turns * PI + Phase * R.Rate * .75f * Sp + R.Ph + .5f * FMath::Sin(S * 3.f + T * .9f + R.Ph), Rr = Rad * (.62f + .9f * S * S + .18f * FMath::Sin(S * 7.f + T * 1.9f + I)); const FVector Ra(0, FMath::Cos(A), FMath::Sin(A)), Ta(0, -FMath::Sin(A), FMath::Cos(A));
            const FVector P = B + FVector(S * R.Half + 30.f * FMath::Sin(T + I), 0, 0) + Ra * Rr + FVector(0, 0, R.Lean * 60.f * S), W = (Ra * FMath::Cos(S * 3.f + T * .8f + I) + FVector(1, 0, 0) * FMath::Sin(S * 3.f + T * .8f + I) + Ta * .2f).GetSafeNormal() * R.Width * (.4f + .6f * Env); const int32 V = (I * (Ns + 1) + J) * 2; Sv[V] = P - W; Sv[V + 1] = P + W;
            const float D = float(FVector::Dist(P, E)), Al = Env * (1.f - Gone) * FMath::Clamp((D - (Close < 1.f ? 1.05f : .42f) * Db) / (.4f * Db), 0.f, 1.f) * (I > 4 ? .9f : .75f) * Close; const FColor Cc = FLinearColor(FMath::Min(C.R, 1.f), FMath::Min(C.G, 1.f), FMath::Min(C.B, 1.f), Al).QuantizeRound(); Sc[V] = Cc; Sc[V + 1] = Cc;
        }
    }
    Silk->UpdateMeshSection(0, Sv, Sn, Su, Sc, TArray<FProcMeshTangent>()); if (SilkMat) SilkMat->SetScalarParameterValue(TEXT("Phase"), Phase);
}

void AHomeVortex::Sparks(float T, const FVector& Body, const FVector& Eye, float Speed, float Calm, float Bolt)
{
    const FHvKey K = KeyAt(T); const FVector B = Body - GetActorLocation(); Light.Begin(Eye - GetActorLocation());
    // drawn off him, and away behind, winding as they go; in the calm they rise round him instead
    for (int32 J = 0; J < 260; ++J)
    {
        const float Pd = .7f + 1.1f * HvRn(J, 1.f), F = FMath::Frac(T / Pd + HvRn(J, 2.f)), A = UE_TWO_PI * HvRn(J, 3.f) + F * (2.5f + 3.f * HvRn(J, 4.f)), R = 7.f + 16.f * HvRn(J, 5.f) + F * (26.f + 90.f * HvRn(J, 6.f)); const float Back = FMath::Lerp(420.f, 40.f, Calm) * F * F; const FVector P = B + FVector(-Back + 34.f * (HvRn(J, 7.f) - .5f), R * FMath::Cos(A), R * FMath::Sin(A) + Calm * 50.f * F), Q = P + FVector(-Back * .06f - 1.f, -3.f * FMath::Sin(A), 3.f * FMath::Cos(A)) * (1.f - Calm);
        const FLinearColor C = J % 3 ? K.C : K.B; const float Al = FMath::Sin(PI * F) * (.35f + .5f * HvRn(J, 8.f)), S = .35f + 1.1f * FMath::Pow(HvRn(J, 9.f), 4.f); if (Calm > .6f) Light.Dot(P, S * 1.3f, C, Al); else Light.Streak(P, Q, S, C, Al);
    }
    // the rush of it: streaks going by
    for (int32 J = 0; J < 260; ++J)
    {
        const float A = UE_TWO_PI * HvRn(J, 11.f) + Phase * .12f, R = 130.f + 1900.f * FMath::Square(HvRn(J, 12.f)), L = 15000.f, X = HvFront * .6f - FMath::Fmod(HvRn(J, 13.f) * L + Phase * 1400.f * (.7f + .6f * HvRn(J, 14.f)), L); const FVector P(X, R * FMath::Cos(A), R * FMath::Sin(A)); const float Ln = FMath::Clamp(Speed * 46.f, 4.f, 420.f) * (.4f + HvRn(J, 15.f)); const float Al = FMath::Clamp((HvFront * .6f - X) / 3000.f, 0.f, 1.f) * (.1f + .34f * HvRn(J, 16.f)) * FMath::Clamp((float(FVector::Dist(P, Eye - GetActorLocation())) - 500.f) / 700.f, 0.f, 1.f); Light.Streak(P, P + FVector(Ln, 0, 0), 1.1f + R * .0016f, J % 4 ? K.B : K.C, Al);
    }
    // lightning: forks that run along the walls and, near him, past him
    if (Bolt > .05f) for (int32 J = 0; J < 4; ++J)
    {
        const float Pd = .55f + .5f * HvRn(J, 21.f), N = FMath::FloorToFloat(T / Pd + J * .37f), F = FMath::Frac(T / Pd + J * .37f); if (HvRn(N, 22.f + J) > Bolt * .8f || F > .34f) continue; const float Al = (F < .05f || (F > .11f && F < .17f) ? 1.f : .4f) * (1.f - F / .34f); FVector P(HvRn(N, 23.f + J) * 1800.f - 300.f, 0, 0); const float A0 = UE_TWO_PI * HvRn(N, 24.f + J), R0 = 260.f + 500.f * HvRn(N, 25.f + J); P.Y = R0 * FMath::Cos(A0); P.Z = R0 * FMath::Sin(A0); const FVector Dir = FVector(HvRn(N, 26.f) - .3f, -FMath::Sin(A0) * 1.3f, FMath::Cos(A0) * 1.3f).GetSafeNormal();
        for (int32 S = 0; S < 15; ++S) { const FVector Q = P + Dir * 62.f + FVector(HvRn(N + S, 27.f) - .5f, HvRn(N + S, 28.f) - .5f, HvRn(N + S, 29.f) - .5f) * 92.f; Light.Streak(P, Q, 1.5f, FLinearColor(.92f, .94f, 1.f), Al); Light.Streak(P, Q, 11.f, K.B, Al * .4f); if (S % 4 == 2) Light.Streak(Q, Q + FVector(HvRn(N + S, 30.f) - .5f, HvRn(N + S, 31.f) - .5f, HvRn(N + S, 32.f) - .5f) * 190.f, 1.f, FLinearColor(.8f, .85f, 1.f), Al * .6f); P = Q; }
    }
    // each hit of the song: a ring of light bursting off him
    for (const float H : HvHits) { const float S = T - H; if (S < 0.f || S > 1.1f) continue; const float R = 30.f + 1500.f * (1.f - FMath::Exp(-S * 2.2f)), Al = FMath::Square(1.f - S / 1.1f); for (int32 J = 0; J < 60; ++J) { const float A0 = UE_TWO_PI * J / 60, A1 = UE_TWO_PI * (J + 1) / 60; const FVector P0 = B + FVector(-S * 300.f, R * FMath::Cos(A0), R * FMath::Sin(A0)), P1 = B + FVector(-S * 300.f, R * FMath::Cos(A1), R * FMath::Sin(A1)); Light.Streak(P0, P1, 5.f + R * .035f, K.C, Al * .5f); } Light.Dot(B, 130.f + 260.f * S, K.C, .5f * Al * Al); }
    Light.End();
}

void AHomeVortex::Stage(float T, float Dt, const FVector& Eye, AHomeFilm* Films)
{
    const FHvKey K = KeyAt(T); const float Hit_ = Pulse(T, 2.4f), Speed = K.Speed * (1.f + 1.6f * Pulse(T, 3.4f) * (T < V8 ? 1.f : .5f)), Calm = HvE(HvSp(T, V8, V8b)); Phase += Dt * Speed * .5f; const FVector C = GetActorLocation(); FVector B; FRotator R; bool bF; float Pc; Him(T, B, R, bF, Pc);
    if (ThroatMat) { auto S = [&](const TCHAR* N, float V) { ThroatMat->SetScalarParameterValue(N, V); }; S(TEXT("Phase"), Phase); S(TEXT("Twist"), K.Twist); S(TEXT("Bright"), K.Bright * (1.f + .55f * Hit_)); S(TEXT("Rush"), K.Rush); S(TEXT("Bolt"), K.Bolt); S(TEXT("Core"), K.Core); ThroatMat->SetVectorParameterValue(TEXT("ColA"), K.A); ThroatMat->SetVectorParameterValue(TEXT("ColB"), K.B); ThroatMat->SetVectorParameterValue(TEXT("ColC"), K.C); }
    if (VeilMat) { VeilMat->SetScalarParameterValue(TEXT("Phase"), Phase); VeilMat->SetScalarParameterValue(TEXT("Twist"), K.Twist); VeilMat->SetScalarParameterValue(TEXT("Bright"), (.75f + .6f * Hit_) * (1.f - .35f * Calm)); VeilMat->SetVectorParameterValue(TEXT("ColA"), K.A); VeilMat->SetVectorParameterValue(TEXT("ColB"), K.B); VeilMat->SetVectorParameterValue(TEXT("ColC"), K.C); }
    for (FShard& S : Shards)
    {
        S.P.X -= Speed * 1150.f * S.Pace * Dt; if (S.P.X < HvBehind) { S.P.X += HvFront - HvBehind; Lane(S); } const float Sw = Phase * .06f; const FVector P = Bend(float(S.P.X)) + FVector(0, S.P.Y * FMath::Cos(Sw) - S.P.Z * FMath::Sin(Sw), S.P.Y * FMath::Sin(Sw) + S.P.Z * FMath::Cos(Sw)); const float D = float(FVector::Dist(P + C, Eye));
        S.C->SetRelativeLocation(P); S.C->AddLocalRotation(S.Spin * Dt * FMath::Lerp(1.f, .4f, Calm)); S.C->SetRelativeScale3D(FVector(FMath::Clamp((HvFront - float(S.P.X)) / 4000.f, .01f, 1.f) * FMath::Clamp((D - S.R * .6f) / (S.R + 60.f), .01f, 1.f) * (T > V9 ? 1.f - HvE(HvSp(T, V9, V9 + 1.5f)) * .99f : 1.f)));
    }
    Silks(T, B, Eye, (T >= V2 && T < V3) || (T >= V5 && T < V6) ? .7f : 1.f); Sparks(T, B, Eye, Speed, Calm, K.Bolt);
    // a rent ahead with a real place in it
    const bool bFirst = T >= V3 && T < V4, bHome = T >= V9; if (Window->IsVisible() != (bFirst || bHome)) { Window->SetVisibility(bFirst || bHome); if (Films && WindowMat) if (UMediaTexture* Tx = Films->Texture(AHomeFilm::Find(bFirst ? TEXT("chult") : TEXT("waterdeep")))) WindowMat->SetTextureParameterValue(TEXT("Tex"), Tx); }
    if (bFirst || bHome) { const float U = bFirst ? HvSp(T, V3, Bar(-4)) : HvSp(T, V9, Out); const float X = bFirst ? 4200.f : FMath::Lerp(9500.f, 1000.f, U * U * (1.6f - .6f * U)); Window->SetRelativeLocation(FVector(X, 0, 0)); if (WindowMat) { WindowMat->SetScalarParameterValue(TEXT("Open"), bFirst ? .05f + .9f * FMath::Pow(HvE(U / .94f), 1.3f) + .9f * HvE(HvSp(U, .9f, 1.f)) : .1f + .85f * FMath::Pow(U, 1.2f)); WindowMat->SetScalarParameterValue(TEXT("Gain"), bFirst ? 1.3f : 1.7f); } }
    // the light on him: the two colours from either side, turning; the far light from ahead
    const float Sp = T * 1.3f; for (int32 I = 0; I < Lamps.Num(); ++I) { const float A = Sp * (I == 1 ? -.7f : 1.f) + I * 2.3f; const FVector O = I == 2 ? FVector(150, -40 + 30 * FMath::Sin(Sp), 60) : FVector(-30 + 40 * FMath::Sin(Sp * .6f + I), 130 * FMath::Cos(A), 130 * FMath::Sin(A)); Lamps[I]->SetRelativeLocation(B - C + O); Lamps[I]->SetLightColor(FMath::Lerp((I == 0 ? K.B : I == 1 ? K.A * 1.4f : K.C).GetClamped(), FLinearColor::White, I == 1 ? .42f : .5f)); Lamps[I]->SetIntensity((I == 2 ? 5.f + 5.f * Calm : 13.f) * (1.f + 1.1f * Hit_)); }
    if (Sun) { Sun->SetWorldRotation(FRotator(-22.f, 168.f, 0.f)); Sun->SetIntensity(1.2f + 2.6f * Calm); Sun->SetLightColor(K.C.GetClamped()); }
}
