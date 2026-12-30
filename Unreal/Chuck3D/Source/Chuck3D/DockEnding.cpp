// The end and the credits (DockEnding.h).
#include "DockEnding.h"
#include "ChuckCharacter.h"
#include "DockGameMode.h"
#include "DockMidday.h"
#include "DockNPC.h"
#include "DockQuarter.h"
#include "DockTownsfolk.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "Components/AudioComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Rendering/SlateRenderer.h"
#include "Sound/SoundWave.h"
#include "Styling/CoreStyle.h"
#include "TimerManager.h"
#include "UnrealClient.h"

int32 ADockEnding::Deaths = 0;
int32 ADockEnding::Chests = 0;
void ADockEnding::Opened(EChest Which) { Chests |= Which; UE_LOG(LogTemp, Display, TEXT("CHUCK_CHEST_OPENED which=%d all=%d"), int32(Which), Chests); }

namespace
{
    // the 2D game's times: six seconds going dark, three of black; the two in the alley, the numbers, THE END
    constexpr float Fade = 6.f, Hold = 3.f, PairFor = 9.f, NumbersFor = 7.f, EndFor = 5.f, BackFor = 2.2f, PageFade = 1.2f, Cross = 1.4f, Fast = 6.f;
    struct FMember { const TCHAR *Name, *Line; };
    struct FSection { const TCHAR *Title, *Place; TArray<FMember> Members; };
    // The 2D game's cast and its words (credits_scene.py CAST), without those who are not in this game.
    const TArray<FSection>& Cast()
    {
        static const TArray<FSection> C = {
            {TEXT("WATERDEEP"), TEXT("Waterdeep"), {{TEXT("Chuck"), TEXT("A rat.")}, {TEXT("Bobert"), TEXT("Himself. Mostly asleep.")}, {TEXT("The Dock Worker"), TEXT("Still here.")}, {TEXT("The Market Woman"), TEXT("No handouts.")}, {TEXT("The Guards"), TEXT("Stick to the docks, rat.")},
                {TEXT("The Fisherman"), TEXT("They're not biting.")}, {TEXT("The Blacksmith"), TEXT("Does not shoe rats.")}, {TEXT("The Alchemist"), TEXT("No samples.")}, {TEXT("The Sailor"), TEXT("Walkin' on the sea...")}}},
            {TEXT("THE SEWER"), TEXT("Sewer"), {{TEXT("The Rats"), TEXT("No relation.")}, {TEXT("The Zombies"), TEXT("Slow.")}}},
            {TEXT("THE TAVERN"), TEXT("Tavern"), {{TEXT("The Bartender"), TEXT("Mentioned the cheese.")}, {TEXT("The Cheese"), TEXT("It is cheese.")}}},
            {TEXT("CHULT"), TEXT("Chult"), {{TEXT("The Raptors"), TEXT("Not slow.")}, {TEXT("The Massive Dinosaur"), TEXT("Big.")}}},
            {TEXT("THE TEMPLE"), TEXT("Temple"), {{TEXT("The Skeletons"), TEXT("Rattling.")}, {TEXT("The Snakes"), TEXT("In a temple. Naturally.")}, {TEXT("The Beholder"), TEXT("Kept its eye off them.")}, {TEXT("The Fighter"), TEXT("Held the line.")}, {TEXT("The Wizard"), TEXT("Needed another minute.")}, {TEXT("The Ranger"), TEXT("Kept them off him.")}}},
            {TEXT("THE SHIP"), TEXT("Ship"), {{TEXT("The Pirate Chef"), TEXT("Come er' you little bugger!")}, {TEXT("The Seated Pirate"), TEXT("Never seen a rat in a coat.")}, {TEXT("The Concertina Pirate"), TEXT("Still considering it.")}, {TEXT("The Cheering Pirate"), TEXT("Don't mind Jeffries.")},
                {TEXT("The Dancing Pirate"), TEXT("Other half's his.")}, {TEXT("Jeffries"), TEXT("Don't go into the purple!")}, {TEXT("The Swordsmen"), TEXT("Busy.")}, {TEXT("The Captain"), TEXT("The plank.")}}},
            {TEXT("PHLEGETHOS"), TEXT("Phlegethos"), {{TEXT("The Lemures"), TEXT("Lumpy.")}, {TEXT("The Fire Snakes"), TEXT("Snakes, but on fire.")}, {TEXT("The Flameskulls"), TEXT("Skulls, but on fire.")}, {TEXT("The Spined Devils"), TEXT("Spiny.")}, {TEXT("The Pit Fiend"), TEXT("Enormous.")}}},
            {TEXT("THE FEYWILD"), TEXT("Feywild"), {{TEXT("The Redcaps"), TEXT("Red caps.")}, {TEXT("The Thorn Mites"), TEXT("Small. Thorny.")}, {TEXT("The Spitting Orchids"), TEXT("Spitting.")}, {TEXT("The Lantern Moths"), TEXT("Glowing.")}, {TEXT("The Displacer Beasts"), TEXT("Not where they look.")}}},
            {TEXT("ZEPHYROS"), TEXT("Zephyros"), {{TEXT("Zephyros"), TEXT("Hello little friend!")}, {TEXT("The Griffons"), TEXT("Nesting.")}}},
            {TEXT("THE CITY"), TEXT("City"), {{TEXT("The Businessmen"), TEXT("Ah! A rat!")}, {TEXT("The Woman in Red"), TEXT("Ah! A rat!")}, {TEXT("The Homeless Man"), TEXT("Hey there buddy!")}, {TEXT("The Raccoons"), TEXT("Distant relations.")}, {TEXT("The Sewer Crocodile"), TEXT("It's true.")},
                {TEXT("The Police"), TEXT("Called about a rat.")}, {TEXT("Animal Control"), TEXT("Also called about a rat.")}, {TEXT("Traffic"), TEXT("Did not stop.")}}},
            {TEXT("THE CABIN"), TEXT("Cabin"), {{TEXT("The Lights"), TEXT("Said something. Unclear what.")}, {TEXT("The Goose"), TEXT("Winked. Probably.")}}},
            {TEXT("THE DESERT"), TEXT("Desert"), {{TEXT("The Orcs"), TEXT("Camping.")}, {TEXT("The Knights"), TEXT("Swords out.")}, {TEXT("The Blue Dragon"), TEXT("Lightning, mostly.")}, {TEXT("The Red Dragon"), TEXT("Fire, entirely.")}}},
            {TEXT("AND"), TEXT("Waterdeep"), {{TEXT("Premium Buhetian Halfling Leaf"), TEXT("Three cartons.")}}}};
        return C;
    }
    // in the 1080-line page's own units
    constexpr float PageH = 1080.f, TitleH = 96.f, MemberH = 118.f, Gap = 230.f;
    float Height(int32 To = -1) { float Y = PageH; const auto& C = Cast(); for (int32 I = 0; I < C.Num() && I != To; ++I) Y += TitleH + C[I].Members.Num() * MemberH + Gap; return Y; }
    float Smooth(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3.f - 2.f * X); }
    TWeakObjectPtr<ADockEnding> Live;
}

ADockEnding::ADockEnding() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
ADockEnding* ADockEnding::Playing() { return Live.Get(); }
float ADockEnding::Roll() const { return FMath::Max(30.f, Length - PairFor - NumbersFor - EndFor); }

void ADockEnding::Begin(AChuckCharacter* Who, ADockNPC* Bob)
{
    if (!Who || !Bob || Live.IsValid() || Who->bCutscene) return; UWorld* World = Who->GetWorld();
    auto* E = World->SpawnActor<ADockEnding>(); if (!E) return; Live = E; E->Chuck = Who; E->Bobert = Bob; Who->TakeForScene(); Who->AddTickPrerequisiteActor(E);
    E->Home = Who->GetActorLocation(); E->HomeYaw = Who->GetActorRotation().Yaw; Bob->Lines.Reset();   // (he has said it)
    E->Camera = World->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator); auto* Lens = E->Camera->GetCameraComponent(); Lens->bConstrainAspectRatio = false;
    Lens->PostProcessBlendWeight = 1.f; Lens->PostProcessSettings.bOverride_DepthOfFieldFstop = true; Lens->PostProcessSettings.DepthOfFieldFstop = 5.6f; Lens->PostProcessSettings.bOverride_DepthOfFieldFocalDistance = true; Lens->PostProcessSettings.DepthOfFieldFocalDistance = 260.f;
    for (const FSection& S : Cast()) { auto* T = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Art/Credits/T_Credits_%s.T_Credits_%s"), S.Place, S.Place)); if (!T) UE_LOG(LogTemp, Error, TEXT("CHUCK_ENDING_MISSING %s"), S.Place); E->Places.Add(T); }
    if (auto* W = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SW_CreditsSka.SW_CreditsSka"))) { E->Length = W->Duration; E->Song = UGameplayStatics::CreateSound2D(World, W, .8f, 1.f, 0.f, nullptr, false, false); if (E->Song) { E->Song->bOverridePriority = true; E->Song->Priority = 100.f; } } else UE_LOG(LogTemp, Error, TEXT("CHUCK_ENDING_MISSING song"));
    if (auto* Mode = World->GetAuthGameMode<ADockGameMode>()) Mode->FadeOutMusic(Fade);
    E->Pose(0.f); if (auto* PC = Cast<APlayerController>(Who->GetController())) PC->SetViewTargetWithBlend(E->Camera, 2.6f, VTBlend_EaseInOut, 2.f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_ENDING_BEGIN song=%.1f roll=%.1f height=%.0f deaths=%d cigarettes=%d"), E->Length, E->Roll(), Height(), Deaths, Who->GetCigarettes());
}

void ADockEnding::Turn(EPage To)
{
    static const TCHAR* Names[] = {TEXT("Dark"), TEXT("Cast"), TEXT("Pair"), TEXT("Numbers"), TEXT("TheEnd"), TEXT("Back")}; Page = To; Clock = 0.f; UE_LOG(LogTemp, Display, TEXT("CHUCK_ENDING_PAGE %s"), Names[int32(To)]);
    AChuckCharacter* C = Chuck.Get(); if (To == EPage::Cast && Song) Song->Play();
    if (To == EPage::Pair && C)
    {   // side by side at the end of the alley, both looking out of it
        const FVector Bob = Bobert.IsValid() ? Bobert->GetActorLocation() : WardData::Bobert; C->SetActorLocationAndRotation(FVector(Bob.X + 62.f, Bob.Y + 26.f, 36.f), FRotator(0, 97.f, 0)); C->SetClip(AChuckCharacter::EClip::SmokeLoop, 6.2f, 0.f); Smoke = 6.2f;
        if (auto* PC = Cast<APlayerController>(C->GetController())) { PC->SetViewTarget(Camera); if (PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame(); }
    }
    if (To == EPage::Back) Finish();
}

void ADockEnding::Pose(float Dt)
{
    const FVector Bob = Bobert.IsValid() ? Bobert->GetActorLocation() : WardData::Bobert; AChuckCharacter* C = Chuck.Get(); FVector At, To; float Fov;
    if (Page == EPage::Pair)
    {
        const float K = Clock / PairFor; At = Bob + FVector(64.f - 8.f * K, 300.f + 26.f * K, -26.f); To = Bob + FVector(30.f, 0.f, -26.f); Fov = 40.f; Smoke += Dt;
        if (C) { const float Before = C->BaseTime; C->BaseTime = Smoke; for (const float B : {8.f, 14.7f}) if (Before < B && Smoke >= B) C->Exhale(B < 10.f ? 1.6f : 2.2f); }
    }
    else
    {   // from the mouth of the alley, drawing slowly back
        const float K = Smooth(Clock / (Fade + 1.f)); At = Bob + FVector(26.f, 250.f + 90.f * K, 6.f + 22.f * K); To = Bob + FVector(0.f, 0.f, -18.f); Fov = 58.f;
        if (C) { if (C->Base != AChuckCharacter::EClip::Idle) C->SetClip(AChuckCharacter::EClip::Idle, 0, .3f); C->BaseTime += Dt; }
    }
    Camera->SetActorLocationAndRotation(At, (To - At).Rotation()); Camera->GetCameraComponent()->SetFieldOfView(Fov); Camera->GetCameraComponent()->PostProcessSettings.DepthOfFieldFocalDistance = float(FVector::Dist(At, To));
}

void ADockEnding::Finish()
{
    if (Song && Song->IsPlaying()) Song->FadeOut(2.5f, 0.f);
    if (AChuckCharacter* C = Chuck.Get()) C->EndDocksReturn(Home, HomeYaw);
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADockGameMode>()) Mode->PlayDocks();
}

void ADockEnding::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds); AChuckCharacter* C = Chuck.Get(); auto* PC = C ? Cast<APlayerController>(C->GetController()) : nullptr; if (!C || !PC) { Destroy(); return; }
    float Dt = FMath::Min(DeltaSeconds, .1f); static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("ChuckEndingTest"));
    const bool bHurry = PC->IsInputKeyDown(EKeys::F) || PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Top); if (Page == EPage::Cast || Page == EPage::Pair || Page == EPage::Numbers || Page == EPage::TheEnd) if (bHurry || (bTest && Page == EPage::Cast && Clock > 9.f && Clock < Roll() - 9.f)) Dt *= Fast;
    if (PC->WasInputKeyJustPressed(EKeys::Escape) && Page != EPage::Back && !(Page == EPage::Dark && Clock < 1.f)) { bLeft = true; Turn(EPage::Back); return; }
    Clock += Dt;
    switch (Page)
    {
    case EPage::Dark: Pose(Dt); if (Clock >= Fade + Hold) Turn(EPage::Cast); break;
    case EPage::Cast:
    {
        const float Middle = Clock / Roll() * Height() + PageH * .5f; int32 At = 0; for (int32 I = 0; I < Cast().Num(); ++I) if (Height(I) <= Middle) At = I;
        if (At != Now) { Was = Now; Now = At; Switched = Clock; } if (Clock >= Roll()) Turn(EPage::Pair); break;
    }
    case EPage::Pair: Pose(Dt); if (Clock >= PairFor) Turn(EPage::Numbers); break;
    case EPage::Numbers: if (Clock >= NumbersFor) Turn(EPage::TheEnd); break;
    case EPage::TheEnd: if (Clock >= EndFor) Turn(EPage::Back); break;
    case EPage::Back: if (Clock >= BackFor) { UE_LOG(LogTemp, Display, TEXT("CHUCK_ENDING_DONE left=%d"), bLeft); Live.Reset(); if (Camera) Camera->SetLifeSpan(2.f); Destroy(); } break;
    }
}

bool ADockEnding::Draw(AHUD* Hud, UCanvas* Canvas) { ADockEnding* E = Live.Get(); if (!E || !Canvas || !Hud || E->GetWorld() != Hud->GetWorld()) return false; E->Paint(Canvas); return true; }

void ADockEnding::Paint(UCanvas* Canvas)
{
    const float W = Canvas->SizeX, H = Canvas->SizeY, S = H / PageH;
    const auto Veil = [&](float A) { if (A > .002f) { FCanvasTileItem T(FVector2D::ZeroVector, GWhiteTexture, FVector2D(W, H), FLinearColor(0, 0, 0, FMath::Clamp(A, 0.f, 1.f))); T.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(T); } };
    if (!Face) { Face = NewObject<UFont>(this); Face->FontCacheType = EFontCacheType::Runtime; } const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    const FLinearColor Gold(FColor(246, 214, 140)), Pale(.94f, .93f, .9f, .78f);
    const auto Text = [&](const FString& Str, float Y, float Size, const FLinearColor& C, bool bBold) { const FSlateFontInfo F = FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", FMath::Max(6, FMath::RoundToInt(Size * S))); const float Wide = Measure->Measure(Str, F).X; FCanvasTextItem I(FVector2D((W - Wide) * .5f, Y * S), FText::FromString(Str), F, C); I.Font = Face; I.EnableShadow(FLinearColor(0, 0, 0, .6f), FVector2D(1.5f, 2.f) * S); Canvas->DrawItem(I); };
    const auto Edges = [&](float For) { return FMath::Max(1.f - Clock / PageFade, (Clock - (For - PageFade)) / PageFade); };
    const float Bar = FMath::Max(0.f, (H - W / 2.2f) * .5f);
    const auto Bars = [&]() { for (const float Y : {0.f, H - Bar}) { FCanvasTileItem T(FVector2D(0, Y), GWhiteTexture, FVector2D(W, Bar + 1), FLinearColor::Black); Canvas->DrawItem(T); } };
    switch (Page)
    {
    case EPage::Dark: Bars(); Veil(Smooth(Clock / Fade)); break;
    case EPage::Cast:
    {
        Veil(1.f); const auto& C = Cast(); const float Up = Clock / Roll() * Height(), In = FMath::Clamp((Clock - Switched) / Cross, 0.f, 1.f);
        const auto Place = [&](int32 I, float A)
        {
            UTexture2D* T = Places.IsValidIndex(I) ? Places[I].Get() : nullptr; if (!T || A <= 0.f) return; const float Top = Height(I), Next = Height(I + 1), Go = FMath::Clamp((Up + PageH - Top) / FMath::Max(1.f, Next - Top + PageH), 0.f, 1.f);
            const float Ratio = float(T->GetSizeX()) / FMath::Max(1, T->GetSizeY()), Tall = FMath::Max(H * 1.12f, W * 1.12f / Ratio), Wide = Tall * Ratio; FCanvasTileItem Item(FVector2D(-(Wide - W) * Go, -(Tall - H) * .5f), T->GetResource(), FVector2D(Wide, Tall), FLinearColor(1, 1, 1, A)); Item.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(Item);
        };
        if (In < 1.f) Place(Was, 1.f); Place(Now, In); Veil(.60f);
        float Y = PageH - Up; for (const FSection& Sec : C) { if (Y > -TitleH && Y < PageH) Text(Sec.Title, Y, 40, Gold, true); Y += TitleH; for (const FMember& M : Sec.Members) { if (Y > -MemberH && Y < PageH) { Text(M.Name, Y, 27, Gold, false); Text(M.Line, Y + 42, 22, Pale, false); } Y += MemberH; } Y += Gap; }
        Veil(1.f - Clock / 2.f); break;
    }
    case EPage::Pair: Bars(); Veil(Edges(PairFor)); break;
    case EPage::Numbers:
    {
        Veil(1.f); const int32 Cigs = Chuck.IsValid() ? Chuck->GetCigarettes() : 0; const FString Died = Deaths == 0 ? TEXT("Not once. Remarkable.") : Deaths == 1 ? TEXT("Just the once.") : Deaths >= 511 ? TEXT("We stopped counting.") : TEXT("Rats have short lives.");
        Text(FString::Printf(TEXT("Deaths: %s"), Deaths >= 511 ? TEXT("a lot") : *FString::FromInt(Deaths)), 400, 32, Gold, false); Text(Died, 452, 24, Pale, false);
        Text(FString::Printf(TEXT("Cigarettes: %s"), Cigs >= 8191 ? TEXT("a lot") : *FString::FromInt(Cigs)), 560, 32, Gold, false); Text(Cigs >= 8191 ? TEXT("Past counting. Worth it.") : Cigs ? TEXT("Worth it.") : TEXT("Not one."), 612, 24, Pale, false); Veil(Edges(NumbersFor)); break;
    }
    case EPage::TheEnd: Veil(1.f); Text(TEXT("THE END"), 496, 52, Gold, true); Veil(Edges(EndFor)); break;
    case EPage::Back: Veil(1.f - Smooth((Clock - .4f) / (BackFor - .4f))); break;
    }
}

void StartDockEndingTest(UWorld* World)
{
    struct FRun { FTimerHandle H; float T = 0.f, At = 0.f; int32 Step = 0, Pages = 0, Shots = 0, Failures = 0; float Jaw = 0.f; bool bLineSeen = false, bThree = false, bSong = false; FVector From; }; auto R = MakeShared<FRun>();
    World->GetTimerManager().SetTimer(R->H, [R, World]()
    {
        auto* C = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World, 0)); ADockTownsfolk* Folk = ADockTownsfolk::Get(World); if (!C || !Folk || !Folk->GetBobert()) return; R->T += FMath::Min(World->GetDeltaSeconds(), .1f); ADockEnding* E = ADockEnding::Playing();
        const auto Shot = [&](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / TEXT("Ending") / FString::Printf(TEXT("%s.png"), Name), true, false); };
        const auto Check = [&](bool bOk, const TCHAR* What) { R->Failures += !bOk; UE_LOG(LogTemp, Display, TEXT("CHUCK_ENDING_CHECK %s %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), What); };
        if (R->Step == 0 && R->T > 4.f) { Check(CheckDockMidday(World), TEXT("midday as it should be")); C->ResetAtLocation(WardData::Bobert + FVector(8, 85, 36.65f)); C->SetActorRotation(FRotator(0, -90, 0)); C->Recenter(); R->Step = 1; R->At = R->T; return; }
        if (R->Step == 1 && R->T > R->At + 1.5f) { ADockNPC* Bob = Folk->GetBobert(); ADockEnding::Chests = ADockEnding::ShipChest | ADockEnding::DesertChest; Bob->ReadyToTalk(); Check(Bob->Lines.Num() == 1, TEXT("two chests: he asks, no more")); ADockEnding::Chests = ADockEnding::AllChests; Bob->ReadyToTalk(); Check(Bob->Lines.Num() == 2 && Bob->GetVoiceSoundCount() == 2, TEXT("three chests: both recordings"));
            Check(C->GetTalkPrompt() == Folk->GetBobert(), TEXT("he can talk to Bobert")); Shot(TEXT("0_Bobert")); C->Interact(); R->Step = 2; R->At = R->T; return; }
        if (R->Step == 2)   // (2026-12-30: he talks it all through by himself, the second recording after a pause, and the end follows)
        {
            FString Who, Line; const float Since = R->T - R->At;
            if (C->GetDialogue(Who, Line)) { R->bLineSeen |= Line.Contains(TEXT("Where have you been")); R->bThree |= Line.Contains(TEXT("Three cartons")); R->Jaw = FMath::Max(R->Jaw, Folk->GetBobert()->GetJawOpen()); }
            if (Since > 1.8f && !(R->Shots & 512)) { R->Shots |= 512; Shot(TEXT("0_Bobert_Says")); } if (R->bThree && !(R->Shots & 1024)) { R->Shots |= 1024; Shot(TEXT("0_Bobert_Three")); }
            if (Since > 30.f) { Check(false, TEXT("his talk leads to the end by itself")); C->Interact(); }
            if (ADockEnding::Playing()) { UE_LOG(LogTemp, Display, TEXT("CHUCK_ENDING_TALK seconds=%.1f jaw=%.1f"), Since, R->Jaw); Check(Since > 14.f && Since < 20.f, TEXT("he took his time")); Check(R->Jaw > 2.f, TEXT("his mouth moved")); Check(R->bLineSeen && R->bThree, TEXT("his lines were shown")); R->Step = 3; R->At = R->T; }
            return;
        }
        if (R->Step == 3)
        {
            if (E) { const int32 P = int32(E->GetPage()); if (!(R->Pages & (1 << P))) { R->Pages |= 1 << P; R->At = R->T; } const float Since = R->T - R->At; static const float When[] = {3.f, 7.f, 3.5f, 3.f, 2.5f, 9.f}; static const TCHAR* Names[] = {TEXT("1_Dark"), TEXT("2_Cast"), TEXT("4_Pair"), TEXT("5_Numbers"), TEXT("6_TheEnd"), TEXT("7_Back")};
                if (Since > When[P] && !(R->Shots & (1 << P))) { R->Shots |= 1 << P; Shot(Names[P]); } if (P == 1 && Since > 15.f && !(R->Shots & 256)) { R->Shots |= 256; Shot(TEXT("3_Cast")); } }
            else { Check(R->Pages == 63, TEXT("every page of the ending was shown")); R->From = C->GetActorLocation(); C->SetTestHoldWorld(FVector(0, 1, 0)); R->Step = 4; R->At = R->T; } if (R->T > 260.f) { Check(false, TEXT("the ending ended")); R->Step = 5; } return;
        }
        if (R->Step == 4 && R->T > R->At + 2.f) { auto* PC = Cast<APlayerController>(C->GetController()); C->SetTestHoldWorld(FVector::ZeroVector); Check(FVector::Dist2D(R->From, C->GetActorLocation()) > 80.f && PC && PC->GetViewTarget() == C, TEXT("he walks on, the player's again")); Check(!C->GetTalkPrompt(), TEXT("Bobert has had his say")); Shot(TEXT("8_Free")); R->Step = 5; R->At = R->T; return; }
        if (R->Step == 5 && R->T > R->At + 1.5f) { R->Step = 6; UE_LOG(LogTemp, Display, TEXT("CHUCK_ENDING_TEST_COMPLETE failures=%d"), R->Failures); FPlatformMisc::RequestExitWithStatus(false, R->Failures ? 1 : 0); }
    }, 1.f / 60.f, true);
}
