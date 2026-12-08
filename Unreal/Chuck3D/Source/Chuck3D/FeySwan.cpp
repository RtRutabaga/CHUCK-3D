#include "FeySwan.h"
#include "FeyMesh.h"
#include "ProceduralMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInterface.h"

namespace
{
    FColor Col(float R, float G, float B, float A = 0.f) { return FLinearColor(R, G, B, A).ToFColor(false); }
    const FColor White = Col(.93f, .93f, .9f, .015f), Shade = Col(.8f, .8f, .8f, .015f), Under = Col(.84f, .85f, .86f, .015f);
    const FColor Bill = Col(.86f, .3f, .04f, .05f), Black = Col(.025f, .025f, .025f), Foot = Col(.06f, .06f, .065f);

    // A closed smooth loft through rings of points (each ring closed round; the same count in every ring), capped at either end
    // with a point on its axis. Normals are the faces' summed, turned away from each ring's middle.
    void Loft(FMapSurf& S, const TArray<TArray<FVector>>& Rings, const FColor& Cl, bool bCap0 = true, bool bCap1 = true)
    {
        const int32 Nr = Rings.Num(), Na = Rings[0].Num(), B = S.V.Num();
        TArray<FVector> Mid; for (const TArray<FVector>& R : Rings) { FVector M = FVector::ZeroVector; for (const FVector& P : R) M += P; Mid.Add(M / Na); }
        TArray<FVector> Nrm; Nrm.Init(FVector::ZeroVector, Nr * Na);
        auto Ix = [&](int32 I, int32 J) { return I * Na + (J + Na) % Na; };
        auto P = [&](int32 I, int32 J) { return Rings[I][(J + Na) % Na]; };
        for (int32 I = 0; I + 1 < Nr; ++I)
            for (int32 J = 0; J < Na; ++J)
            {
                FVector Fn = FVector::CrossProduct(P(I + 1, J) - P(I, J), P(I, J + 1) - P(I, J));
                const FVector Out = (P(I, J) + P(I + 1, J + 1)) * .5f - (Mid[I] + Mid[I + 1]) * .5f;
                if (FVector::DotProduct(Fn, Out) < 0.f) Fn = -Fn;
                for (const int32 K : {Ix(I, J), Ix(I + 1, J), Ix(I, J + 1), Ix(I + 1, J + 1)}) Nrm[K] += Fn;
            }
        for (int32 I = 0; I < Nr; ++I) for (int32 J = 0; J < Na; ++J) S.Vert(Rings[I][J], Nrm[Ix(I, J)].GetSafeNormal(), FVector2D(float(J) / Na, float(I) / Nr), Cl);
        for (int32 I = 0; I + 1 < Nr; ++I)
            for (int32 J = 0; J < Na; ++J)
            {
                const int32 A = B + Ix(I, J), A1 = B + Ix(I, J + 1), C = B + Ix(I + 1, J), C1 = B + Ix(I + 1, J + 1);
                const FVector Out = (S.V[A] + S.V[C1]) * .5f - (Mid[I] + Mid[I + 1]) * .5f;
                S.TriFacing(A, C, C1, Out); S.TriFacing(A, C1, A1, Out);
            }
        for (const int32 E : {0, 1})
        {
            if (E == 0 ? !bCap0 : !bCap1) continue;
            const int32 I = E ? Nr - 1 : 0, In = E ? Nr - 2 : 1;
            const FVector Ax = (Mid[I] - Mid[In]).GetSafeNormal();
            const int32 Tip = S.Vert(Mid[I] + Ax * .6f, Ax, FVector2D::ZeroVector, Cl);
            for (int32 J = 0; J < Na; ++J) S.TriFacing(Tip, B + Ix(I, J), B + Ix(I, J + 1), Ax);
        }
    }

    // Rings round a path (centres C, half widths W, half heights H): ellipses across the path, flattened on top, deeper below.
    void Tube(FMapSurf& S, TArrayView<const FVector> C, TArrayView<const float> W, TArrayView<const float> H, const FColor& Cl, int32 Na = 16, float Belly = 1.f)
    {
        TArray<TArray<FVector>> Rings;
        for (int32 I = 0; I < C.Num(); ++I)
        {
            const FVector T = (C[FMath::Min(I + 1, C.Num() - 1)] - C[FMath::Max(I - 1, 0)]).GetSafeNormal();
            const FVector Rt = FVector::CrossProduct(FVector::UpVector, T).GetSafeNormal(), Up = FVector::CrossProduct(T, Rt).GetSafeNormal();
            TArray<FVector>& R = Rings.AddDefaulted_GetRef();
            for (int32 J = 0; J < Na; ++J)
            {
                const float A = 2.f * PI * J / Na, Cs = FMath::Cos(A), Sn = FMath::Sin(A);
                R.Add(C[I] + Rt * (W[I] * Cs) + Up * (H[I] * Sn * (Sn < 0.f ? Belly : 1.f)));
            }
        }
        Loft(S, Rings, Cl);
    }

    // One feather: a vane from Root along Dir (in the wing's plane, whose upper side is Up), Len long and Wid wide, its shaft
    // a little raised, drooping toward the tip; two-sided (the upper side Cl, the under side Cu). Slot narrows the outer third
    // (the primaries' emarginated tips, which stand apart in flight).
    void Feather(FMapSurf& S, const FVector& Root, const FVector& Dir, const FVector& Up, float Len, float Wid, const FColor& Cl, const FColor& Cu, float Droop = .06f, float Slot = 0.f, float Bend = 0.f)
    {
        constexpr int32 Nt = 7;
        const FVector Sv = FVector::CrossProduct(Up, Dir).GetSafeNormal();
        TArray<FVector> L, M, R;
        for (int32 I = 0; I <= Nt; ++I)
        {
            const float T = float(I) / Nt;
            float Wd = Wid * .5f * FMath::Lerp(.35f, 1.f, FMath::Clamp(T / .12f, 0.f, 1.f));
            if (T > .7f) Wd *= FMath::Sqrt(FMath::Max(.02f, 1.f - FMath::Square((T - .7f) / .3f)));
            if (Slot > 0.f && T > .5f) Wd *= FMath::Lerp(1.f, 1.f - Slot, FMath::Clamp((T - .5f) / .2f, 0.f, 1.f));
            const FVector Ce = Root + Dir * (Len * T) + Sv * (Bend * Len * T * T) - Up * (Droop * Len * T * T);
            M.Add(Ce + Up * .35f); L.Add(Ce - Sv * Wd); R.Add(Ce + Sv * Wd);
        }
        for (const int32 Side : {1, -1})
        {
            const FVector Nn = Up * float(Side);
            const FVector Off = Side > 0 ? FVector::ZeroVector : -Up * .22f;
            const FColor& C = Side > 0 ? Cl : Cu;
            const int32 B = S.V.Num();
            for (int32 I = 0; I <= Nt; ++I)
            {
                S.Vert(L[I] + Off, (Nn - Sv * .25f).GetSafeNormal(), FVector2D(0, I), C);
                S.Vert(M[I] + Off, Nn, FVector2D(.5f, I), C);
                S.Vert(R[I] + Off, (Nn + Sv * .25f).GetSafeNormal(), FVector2D(1, I), C);
            }
            for (int32 I = 0; I < Nt; ++I)
                for (int32 K = 0; K < 2; ++K)
                {
                    const int32 A = B + I * 3 + K, A1 = A + 1, C0 = A + 3, C1 = A + 4;
                    S.TriFacing(A, C0, C1, Nn); S.TriFacing(A, C1, A1, Nn);
                }
        }
    }

    // A covert skin along the wing's leading edge: an airfoil swept along Y from Y0 to Y1 (Side's way), the leading edge at
    // Lead(t), the trailing at Trail(t), Thick(t) at its crown (a third back from the edge).
    void Covert(FMapSurf& S, float Side, float Y0, float Y1, TFunctionRef<float(float)> Lead, TFunctionRef<float(float)> Trail, TFunctionRef<float(float)> Thick, TFunctionRef<float(float)> Dip)
    {
        constexpr int32 Ns = 9, Na = 14;
        TArray<TArray<FVector>> Rings;
        for (int32 I = 0; I <= Ns; ++I)
        {
            const float T = float(I) / Ns, Y = Side * FMath::Lerp(Y0, Y1, T), Le = Lead(T), Tr = Trail(T), Th = Thick(T), Dz = Dip(T);
            TArray<FVector>& R = Rings.AddDefaulted_GetRef();
            for (int32 J = 0; J < Na; ++J)
            {
                const float A = 2.f * PI * J / Na, U = .5f - .5f * FMath::Cos(A);   // 0 the leading edge, 1 the trailing
                const float X = FMath::Lerp(Le, Tr, U);
                const float Camber = FMath::Sin(PI * FMath::Pow(U, .6f));         // (the crown a third back)
                const float Z = FMath::Sin(A) > 0.f ? Th * Camber : -Th * .35f * Camber;
                R.Add(FVector(X, Y, Z - Dz * U));
            }
        }
        Loft(S, Rings, White);
    }

    void BuildBody(FMapSurf& S)
    {
        // One loft from the tail to the crown of the head; the neck stretched out ahead and a little up.
        const FVector C[] = {{-49, 0, 3.5f}, {-42, 0, 2.5f}, {-30, 0, 1}, {-14, 0, 0}, {2, 0, -1}, {17, 0, 0}, {29, 0, 2}, {37, 0, 4},
                             {44, 0, 5.5f}, {56, 0, 7.5f}, {70, 0, 9.5f}, {84, 0, 10.5f}, {96, 0, 11.2f}, {102, 0, 12}, {107, 0, 12.8f}, {111, 0, 12.6f}, {114.5f, 0, 11.6f}};
        const float W[] = {3.f, 9.f, 15.f, 18.5f, 19.5f, 17.f, 13.f, 9.f, 6.6f, 5.6f, 5.f, 4.5f, 4.2f, 4.6f, 4.8f, 4.f, 2.6f};
        const float H[] = {2.f, 5.5f, 10.f, 13.5f, 15.f, 14.f, 11.f, 8.f, 6.8f, 6.f, 5.3f, 4.8f, 4.5f, 5.2f, 5.6f, 4.6f, 3.f};
        Tube(S, C, W, H, White, 16, 1.15f);
        // The bill: orange-red, wedge-shaped, the black knob at its base and its black nail.
        const FVector Bc[] = {{113.f, 0, 11.f}, {117.f, 0, 10.4f}, {121.f, 0, 9.6f}, {125.f, 0, 8.8f}, {127.f, 0, 8.4f}};
        const float Bw[] = {2.5f, 2.2f, 1.9f, 1.5f, .8f}, Bh[] = {2.4f, 1.8f, 1.4f, 1.1f, .6f};
        Tube(S, Bc, Bw, Bh, Bill, 10);
        const FVector Kc[] = {{111.5f, 0, 12.4f}, {113.5f, 0, 13.3f}, {116.f, 0, 12.2f}};
        const float Kw[] = {1.6f, 2.f, 1.f}, Kh[] = {1.4f, 2.2f, .9f};
        Tube(S, Kc, Kw, Kh, Black, 8);
        const FVector Nc[] = {{125.5f, 0, 9.f}, {127.6f, 0, 8.4f}}; const float Nw[] = {1.2f, .6f}, Nh[] = {.7f, .4f};
        Tube(S, Nc, Nw, Nh, Black, 8);
        for (const float Sd : {1.f, -1.f})   // the eyes, in the bare black lore before them
        {
            const FVector Ec[] = {{108.6f, Sd * 4.f, 13.f}, {110.8f, Sd * 3.6f, 12.4f}}; const float Ew[] = {.9f, .5f}, Eh[] = {.9f, .5f};
            Tube(S, Ec, Ew, Eh, Black, 8);
        }
        // The tail: a short fan of stiff feathers, a little raised.
        for (int32 K = 0; K < 9; ++K)
        {
            const float A = FMath::DegreesToRadians(FMath::Lerp(-32.f, 32.f, K / 8.f));
            const FVector D = FVector(-FMath::Cos(A), FMath::Sin(A), .1f).GetSafeNormal();
            Feather(S, FVector(-42.f, D.Y * 4.f, 3.5f + .15f * FMath::Abs(K - 4)), D, FVector(0, 0, 1), 15.f + 3.f * (1.f - FMath::Abs(K - 4) / 4.f), 4.6f, White, Under, .03f);
        }
        // The black feet tucked back under the tail.
        for (const float Sd : {1.f, -1.f})
        {
            // (pressed up under the tail and nearly hidden, as a flying swan carries them: not stripes along the belly)
            const FVector Fc[] = {{-36.f, Sd * 2.2f, -4.5f}, {-44.f, Sd * 2.f, -3.f}, {-50.f, Sd * 1.8f, -1.5f}}; const float Fw[] = {.9f, 1.5f, 1.1f}, Fh[] = {.8f, .6f, .4f};
            Tube(S, Fc, Fw, Fh, Foot, 8);
        }
    }

    // The arm, shoulder to wrist (its own frame: origin at the shoulder, the wing out along Side * Y): coverts over 13
    // secondaries and tertials, longest next to the body.
    constexpr float ArmLen = 43.f, HandLen = 24.f;
    void BuildArm(FMapSurf& S, float Side)
    {
        Covert(S, Side, -2.f, ArmLen + 1.f, [](float T) { return FMath::Lerp(9.f, 6.f, T); }, [](float T) { return FMath::Lerp(-24.f, -15.f, T); },
               [](float T) { return FMath::Lerp(4.6f, 2.6f, T); }, [](float T) { return .8f; });
        constexpr int32 Nf = 13;
        for (int32 K = 0; K < Nf; ++K)
        {
            const float T = float(K) / (Nf - 1), Y = Side * FMath::Lerp(1.f, ArmLen - 1.f, T);
            const FVector D = FVector(-1.f, Side * FMath::Lerp(.05f, .3f, T), 0.f).GetSafeNormal();
            // (shingled: each feather a hair under the one nearer the body, as they lie)
            Feather(S, FVector(FMath::Lerp(-6.f, -3.f, T), Y, -.15f * K), D, FVector(0, 0, 1), FMath::Lerp(34.f, 27.f, FMath::Pow(T, .7f)), 7.f, White, Under, .05f, 0.f, -Side * .06f);
        }
    }

    // The hand, wrist to tip (its own frame: origin at the wrist): coverts over ten primaries fanned from it, the outer four
    // slotted, all swept back a little.
    void BuildHand(FMapSurf& S, float Side)
    {
        Covert(S, Side, -1.f, HandLen, [](float T) { return FMath::Lerp(6.f, 0.f, T); }, [](float T) { return FMath::Lerp(-14.f, -8.f, T); },
               [](float T) { return FMath::Lerp(2.6f, 1.2f, T); }, [](float T) { return .5f; });
        constexpr int32 Nf = 10;
        for (int32 K = 0; K < Nf; ++K)
        {
            const float T = float(K) / (Nf - 1);
            const float A = FMath::DegreesToRadians(FMath::Lerp(18.f, 78.f, FMath::Pow(T, .85f)));   // from back (inner) to out along the wing (outer)
            const FVector D = FVector(-FMath::Cos(A), Side * FMath::Sin(A), 0.f).GetSafeNormal();
            const float Len = FMath::Lerp(30.f, 45.f, FMath::Sin(PI * FMath::Min(1.f, T * .62f + .05f)));
            const FVector Root(FMath::Lerp(-4.f, -1.f, T), Side * FMath::Lerp(1.f, HandLen - 2.f, T), -.14f * (Nf - K));
            Feather(S, Root, D, FVector(0, 0, 1), Len, FMath::Lerp(7.f, 6.f, T), White, Under, .07f, K >= 6 ? .45f : 0.f, -Side * .1f);
        }
    }

    UProceduralMeshComponent* Mesh(UObject* Outer, USceneComponent* Parent, UMaterialInterface* Mat, const FMapSurf& S, const FName& Name)
    {
        auto* M = NewObject<UProceduralMeshComponent>(Outer, Name); M->SetupAttachment(Parent); M->RegisterComponent();
        M->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); M->SetMaterial(0, Mat);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->bNeverDistanceCull = true; M->SetCastShadow(true);
        return M;
    }
    USceneComponent* Joint(UObject* Outer, USceneComponent* Parent, const FVector& At, const FName& Name)
    {
        auto* J = NewObject<USceneComponent>(Outer, Name); J->SetupAttachment(Parent); J->SetMobility(EComponentMobility::Movable); J->RegisterComponent();
        J->SetRelativeLocation(At);
        return J;
    }
    int32 Tris = 0;
}

FeySwan::FRig FeySwan::Make(UObject* Outer, USceneComponent* Parent, UMaterialInterface* Mat, const FName& Name)
{
    FRig R;
    const FString N = Name.ToString();
    R.Body = Joint(Outer, Parent, FVector::ZeroVector, *(N + TEXT("_Body")));
    static FMapSurf Body, Arm[2], Hand[2];   // (built once: every swan is the same bird)
    if (!Body.V.Num())
    {
        BuildBody(Body);
        for (int32 I = 0; I < 2; ++I) { const float Sd = I ? -1.f : 1.f; BuildArm(Arm[I], Sd); BuildHand(Hand[I], Sd); }
        Tris = (Body.T.Num() + Arm[0].T.Num() * 2 + Hand[0].T.Num() * 2) / 3;
    }
    Mesh(Outer, R.Body, Mat, Body, *(N + TEXT("_BodyMesh")));
    for (int32 I = 0; I < 2; ++I)
    {
        const float Sd = I ? -1.f : 1.f;
        R.Arm[I] = Joint(Outer, R.Body, FVector(16.f, Sd * 10.f, 9.f), *FString::Printf(TEXT("%s_Arm%d"), *N, I));
        Mesh(Outer, R.Arm[I], Mat, Arm[I], *FString::Printf(TEXT("%s_ArmMesh%d"), *N, I));
        R.Hand[I] = Joint(Outer, R.Arm[I], FVector(5.f, Sd * ArmLen, .5f), *FString::Printf(TEXT("%s_Hand%d"), *N, I));
        Mesh(Outer, R.Hand[I], Mat, Hand[I], *FString::Printf(TEXT("%s_HandMesh%d"), *N, I));
    }
    Flap(R, 0.f, 0.f);
    return R;
}

void FeySwan::Flap(const FRig& Rig, float Phase, float Amp)
{
    // Up is the stroke's top. Positive roll turns the right wing's tip down (and the left's, mirrored, with negative roll).
    const float S = FMath::Sin(Phase), Rising = FMath::Max(0.f, FMath::Cos(Phase));
    const float ArmUp = 6.f + Amp * 30.f * S;                                  // (a little dihedral when gliding)
    const float HandUp = 3.f + Amp * 20.f * FMath::Sin(Phase - .9f);           // (the hand a little late)
    const float Sweep = Amp * 16.f * Rising, Twist = Amp * 6.f * FMath::Cos(Phase);   // (swept back and folded as it rises)
    for (int32 I = 0; I < 2; ++I)
    {
        const float Sd = I ? -1.f : 1.f;
        if (Rig.Arm[I]) Rig.Arm[I]->SetRelativeRotation(FRotator(-Twist, Sd * Sweep * .35f, -Sd * ArmUp));
        if (Rig.Hand[I]) Rig.Hand[I]->SetRelativeRotation(FRotator(-Twist * .6f, Sd * Sweep, -Sd * HandUp));
    }
}

int32 FeySwan::Triangles() { return Tris; }
