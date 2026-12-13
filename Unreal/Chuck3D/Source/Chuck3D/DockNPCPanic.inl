// (2026-12-13) D6's raptor attack (CityCarnage.cpp; docs/regions/CITY.md "D6"): the businesspeople run in a panic up and down
// the collided street, away from the nearest raptor, round its holes; a man the raptors catch is taken down (the zombie's
// collapse played fast), struggles while one is on him, and later gets up (the collapse backward) and runs again. Included
// at the end of DockNPC.cpp.
namespace
{
    constexpr float PanicJogClip = 273.4f;   // the jog clip's own speed (as the chef's, DockNPCPirate.inl)
    constexpr float PanicFallRate = 2.3f;    // the collapse played this much faster: he is knocked flat
    constexpr float PanicRiseRate = 1.15f;   // and back up, slower, scrambling
    constexpr float PanicEdge = 380.f;       // pushed back in this near the area's ends and sides
    constexpr float PanicHole = 260.f;       // and this near a hole
}

void ADockNPC::StartPanic(const FBox2D& Area, const TArray<FBox2D>& Avoid, float Seed)
{
    bPanic = true; PanicArea = Area; PanicAvoid = Avoid; PanicSeed = Seed;
    PanicDir = GetActorForwardVector().GetSafeNormal2D();
    PanicSpeed = 120.f;
    Lines.Reset(); LaterLines.Reset();   // nobody stops to say "Ah! A rat!" now
    ReactTime = -1.f; TalkBlend = 0.f;
}

void ADockNPC::TakeDown(const FVector& From)
{
    if (!bPanic || FellTime >= 0.f) return;
    FellTime = 0.f; RiseTime = -1.f; Mauled = 0.f;
    // he goes down the way he was running, away from it
    const FVector Away = (GetActorLocation() - From).GetSafeNormal2D();
    if (!Away.IsNearlyZero()) SetActorRotation(FRotator(0.f, static_cast<float>(Away.Rotation().Yaw), 0.f));
    Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ADockNPC::GetUp()
{
    if (FellTime >= 0.f && RiseTime < 0.f) { RiseTime = 0.f; Mauled = 0.f; }
}

void ADockNPC::TickPanic(float DeltaSeconds)
{
    Look.X = FMath::FInterpTo(Look.X, 0.f, DeltaSeconds, 4.f);
    Look.Y = FMath::FInterpTo(Look.Y, FellTime >= 0.f ? -20.f : -6.f, DeltaSeconds, 4.f);
    const float FallLength = Clips[ClipZombieFall] ? Clips[ClipZombieFall]->GetPlayLength() : 1.f;
    if (FellTime >= 0.f)
    {
        FellTime += DeltaSeconds;
        PanicSpeed = 0.f;
        JogBlend = FMath::FInterpTo(JogBlend, 0.f, DeltaSeconds, 12.f);
        if (RiseTime >= 0.f && (RiseTime += DeltaSeconds) * PanicRiseRate >= FallLength)
        {
            FellTime = RiseTime = -1.f;
            Blocker->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            PanicSpeed = 150.f;
        }
        return;
    }
    const FVector Here = GetActorLocation();
    const FVector2D P(Here);
    // Where to run: on along his way, away from the threat (harder the nearer it is), weaving, back in from the ends and
    // sides, round the holes.
    const float Fear = FMath::Clamp(1.f - (ThreatDist - 300.f) / 2400.f, 0.f, 1.f);
    const FVector Side = FVector::CrossProduct(FVector::UpVector, PanicDir);
    const float Weave = .55f * FMath::Sin(Clock * 1.7f + PanicSeed * 5.f) + .35f * FMath::Sin(Clock * .63f + PanicSeed * 11.f);
    FVector Want = PanicDir + (Here - Threat).GetSafeNormal2D() * (.3f + 2.2f * Fear) + Side * Weave;
    // apart from the nearest other runner (two never run as one)
    if (NeighbourDist < 170.f) Want += (Here - Neighbour).GetSafeNormal2D() * 2.5f * (1.f - NeighbourDist / 170.f);
    const auto Near = [](float D) { return FMath::Clamp(1.f - D / PanicEdge, 0.f, 1.f); };
    Want.X += 3.f * (Near(static_cast<float>(P.X - PanicArea.Min.X)) - Near(static_cast<float>(PanicArea.Max.X - P.X)));
    Want.Y += 3.f * (Near(static_cast<float>(P.Y - PanicArea.Min.Y)) - Near(static_cast<float>(PanicArea.Max.Y - P.Y)));
    for (const FBox2D& Hole : PanicAvoid)
    {
        FVector2D D = P - Hole.GetClosestPointTo(P);
        const float Dist = static_cast<float>(D.Size());
        if (Dist >= PanicHole) continue;
        if (Dist < 1.f) D = P - Hole.GetCenter();
        Want += FVector(D.GetSafeNormal() * 4.f * (1.f - Dist / PanicHole), 0.);
    }
    Want = Want.GetSafeNormal2D();
    if (Want.IsNearlyZero()) Want = PanicDir;
    const float Yaw = FMath::FixedTurn(static_cast<float>(PanicDir.Rotation().Yaw), static_cast<float>(Want.Rotation().Yaw), 250.f * DeltaSeconds);
    PanicDir = FRotator(0.f, Yaw, 0.f).Vector();
    PanicSpeed = FMath::FInterpTo(PanicSpeed, FMath::Lerp(250.f, 400.f, Fear), DeltaSeconds, 2.5f);
    FVector Next = Here + PanicDir * PanicSpeed * DeltaSeconds;
    const FVector2D N2(Next);
    bool bBlocked = !PanicArea.IsInside(N2);
    for (const FBox2D& Hole : PanicAvoid) bBlocked |= Hole.IsInside(N2);
    // on the ground: traced (the curbs stepped up, never down a drop)
    if (!bBlocked)
    {
        FHitResult Hit;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(PanicGround), false, this);
        if (GetWorld()->LineTraceSingleByChannel(Hit, Next + FVector(0, 0, 60.f - HalfHeight + 40.f), Next - FVector(0, 0, HalfHeight + 120.f), ECC_Visibility, Q)
            && FMath::Abs(Hit.ImpactPoint.Z + HalfHeight - Here.Z) < 70.f)
            Next.Z = Hit.ImpactPoint.Z + HalfHeight;
        else bBlocked = true;
    }
    if (bBlocked) { PanicDir = FRotator(0.f, Yaw + 150.f + 60.f * FMath::Sin(Clock * 3.f + PanicSeed), 0.f).Vector(); PanicSpeed *= .5f; Next = Here; }
    PanicRun += static_cast<float>(FVector::Dist2D(Next, Here));
    SetActorLocation(Next);
    SetActorRotation(FRotator(0.f, static_cast<float>(PanicDir.Rotation().Yaw), 0.f));
    JogBlend = FMath::FInterpTo(JogBlend, PanicSpeed > 30.f ? 1.f : 0.f, DeltaSeconds, 8.f);
    JogTime += DeltaSeconds * PanicSpeed / FMath::Max(PanicJogClip * HipScale, 1.f);
}

void ADockNPC::PanicDelta(TArray<FQuat>& Delta, float T) const
{
    // Down: the arms up over his head and beating at it, the legs kicking; weaker with no raptor on him.
    if (FellTime < 0.f || RiseTime >= 0.f) return;
    const float W = FMath::Clamp(FellTime / .5f, 0.f, 1.f) * FMath::Lerp(.18f, 1.f, Mauled);
    const float S = PanicSeed * 7.f;
    for (int32 Side = 0; Side < 2; ++Side)
    {
        const float Sg = Side ? -1.f : 1.f, Ph = Side * 2.1f + S;
        Delta[Of(UpperL, Side)] = Roll(Sg * W * (35.f + 28.f * FMath::Sin(T * 11.f + Ph))) * Pitch(W * 30.f * FMath::Sin(T * 8.3f + Ph)) * Delta[Of(UpperL, Side)];
        Delta[Of(LowerL, Side)] = Pitch(-W * (25.f + 25.f * FMath::Sin(T * 13.f + Ph))) * Delta[Of(LowerL, Side)];
        Delta[Of(ThighL, Side)] = Pitch(W * 28.f * FMath::Sin(T * 9.7f + Ph * 1.3f)) * Delta[Of(ThighL, Side)];
        Delta[Of(CalfL, Side)] = Pitch(W * (20.f + 20.f * FMath::Sin(T * 12.f + Ph))) * Delta[Of(CalfL, Side)];
    }
    Delta[Head] = Yaw(W * 25.f * FMath::Sin(T * 6.f + S)) * Delta[Head];
    Delta[Chest] = Roll(W * 8.f * FMath::Sin(T * 5.f + S)) * Delta[Chest];
}

void ADockNPC::PoseAim(TArray<FTransform>& Space) const
{
    // Both hands out on the pistol at chest height toward AimAt: the arms by two-bone IK (elbows out and a little down),
    // the hands turned along the line, eased in by AimW. Component space throughout.
    const FReferenceSkeleton& Ref = Body->GetSkinnedAsset()->GetRefSkeleton();
    const int32 Count = Space.Num();
    TArray<FTransform> Local; Local.SetNum(Count);
    for (int32 B = 0; B < Count; ++B)
    {
        const int32 P = Ref.GetParentIndex(B);
        Local[B] = P >= 0 ? Space[B].GetRelativeTransform(Space[P]) : Space[B];
    }
    const auto Descends = [&](int32 B, int32 From) { for (; B != INDEX_NONE; B = Ref.GetParentIndex(B)) if (B == From) return true; return false; };
    const auto Rotate = [&](int32 Bone, const FQuat& Q)
    {
        Space[Bone].SetRotation(Q * Space[Bone].GetRotation());
        for (int32 B = Bone + 1; B < Count; ++B)
            if (Descends(B, Bone)) Space[B] = Local[B] * Space[Ref.GetParentIndex(B)];
    };
    const float W = FMath::Clamp(AimW, 0.f, 1.f);
    const FTransform& C = Body->GetComponentTransform();
    const FVector SL = Space[BoneIndex[UpperL]].GetLocation(), SR = Space[BoneIndex[UpperR]].GetLocation();
    const FVector Mid = (SL + SR) * .5f;
    const FVector Up = C.InverseTransformVectorNoScale(FVector::UpVector);
    FVector Dir = (C.InverseTransformPosition(AimAt) - Mid).GetSafeNormal();
    if (Dir.IsNearlyZero()) return;
    const FVector Across = (SL - SR).GetSafeNormal();
    const FVector GunGrip = Mid + Dir * 64.f - Up * 4.f;   // (arms nearly straight: a two-handed stance)
    for (int32 Side = 0; Side < 2; ++Side)
    {
        const int32 Upper = BoneIndex[Of(UpperL, Side)], Lower = BoneIndex[Of(LowerL, Side)], Hand = BoneIndex[Of(HandL, Side)], Middle = BoneIndex[Of(MiddleL, Side)];
        const float Sg = Side ? -1.f : 1.f;
        const FVector S = Space[Upper].GetLocation();
        const float A = static_cast<float>(FVector::Dist(S, Space[Lower].GetLocation()));
        const float Bl = static_cast<float>(FVector::Dist(Space[Lower].GetLocation(), Space[Hand].GetLocation()));
        const FVector Wrist = FMath::Lerp(Space[Hand].GetLocation(), GunGrip + Across * Sg * 3.5f - Dir * 4.f, static_cast<double>(W));
        const FVector ToWrist = Wrist - S;
        const float D = FMath::Clamp(static_cast<float>(ToWrist.Size()), FMath::Abs(A - Bl) + 1.f, A + Bl - .5f);
        const FVector Along = ToWrist.GetSafeNormal();
        const float CosA = FMath::Clamp((A * A + D * D - Bl * Bl) / (2.f * A * D), -1.f, 1.f);
        const FVector Pole = FVector::VectorPlaneProject(Across * Sg - Up * .7f, Along).GetSafeNormal();
        const FVector Elbow = S + Along * (A * CosA) + Pole * (A * FMath::Sqrt(1.f - CosA * CosA));
        Rotate(Upper, FQuat::FindBetweenNormals((Space[Lower].GetLocation() - S).GetSafeNormal(), (Elbow - S).GetSafeNormal()));
        Rotate(Lower, FQuat::FindBetweenNormals((Space[Hand].GetLocation() - Space[Lower].GetLocation()).GetSafeNormal(), (S + Along * D - Space[Lower].GetLocation()).GetSafeNormal()));
        const FQuat Point = FQuat::FindBetweenNormals((Space[Middle].GetLocation() - Space[Hand].GetLocation()).GetSafeNormal(), (Dir - Across * Sg * .35f).GetSafeNormal());
        Rotate(Hand, FQuat::Slerp(FQuat::Identity, Point, W));
    }
}

bool ADockNPC::GetGunMuzzle(FVector& Muzzle, FVector& Dir) const
{
    if (!Body || !HasMocap()) return false;
    const FVector L = Body->GetBoneLocationByName(TEXT("hand_l"), EBoneSpaces::WorldSpace), R = Body->GetBoneLocationByName(TEXT("hand_r"), EBoneSpaces::WorldSpace);
    Dir = (AimAt - (L + R) * .5f).GetSafeNormal();
    if (Dir.IsNearlyZero()) Dir = GetActorForwardVector();
    Muzzle = (L + R) * .5f + Dir * 21.f + FVector(0, 0, 5.f);
    return true;
}
