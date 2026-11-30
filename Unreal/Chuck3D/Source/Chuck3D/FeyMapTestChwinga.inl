                // (2026-11-29, the user; docs/regions/FEYWILD-CHWINGAS.md) The chwingas and Dense Wood 1's glade. Included inside
                // FeyMapTest's dense-wood step switch: 128 both woods' chwingas built, the procession carrying its leaf, the
                // ceremony bowing; 129 shy (they watch him, shelter from him, come out once he has gone) and a peeker looking out;
                // 130 the side path walked into the glade, the acorn pushed up the knoll and rolling back down, the spring's basin.
                case 128: case 129: case 130:
                {
                    AFeyChwingas* Cw = nullptr; for (const TWeakObjectPtr<AFeyChwingas>& P : AFeyChwingas::All()) if (P.IsValid() && P->GetDistrict() == Want) Cw = P.Get();
                    if (!Cw) { if (Since < 6.f) return; Check(false, TEXT("chwingas_built")); R->CheckSub = 0; Next(Step == 130 ? 99 : Step + 1); return; }
                    auto Find = [&](int32 Rl) { int32 Best = -1; float Bd = 1e9f; for (int32 I = 0; I < Cw->Num(); ++I) if (Cw->ImpRole(I) == Rl) { const float D = FVector::Dist2D(Cw->ImpAt(I), L); if (D < Bd) { Bd = D; Best = I; } } return Best; };
                    auto Face = [&](int32 I) { return FRotator(0.f, Cw->ImpYaw(I), 0.f).Vector(); };
                    if (Step == 128)
                    {
                        if (!R->bPlaced)
                        {
                            if (Since < 1.f) return;
                            R->PkAim = Cw->LeafAt(); R->Hits0 = AFeyChwingas::Bows; R->Hits1 = AFeyChwingas::LeafTurns; R->OrchidSub = 0; R->bPlaced = true; R->PhaseStart = Now; return;
                        }
                        // stills: the procession, the ceremony, a peeker behind its mushrooms (a second apart, while he stands far off)
                        const int32 Pr = Find(AFeyChwingas::Procession), Ce = Find(AFeyChwingas::Ceremony), Pk = Find(AFeyChwingas::Peek);
                        const TCHAR* Wd = Want == DenseWood1 ? TEXT("1") : TEXT("2");
                        if (R->OrchidSub == 0 && Since > 4.f && Pr >= 0) { const FVector Lf = Cw->LeafAt(), F = Face(Pr); Cam(G3(FVector2D(Lf) + FVector2D(F.Y, -F.X) * 75.f + FVector2D(F) * 50.f) + FVector(0, 0, 38.f), Lf - FVector(0, 0, 7.f)); Shot(*FString::Printf(TEXT("ChwingaProcession%s"), Wd)); R->OrchidSub = 1; }
                        if (R->OrchidSub == 1 && Since > 5.5f && Ce >= 0) { const FVector P = Cw->ImpAt(Ce), F = Face(Ce); Cam(G3(FVector2D(P) + FVector2D(F) * 75.f + FVector2D(F.Y, -F.X) * 25.f) + FVector(0, 0, 24.f), P + FVector(0, 0, 7.f)); Shot(*FString::Printf(TEXT("ChwingaCeremony%s"), Wd)); R->OrchidSub = 2; }
                        if (R->OrchidSub == 2 && Since > 7.f && Pk >= 0) { const FVector P = Cw->ImpAt(Pk), F = Face(Pk); Cam(G3(FVector2D(P) + FVector2D(F) * 110.f) + FVector(0, 0, 25.f), P + FVector(0, 0, 10.f)); Shot(*FString::Printf(TEXT("ChwingaMush%s"), Wd)); R->OrchidSub = 3; }
                        // (2026-11-29, the user: they must read as about 6 inches tall beside a human NPC) In Dense Wood 1, a 183 cm
                        // guard (Waterdeep's, SK_Guard: a scale stand-in only, removed afterwards) stood beside a wanderer, Chuck a
                        // little way off; measured from the meshes' bounds, and a still.
                        if (Want == DenseWood1 && R->OrchidSub == 3 && Since > 8.5f)
                        {
                            const int32 W2 = Find(AFeyChwingas::Wander);
                            USkeletalMesh* Sk = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Humans/Guard/SK_Guard.SK_Guard"));
                            if (W2 >= 0 && Sk)
                            {
                                const FVector P = Cw->ImpAt(W2); const FVector2D F(FRotator(0.f, Cw->ImpYaw(W2), 0.f).Vector()), Sd2(-F.Y, F.X);
                                const FVector Gp = G3(FVector2D(P) + Sd2 * 45.f);
                                FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                                if (ASkeletalMeshActor* Hm = Chuck->GetWorld()->SpawnActor<ASkeletalMeshActor>(FeyWorld(Gp), FRotator(0.f, Cw->ImpYaw(W2) + 180.f, 0.f), Sp))
                                {
                                    Hm->GetSkeletalMeshComponent()->SetSkeletalMeshAsset(Sk); Hm->GetSkeletalMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); Hm->GetSkeletalMeshComponent()->UpdateBounds();
                                    Put(G3(FVector2D(P) - Sd2 * 130.f + F * 40.f), FVector(Sd2, 0.f));
                                    R->Aimed0 = W2; R->OrchidSub = 4; R->PkT0 = Now;
                                    ScaleGuard = Hm;
                                }
                            }
                            if (R->OrchidSub == 3) { UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_CHWINGA_SCALE no_guard wander=%d mesh=%d"), W2, Sk != nullptr); Check(false, TEXT("chwinga_scale_human")); R->OrchidSub = 5; }
                        }
                        if (R->OrchidSub == 4 && Now - R->PkT0 > 1.5f && ScaleGuard.IsValid())
                        {
                            const int32 W2 = R->Aimed0; const FVector P = Cw->ImpAt(W2); const FVector2D F(FRotator(0.f, Cw->ImpYaw(W2), 0.f).Vector()), Sd2(-F.Y, F.X);
                            const FBoxSphereBounds B = ScaleGuard->GetSkeletalMeshComponent()->Bounds; const float Human = B.Origin.Z + B.BoxExtent.Z - FeyWorld(G3(FVector2D(P) + Sd2 * 45.f)).Z;
                            float Head = 0.f; const float All = Cw->ImpHeight(W2, &Head), ChuckTall = Chuck->GetActorLocation().Z + Chuck->GetSimpleCollisionHalfHeight() - FeyWorld(G3(FVector2D(L))).Z;
                            Cam(G3(FVector2D(P) + F * 330.f + Sd2 * 40.f) + FVector(0, 0, 95.f), FVector(FVector2D(P) + Sd2 * 10.f, P.Z + 70.f)); Shot(TEXT("ChwingaScaleHuman"));
                            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_CHWINGA_SCALE chwinga_head_cm=%.1f chwinga_all_cm=%.1f head_in=%.1f all_in=%.1f human_cm=%.1f chuck_cm=%.1f head_over_human=%.3f mode=%d"), Head, All, Head / 2.54f, All / 2.54f, Human, ChuckTall, Head / FMath::Max(Human, 1.f), Cw->ImpMode(W2));
                            Check(Head > 13.f && Head < 15.5f && All > 14.5f && All < 16.8f && Human > 170.f && Human < 195.f, TEXT("chwinga_scale_human"));   // (about 6 in, hair and all)
                            R->OrchidSub = 5; R->PkT0 = Now;
                        }
                        if (R->OrchidSub == 5 && ScaleGuard.IsValid() && Now - R->PkT0 > .5f) { ScaleGuard->Destroy(); ScaleGuard = nullptr; }
                        if (Since < 14.f || (Want == DenseWood1 && R->OrchidSub < 5) || ScaleGuard.IsValid()) { if (Since < 40.f) return; }
                        Uncam();
                        const float Moved = FVector::Dist2D(Cw->LeafAt(), R->PkAim);
                        { float Gz = 0.f; const FVector Lf = Cw->LeafAt(); GroundAt(Lf.X, Lf.Y, Gz); int32 Modes[5] = {0}; for (int32 I = 0; I < Cw->Num(); ++I) if (Cw->ImpRole(I) == AFeyChwingas::Procession) ++Modes[FMath::Clamp(int32(Cw->ImpMode(I)), 0, 4)];
                          UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_CHWINGA_TEST_LEAF above_ground=%.1f modes=%d,%d,%d,%d,%d"), Lf.Z - Gz, Modes[0], Modes[1], Modes[2], Modes[3], Modes[4]); }
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_CHWINGA_TEST_BUILT district=%s total=%d peek=%d wander=%d procession=%d ceremony=%d relocation=%d sit=%d bulb=%d glade=%d leaf_moved=%.0f leaf_turns=%d bows=%d"), FeyMap::District(Want).Name, Cw->Num(),
                            Cw->Count(AFeyChwingas::Peek), Cw->Count(AFeyChwingas::Wander), Cw->Count(AFeyChwingas::Procession), Cw->Count(AFeyChwingas::Ceremony), Cw->Count(AFeyChwingas::Relocation), Cw->Count(AFeyChwingas::Sit), Cw->Count(AFeyChwingas::Bulb), Cw->HasGlade() ? 1 : 0,
                            Moved, AFeyChwingas::LeafTurns - R->Hits1, AFeyChwingas::Bows - R->Hits0);
                        Check(Cw->Count(AFeyChwingas::Peek) >= 3 && Cw->Count(AFeyChwingas::Wander) >= 2 && Cw->Count(AFeyChwingas::Procession) == 5 && Cw->Count(AFeyChwingas::Ceremony) == 4, *FString::Printf(TEXT("chwingas_placed_%s"), Wd));
                        if (Want == DenseWood1) Check(Cw->HasGlade() && Cw->Count(AFeyChwingas::Relocation) == 4 && Cw->Count(AFeyChwingas::Sit) == 2 && Cw->Count(AFeyChwingas::Bulb) == 1, TEXT("chwingas_glade"));
                        Check(Moved > 100.f || AFeyChwingas::LeafTurns > R->Hits1, *FString::Printf(TEXT("chwinga_procession_%s"), Wd));
                        Check(AFeyChwingas::Bows - R->Hits0 >= 4, *FString::Printf(TEXT("chwinga_ceremony_%s"), Wd));
                        if (R->CheckSub == 0) { NextSub(); return; }
                        R->CheckSub = 0; Next(129); return;
                    }
                    if (Step == 129)
                    {
                        if (R->CheckSub == 0)   // a wanderer: watches him, shelters, comes out once he has gone
                        {
                            const int32 Wi = R->bPlaced ? int32(R->MinDist) : Find(AFeyChwingas::Wander);
                            if (Wi < 0) { Check(false, TEXT("chwinga_wanderer")); NextSub(); return; }
                            if (!R->bPlaced)
                            {
                                if (Since < 1.f) return;
                                const FVector P = Cw->ImpAt(Wi); FVector2D Dir(FVector(G3(FVector2D(FeyMap::Checkpoint(Want))) - P)); Dir.Normalize();
                                const FVector2D From = FVector2D(P) + Dir * 420.f;
                                Put(G3(From), FVector(-Dir, 0.f)); R->MinDist = Wi; R->Hits0 = AFeyChwingas::Watches; R->Hits1 = AFeyChwingas::Shelters; R->Aimed0 = AFeyChwingas::Emerges;
                                R->OrchidSub = 0; R->bPlaced = true; R->PhaseStart = Now; return;
                            }
                            const uint8 Mode = Cw->ImpMode(Wi); const FVector P = Cw->ImpAt(Wi);
                            if (R->OrchidSub == 0)   // walking at it
                            {
                                if (Since < 1.f) return;
                                if (Mode == AFeyChwingas::Watch && !R->bShort) { Cam(G3(FVector2D(P) + FVector2D(L - P).GetSafeNormal() * 40.f + FVector2D(-(L - P).Y, (L - P).X).GetSafeNormal() * 60.f) + FVector(0, 0, 30.f), (P + L) * .5f); Shot(TEXT("ChwingaWatch")); R->bShort = true; }
                                if (FVector::Dist2D(L, P) > 55.f && Mode != AFeyChwingas::Hidden && Since < 12.f) { Chuck->SetRunHeld(false); Chuck->SetTestStickWorld(FVector(FVector2D(P - L).GetSafeNormal(), 0.f)); Chuck->AddMovementInput(FVector(FVector2D(P - L).GetSafeNormal(), 0.f), .5f, true); return; }
                                Chuck->SetTestStickWorld(FVector::ZeroVector); R->OrchidSub = 1; R->PhaseStart = Now; return;
                            }
                            if (R->OrchidSub == 1)   // waiting for it to vanish into its shelter, then off to the checkpoint
                            {
                                if (Mode != AFeyChwingas::Hidden && Since < 6.f) return;
                                R->bShort = Mode == AFeyChwingas::Hidden;
                                Uncam(); Chuck->ResetAtLocation(FeyCheckpointWorld(Want)); R->OrchidSub = 2; R->PhaseStart = Now; return;
                            }
                            if (AFeyChwingas::Emerges <= R->Aimed0 && Since < 16.f) return;
                            if (Since < 3.f) return;
                            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_CHWINGA_TEST_SHY watches=%d shelters=%d emerges=%d hidden_seen=%d mode=%d"), AFeyChwingas::Watches - R->Hits0, AFeyChwingas::Shelters - R->Hits1, AFeyChwingas::Emerges - R->Aimed0, R->bShort ? 1 : 0, Cw->ImpMode(Wi));
                            Check(AFeyChwingas::Watches > R->Hits0, TEXT("chwinga_watches_him"));
                            Check(AFeyChwingas::Shelters > R->Hits1 && R->bShort, TEXT("chwinga_shelters"));
                            Check(AFeyChwingas::Emerges > R->Aimed0, TEXT("chwinga_comes_out"));
                            NextSub(); return;
                        }
                        // a peeker: he stands 5 m off on the path; it leans out to look at him
                        const int32 Pk = R->bPlaced ? int32(R->MinDist) : Find(AFeyChwingas::Peek);
                        if (Pk < 0) { Check(false, TEXT("chwinga_peeker")); R->CheckSub = 0; Next(130); return; }
                        if (!R->bPlaced)
                        {
                            if (Since < 1.f) return;
                            const FVector P = Cw->ImpAt(Pk), F = Face(Pk); const FVector2D Along(-F.Y, F.X);
                            const FVector2D At = FVector2D(P) + FVector2D(F) * 215.f + Along * 420.f;
                            Put(G3(At), FVector(FVector2D(P) - At, 0.f)); R->MinDist = Pk; R->Hits0 = AFeyChwingas::Peeks; R->bShort = false; R->OrchidSub = 0; R->bPlaced = true; R->PhaseStart = Now; return;
                        }
                        const FVector P = Cw->ImpAt(Pk);
                        if (!R->bShort && Cw->ImpLean(Pk) > .85f && AFeyChwingas::Peeks > R->Hits0) { Cam(G3(FVector2D(L) + FVector2D(P - L).GetSafeNormal() * 150.f) + FVector(0, 0, 70.f), P + FVector(0, 0, 9.f)); Shot(TEXT("ChwingaPeek")); R->bShort = true; R->PkT0 = Now; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_CHWINGA_PEEK_AT pos=%s home=%s show=%.2f mode=%d lean=%.2f"), *P.ToString(), *Cw->ImpHome(Pk).ToString(), Cw->ImpShow(Pk), Cw->ImpMode(Pk), Cw->ImpLean(Pk)); }
                        else if (R->bShort && R->OrchidSub == 0 && Now - R->PkT0 > .25f) { Cam(G3(FVector2D(P) + FVector2D(L - P).GetSafeNormal() * 45.f) + FVector(0, 0, 14.f), P + FVector(0, 0, 8.f)); Shot(TEXT("ChwingaPeekClose")); R->OrchidSub = 1; }
                        if (Since < 20.f && !(R->bShort && R->OrchidSub == 1 && Now - R->PkT0 > .6f)) return;
                        Uncam();
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_CHWINGA_TEST_PEEK peeks=%d leaned=%d dist=%.0f"), AFeyChwingas::Peeks - R->Hits0, R->bShort ? 1 : 0, FVector::Dist2D(L, P));
                        Check(AFeyChwingas::Peeks > R->Hits0 && R->bShort, TEXT("chwinga_peeks_out"));
                        R->CheckSub = 0; Next(130); return;
                    }
                    // 130: the glade
                    const FeyMap::FGlade& Gl = FeyMap::Glade();
                    if (R->CheckSub == 0)   // walked from the wood's middle along the side path into the glade
                    {
                        TArray<FVector2D> Way = FeyMap::SpurOf(DenseWood1); Way.Add(Gl.Entry + Gl.In * 180.f);
                        if (!R->bPlaced)
                        {
                            if (Since < 1.f) return;
                            Put(G3(Way[0]), FVector(Way[1] - Way[0], 0.f)); R->OrchidSub = 1; R->PkT0 = Now; R->bPlaced = true; R->PhaseStart = Now; return;
                        }
                        if (R->OrchidSub < Way.Num())
                        {
                            if (FVector2D::Distance(FVector2D(L), Way[R->OrchidSub]) < 110.f) { ++R->OrchidSub; return; }
                            if (Since > 45.f) { Chuck->SetRunHeld(false); Chuck->SetTestStickWorld(FVector::ZeroVector); UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_GLADE_TEST_STUCK at=%.0f,%.0f next=%d"), L.X, L.Y, R->OrchidSub); Check(false, TEXT("glade_path_walked")); NextSub(); return; }
                            Drive(FVector(Way[R->OrchidSub] - FVector2D(L), 0.f)); return;
                        }
                        Chuck->SetRunHeld(false); Chuck->SetTestStickWorld(FVector::ZeroVector);
                        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_GLADE_TEST_WALKED seconds=%.1f at=%.0f,%.0f from_centre=%.0f"), float(Now - R->PkT0), L.X, L.Y, FVector2D::Distance(FVector2D(L), Gl.C));
                        Check(FVector2D::Distance(FVector2D(L), Gl.C) < Gl.R, TEXT("glade_path_walked"));
                        NextSub(); return;
                    }
                    // standing at the glade's edge, out of their way: the acorn pushed up and rolling back; stills
                    if (!R->bPlaced)
                    {
                        if (Since < 1.f) return;
                        Put(G3(Gl.Entry + Gl.In * 120.f), FVector(Gl.In, 0.f)); R->Hits0 = AFeyChwingas::AcornSlips; R->MinDist = 2.f; R->OrchidSub = 0; R->bShort = false; R->bPlaced = true; R->PhaseStart = Now; return;
                    }
                    const FVector Ac = Cw->AcornAt(); const FVector2D Kn(Gl.Knoll), Down = (Gl.C - Kn).GetSafeNormal(), Sd(-Down.Y, Down.X);
                    if (R->OrchidSub == 0 && Since > 2.f) { Cam(G3(Gl.Entry + Gl.In * 60.f) + FVector(0, 0, 150.f), FVector(Gl.C + Gl.In * 300.f, Gl.WaterZ + 40.f)); Shot(TEXT("GladeWide")); R->OrchidSub = 1; }
                    else if (R->OrchidSub == 1 && Since > 3.5f) { const FVector2D S(Gl.Spring); Cam(G3(S - Gl.In * 300.f + Sd * 90.f) + FVector(0, 0, 120.f), FVector(S + Gl.In * 20.f, Gl.WaterZ + 5.f)); Shot(TEXT("GladeSpring")); R->OrchidSub = 2; }
                    else if (R->OrchidSub == 2 && Since > 5.f && Cw->AcornPhase() == 0 && Cw->AcornUp() > .15f) { Cam(G3(FVector2D(Ac) + Sd * 55.f + Down * 30.f) + FVector(0, 0, 18.f), Ac); Shot(TEXT("GladeAcornPush")); R->OrchidSub = 3; }
                    else if (R->OrchidSub == 3 && Cw->AcornPhase() == 2) { { FVector Mid2 = Ac; int32 N = 1; for (int32 I = 0; I < Cw->Num(); ++I) if (Cw->ImpRole(I) == AFeyChwingas::Relocation) { Mid2 += Cw->ImpAt(I); ++N; } Mid2 /= N; Cam(G3(FVector2D(Mid2) + Sd * 150.f) + FVector(0, 0, 50.f), Mid2 + FVector(0, 0, 5.f)); } Shot(TEXT("GladeAcornSlip")); R->OrchidSub = 4; }
                    if (AFeyChwingas::AcornSlips > R->Hits0) R->MinDist = FMath::Min(R->MinDist, Cw->AcornUp());
                    const bool bDone = AFeyChwingas::AcornSlips > R->Hits0 && R->MinDist < .02f && Cw->AcornPhase() == 0 && R->OrchidSub >= 4;
                    if (Since < 70.f && !bDone) return;
                    Uncam();
                    float Zc = 0.f, Zs = 0.f; GroundAt(Gl.C.X, Gl.C.Y, Zc); GroundAt(Gl.Spring.X, Gl.Spring.Y, Zs);
                    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_GLADE_TEST slips=%d lowest_after=%.2f phase=%d floor=%.1f spring_bottom=%.1f water=%.1f stills=%d"), AFeyChwingas::AcornSlips - R->Hits0, R->MinDist, Cw->AcornPhase(), Zc, Zs, Gl.WaterZ, R->OrchidSub);
                    Check(AFeyChwingas::AcornSlips > R->Hits0, TEXT("glade_acorn_slips"));
                    Check(R->MinDist < .02f, TEXT("glade_acorn_rolls_back"));
                    Check(Zs < Gl.WaterZ - 12.f && Zc > Gl.WaterZ, TEXT("glade_spring_basin"));
                    R->CheckSub = 0; Next(99); return;
                }
