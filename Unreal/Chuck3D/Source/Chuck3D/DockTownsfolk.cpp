// The people of Waterdeep at midday (DockTownsfolk.h).
#include "DockTownsfolk.h"
#include "ChuckCharacter.h"
#include "DockNPC.h"
#include "DockQuarter.h"
#include "DockSurface.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"

namespace
{
    constexpr float Awake = 4600.f, Shown = 7600.f, Tall = 90.f;   // (Tall: an NPC's centre over the feet, whatever their height)
    const FVector FishAt(1890.f, 3205.f, 0.f); constexpr float SeaZ = -62.f;
    using K = EDockHuman; constexpr uint8 U(K Kind) { return uint8(Kind); }
    bool Small(uint8 Kind) { return Kind >= U(K::WardDwarfMerchant) && Kind <= U(K::WardHalflingWoman); }
}

ADockTownsfolk::ADockTownsfolk() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
ADockTownsfolk* ADockTownsfolk::Get(const UWorld* World) { if (World) for (TActorIterator<ADockTownsfolk> It(World); It; ++It) return *It; return nullptr; }

ADockNPC* ADockTownsfolk::Stand(uint8 Kind, const FVector& Near, float Yaw, const TCHAR* Name)
{
    FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(Townsfolk), false);
    if (!GetWorld()->LineTraceSingleByChannel(Hit, Near + FVector(0, 0, 60.f), Near - FVector(0, 0, 90.f), ECC_Visibility, Q)) { UE_LOG(LogTemp, Error, TEXT("CHUCK_FOLK_NO_GROUND %s at=%s"), Name, *Near.ToCompactString()); return nullptr; }
    ADockNPC* N = ADockNPC::SpawnHuman(GetWorld(), K(Kind), Hit.ImpactPoint, Yaw); if (!N) return nullptr;
    N->DisplayName = Name; N->Tags.Add(TEXT("Townsfolk")); People.Add(N);
    if (FMath::Abs(Hit.ImpactPoint.Z - Near.Z) > 12.f) UE_LOG(LogTemp, Error, TEXT("CHUCK_FOLK_ON_SOMETHING %s at=%s ground=%.0f"), Name, *Near.ToCompactString(), Hit.ImpactPoint.Z);
    return N;
}

void ADockTownsfolk::Walk(uint8 Kind, const TCHAR* Name, float Speed, bool bRing, std::initializer_list<FVector2D> Way, const FLinearColor* Coat, const TCHAR* Voice)
{
    FWalker W; W.Way = TArray<FVector2D>(Way); W.bRing = bRing; W.Speed = Speed; const FVector2D D = W.Way[1] - W.Way[0];
    ADockNPC* N = Stand(Kind, FVector(W.Way[0], 0.f), FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)), Name); if (!N) return;
    if (Voice) N->SetupVoice(Voice);
    if (Coat) for (const TCHAR* Slot : {TEXT("Coat"), TEXT("Jerkin"), TEXT("Vest"), TEXT("Gambeson"), TEXT("Bodice"), TEXT("Skirt")}) N->TintSlot(Slot, *Coat);
    N->BeginWalker(Kind == U(K::WardLady) || Kind == U(K::WardElfLady), true); W.N = N; Walkers.Add(W);
}

ADockTownsfolk* ADockTownsfolk::Open(UWorld* World)
{
    auto* F = World->SpawnActor<ADockTownsfolk>(); if (!F) return nullptr;
    const FLinearColor Rust(.24f, .09f, .045f), Moss(.09f, .13f, .055f), Slate(.075f, .10f, .15f), Wine(.17f, .03f, .05f);
    // ---- the docks: errands along the wharf, the streets and the plaza
    F->Walk(U(K::WardApprentice), TEXT("Dockhand"), 104.f, false, {{-550, -430}, {-1100, -430}, {-1100, -1450}, {-1100, -2150}, {-540, -2150}}, &Rust);
    F->Walk(U(K::WardGentleman), TEXT("Clerk"), 98.f, false, {{-1110, 2300}, {-300, 2300}, {750, 2300}, {750, 1800}, {-1150, 1800}}, &Slate, TEXT("FolkGoodDay"));
    F->Walk(U(K::WardDwarfWoman), TEXT("Porter"), 72.f, false, {{750, 3300}, {-200, 3300}, {-1110, 3300}, {-1110, 2300}}, nullptr, TEXT("FolkCabbage"));
    F->Walk(U(K::WardHalflingMan), TEXT("Halfling"), 66.f, false, {{-700, -2450}, {-150, -2560}, {680, -2560}, {690, -3700}, {260, -3900}}, &Moss, TEXT("FolkPie"));
    F->Walk(U(K::WardLady), TEXT("Townswoman"), 88.f, false, {{-560, -2560}, {-420, -3320}, {-40, -3560}, {140, -3950}, {260, -4100}, {260, -4560}, {260, -5400}}, nullptr, TEXT("FolkHello"));
    F->Walk(U(K::Guard), TEXT("Guard"), 92.f, false, {{1000, 3080}, {1450, 3080}, {1900, 3060}, {2230, 3060}}, nullptr, TEXT("WardGuard"));
    // ---- Merchants' Ward: Gate Street, the square, the bakers' lane, the garden
    F->Walk(U(K::WardGentleman), TEXT("Gentleman"), 100.f, false, {{200, -4560}, {200, -5700}, {250, -6300}, {250, -6600}, {520, -6780}, {840, -7100}, {880, -7600}}, nullptr, TEXT("FolkOften"));
    F->Walk(U(K::WardElfLady), TEXT("Elf"), 92.f, true, {{460, -6950}, {370, -7170}, {150, -7270}, {-70, -7170}, {-160, -6950}, {-70, -6730}, {150, -6640}, {370, -6730}}, nullptr, TEXT("FolkHello"));
    F->Walk(U(K::WardDwarfMerchant), TEXT("Dwarf"), 70.f, false, {{-2040, -5575}, {-1000, -5575}, {-600, -5575}, {-20, -5575}, {330, -5600}, {330, -4700}});
    F->Walk(U(K::WardGnomeWoman), TEXT("Gnome"), 58.f, false, {{-945, -5700}, {-945, -6150}, {-700, -6260}, {-420, -6560}, {-420, -7000}, {-520, -7180}}, nullptr, TEXT("FolkBusy"));
    F->Walk(U(K::WardApprentice), TEXT("Apprentice"), 108.f, false, {{330, -4500}, {330, -6150}, {600, -6280}, {900, -6400}, {900, -7300}, {980, -7700}, {1000, -8500}}, nullptr, TEXT("FolkLovely"));
    F->Walk(U(K::WardHalflingWoman), TEXT("Halfling"), 64.f, false, {{-640, -7000}, {-820, -7250}, {-840, -7600}, {-340, -7640}, {200, -7640}}, &Wine, TEXT("FolkBusy"));
    // ---- behind the stalls and at their windows; neighbours; two gates kept
    // (2026-12-31, the user's recordings) each line with who can say it; the dwarf merchants, two of the elves and a few others have none
    const auto Says = [](ADockNPC* N, const TCHAR* Voice) { if (N) N->SetupVoice(Voice); return N; };
    Says(F->Stand(U(K::WardGnomeMan), FVector(-250, -6345, 0), -90.f, TEXT("Gnome")), TEXT("FolkGoat"));
    Says(F->Stand(U(K::WardHalflingMan), FVector(420, -6352, 0), -90.f, TEXT("Halfling")), TEXT("FolkPie"));
    Says(F->Stand(U(K::WardDwarfWoman), FVector(-290, -7585, 0), 95.f, TEXT("Dwarf")), TEXT("FolkCabbage"));
    if (ADockNPC* N = F->Stand(U(K::WardHalflingWoman), FVector(75, -5235, 0), 180.f, TEXT("Halfling"))) N->SetGlanceAt(FVector(8, -5235, 110), true);   // at the toymaker's window
    if (ADockNPC* N = F->Stand(U(K::WardElfLord), FVector(1440, -6330, 0), 0.f, TEXT("Elf"))) Says(N, TEXT("FolkGoodDay"))->SetGlanceAt(FVector(6000, -5600, 60), true);          // looking out to sea
    const auto Talk = [F](ADockNPC* A, ADockNPC* B) { if (A && B) F->Pairs.Add({A, B}); };
    Talk(Says(F->Stand(U(K::WardLady), FVector(905, -6920, 0), -90.f, TEXT("Townswoman")), TEXT("FolkVermin")), F->Stand(U(K::WardElfLord), FVector(905, -7020, 0), 90.f, TEXT("Elf")));
    Talk(F->Stand(U(K::WardDwarfMerchant), FVector(-1590, -6880, WardData::TerraceZ), -90.f, TEXT("Dwarf")), F->Stand(U(K::WardGnomeWoman), FVector(-1590, -6972, WardData::TerraceZ), 90.f, TEXT("Gnome")));
    Talk(F->Stand(U(K::WardApprentice), FVector(218, 2070, 0), 180.f, TEXT("Dockhand")), F->Stand(U(K::WardDwarfMerchant), FVector(120, 2070, 0), 0.f, TEXT("Dwarf")));
    for (const auto& G : {TTuple<K, FVector, float, int32>(K::Guard, FVector(890, -8780, 0), 90.f, 1), TTuple<K, FVector, float, int32>(K::GuardWoman, FVector(1070, -8780, 0), 90.f, 0), TTuple<K, FVector, float, int32>(K::SideGuard, FVector(-2180, -5584, 0), 0.f, 1)})
        if (ADockNPC* N = F->Stand(U(G.Get<0>()), G.Get<1>(), G.Get<2>(), TEXT("Guard"))) Says(N, G.Get<0>() == K::Guard ? TEXT("WardGuard") : G.Get<0>() == K::GuardWoman ? TEXT("WardGuardWoman") : TEXT("AlleyGuard"))->GiveSpear(G.Get<3>());
    // ---- the fisherman, his line in the harbour
    if ((F->Fisher = F->Stand(U(K::WardFisherman), FishAt, 90.f, TEXT("Fisherman"))) != nullptr)
    {
        auto* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")); auto* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        for (int32 I = 0; I < 4; ++I)
        {
            auto* C = NewObject<UStaticMeshComponent>(F); C->SetupAttachment(F->RootComponent); C->SetStaticMesh(I < 3 ? Cyl : Ball); C->SetMaterial(0, DockSurface(I == 3 ? TEXT("Rose") : I == 2 ? TEXT("White") : TEXT("WoodLight")));
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(I < 2); C->RegisterComponent(); F->Rod.Add(C);
        }
        Says(F->Fisher, TEXT("FolkLovely")); F->Fisher->SetPole(FVector(0, .74f, .67f), 1.f, -4.f); F->Fisher->SetGlanceAt(FishAt + FVector(20, 230, SeaZ), true);
    }
    // ---- Bobert, on his feet, waiting where the bakery's alley ends (his words: the 2D game's, data/dialogue/waterdeep_docks.json)
    if ((F->Bobert = F->Stand(U(K::BobertAwake), WardData::Bobert, 90.f, TEXT("Bobert"))) != nullptr)
    {
        F->Bobert->Tags.Add(TEXT("BobertAwake"));
        F->Bobert->SetupVoice(TEXT("Bobert")); F->Bobert->TalkOnAfter(.9f);   // (2026-12-30: the user's two recordings; ReadyToTalk says which)
    }
    // what these three say belongs to the first morning (the gate shut, the sewer open): the guards at the open gate say what the
    // ward's do (2026-12-31); the market woman is quiet until the user gives her a new line
    for (TActorIterator<ADockNPC> E(World); E; ++E) if (E->ActorHasTag(TEXT("MarketWoman"))) E->Lines.Reset(); else if (E->ActorHasTag(TEXT("DockGuard"))) E->SetupVoice(TEXT("WardGuard")); else if (E->ActorHasTag(TEXT("DockGuardB"))) E->SetupVoice(TEXT("WardGuardWoman"));
        else if (E->ActorHasTag(TEXT("Dwarf"))) E->SetupVoice(TEXT("DwarfReturned")); else if (E->ActorHasTag(TEXT("Alchemist"))) E->SetupVoice(TEXT("AlchemistReturned"));   // (2026-12-31, the user's recordings)
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FOLK_OPEN people=%d walkers=%d pairs=%d fisherman=%d bobert=%d"), F->People.Num(), F->Walkers.Num(), F->Pairs.Num(), F->Fisher != nullptr, F->Bobert != nullptr);
    return F;
}

void ADockTownsfolk::TickWalker(FWalker& W, const FVector& Rat, float Dt)
{
    ADockNPC* N = W.N.Get(); if (!N) return; const FVector P = N->GetActorLocation(); const FVector2D Here(P);
    if (W.Rest > 0.f) { W.Rest -= Dt; N->SetWalk(FVector::ZeroVector, 0.f); return; }
    const FVector2D Goal = W.Way[W.To]; FVector2D D = Goal - Here; const float Left = float(D.Size());
    if (Left < 34.f || W.Stuck > 3.5f)
    {
        // the next place on the way; at either end, a while there. Where something stands in the way, back the way they came
        if (W.Stuck > 3.5f) { ++W.Turned; W.Step = -W.Step; UE_LOG(LogTemp, Display, TEXT("CHUCK_FOLK_TURNED %s at=%s to=%s n=%d"), *N->DisplayName, *Here.ToString(), *Goal.ToString(), W.Turned); } W.Stuck = 0.f;
        const int32 C = W.Way.Num(); int32 Next = W.To + W.Step;
        if (W.bRing) Next = (Next + C) % C; else if (Next < 0 || Next >= C) { W.Step = -W.Step; Next = FMath::Clamp(W.To + W.Step, 0, C - 1); W.Rest = FMath::FRandRange(4.f, 11.f); }
        W.To = Next; return;
    }
    D /= FMath::Max(Left, 1.f); const FVector2D Side(-D.Y, D.X); float Lean = 0.f, Pace = 1.f;
    // round whoever is in the way, to the right as people do; for the rat underfoot they step round too, slower
    const auto Round = [&](const FVector& O, float Room, bool bRat) { const FVector2D To = FVector2D(O) - Here; if (FMath::Abs(O.Z - P.Z) > 130.f) return; const float Ahead = float(To | D), Off = float(To | Side); if (Ahead > 0.f && Ahead < 170.f && FMath::Abs(Off) < Room) { Lean += (Off > 6.f ? -1.f : 1.f) * (1.f - Ahead / 210.f); if (bRat) Pace = FMath::Min(Pace, Ahead < 60.f ? 0.f : .65f); } };
    for (const TObjectPtr<ADockNPC>& O : People) if (O && O != N) Round(O->GetActorLocation(), 62.f, false);
    Round(Rat, 48.f, true);
    const FVector2D Go = (D + Side * FMath::Clamp(Lean, -1.f, 1.f)).GetSafeNormal(); N->SetWalk(FVector(Go, 0.f), W.Speed * Pace);
    W.Stuck = N->IsWalkBlocked() && !N->IsBeingTalkedTo() ? W.Stuck + Dt : FMath::Max(0.f, W.Stuck - Dt * .5f);
}

void ADockTownsfolk::TickFishing(float Dt)
{
    // the rod out over the water, dipping a little; now and then he lifts it and lets it down again
    const float C = FMath::Fmod(Clock, 13.f), Lift = C > 10.f ? FMath::Sin((C - 10.f) / 3.f * PI) : 0.f; const FVector Dir = FVector(.06f, .80f - .28f * Lift, .60f + .30f * Lift + .012f * FMath::Sin(Clock * 1.7f)).GetSafeNormal();
    Fisher->SetPole(Dir, 1.f, -4.f + 9.f * Lift); FVector Hands, Along; const bool bHeld = Fisher->GetPole(Hands, Along); for (UStaticMeshComponent* R : Rod) R->SetVisibility(bHeld); if (!bHeld || Rod.Num() < 4) return;
    const FVector Butt = Hands - Along * 42.f, Mid = Hands + Along * 105.f, Tip = Mid + (Along * 105.f - FVector(0, 0, 9.f)); const FVector Bob(FishAt.X + 28.f, FishAt.Y + 232.f - 26.f * Lift, SeaZ + 2.f + 1.6f * FMath::Sin(Clock * 2.1f) + 14.f * Lift);
    const auto Rod2 = [&](int32 I, const FVector& A, const FVector& B, float W) { const FVector D = B - A; Rod[I]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(D).ToQuat(), (A + B) * .5f, FVector(W / 100.f, W / 100.f, D.Size() / 100.f))); };
    Rod2(0, Butt, Mid, 2.6f); Rod2(1, Mid, Tip, 1.3f); Rod2(2, Tip, Bob, .28f); Rod[3]->SetWorldTransform(FTransform(FQuat::Identity, Bob, FVector(.055f)));
}

void ADockTownsfolk::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds); Clock += DeltaSeconds; const APawn* Rat = UGameplayStatics::GetPlayerPawn(this, 0); if (!Rat) return; const FVector At = Rat->GetActorLocation(); const auto* Eyes = UGameplayStatics::GetPlayerCameraManager(this, 0); const FVector Eye = Eyes ? Eyes->GetCameraLocation() : At;   // (a scene or a still may look from elsewhere)
    // whoever is far from him stands still, and farther yet isn't drawn: each is a whole body with real hair
    for (const TObjectPtr<ADockNPC>& N : People) if (N) { const double D = FMath::Min(FVector::DistSquared2D(N->GetActorLocation(), At), FVector::DistSquared2D(N->GetActorLocation(), Eye)); const bool bUp = D < FMath::Square(Awake) || Clock < 1.f; if (N->IsActorTickEnabled() != bUp) N->SetActorTickEnabled(bUp); const bool bHide = D > FMath::Square(Shown); if (N->IsHidden() != bHide) N->SetActorHiddenInGame(bHide); }
    for (FWalker& W : Walkers) if (W.N.IsValid() && W.N->IsActorTickEnabled()) TickWalker(W, At, DeltaSeconds);
    for (const FPair& P : Pairs) if (P.A.IsValid() && P.B.IsValid())
        for (int32 I = 0; I < 2; ++I) { ADockNPC *A = I ? P.B.Get() : P.A.Get(), *B = I ? P.A.Get() : P.B.Get(); A->SetGlanceAt(B->GetActorLocation() + FVector(0, 0, 55.f), FMath::Fmod(Clock + I * 3.f, 11.f) < 8.5f); }
    if (Fisher && Fisher->IsActorTickEnabled()) TickFishing(DeltaSeconds);
    if (Clock > NextReport)
    {
        NextReport += 60.f; int32 Turned = 0; float Least = 1e9f; for (const FWalker& W : Walkers) if (W.N.IsValid()) { Turned += W.Turned; if (W.N->IsActorTickEnabled()) Least = FMath::Min(Least, W.N->GetWalked()); }
        UE_LOG(LogTemp, Display, TEXT("CHUCK_FOLK_WALKED least=%.0f turned_back=%d"), Least, Turned);
    }
}
