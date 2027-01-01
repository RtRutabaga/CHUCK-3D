// The films of the worlds mending, in the cutscene (Claude, 2027-01-01; HomeFilm.h).
#include "HomeFilm.h"
#include "HomeVortex.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "HAL/FileManager.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SOverlay.h"

TArrayView<const AHomeFilm::FRow> AHomeFilm::Rows()
{
    using namespace HomeTime;
    static const FRow R[] = {{TEXT("chult"), Bar(-4), Bar(-2), Bar(-6) + .9f, 2.f * BarLen - .9f}, {TEXT("temple"), Bar(-2), Bar(0), 0.f, .5f}, {TEXT("ship"), Bar(2), Bar(4), 0.f, .5f}, {TEXT("phlegethos"), Bar(4), Bar(6), 0.f, .5f},
        {TEXT("feywild"), Bar(10), Bar(12), 0.f, .5f}, {TEXT("city"), Bar(12), Bar(14), 0.f, .5f}, {TEXT("cabin"), Bar(14), Bar(16), 0.f, .5f}, {TEXT("desert"), Bar(18), Bar(20), 0.f, .5f}, {TEXT("montage"), Bar(22), Bar(24), 0.f, .2f}, {TEXT("waterdeep"), 999.f, 1000.f, Home - .2f, 0.f}};
    return MakeArrayView(R);
}
int32 AHomeFilm::Find(const TCHAR* Name) { for (int32 I = 0; I < Rows().Num(); ++I) if (!FCString::Stricmp(Rows()[I].Name, Name)) return I; return -1; }

AHomeFilm* AHomeFilm::Make(UWorld* World)
{
    auto* F = World->SpawnActor<AHomeFilm>(); if (!F) return nullptr; const auto R = Rows(); F->Now.SetNum(R.Num());
    for (int32 I = 0; I < R.Num(); ++I)
    {
        FNow& N = F->Now[I]; N.Player = NewObject<UMediaPlayer>(F); N.Player->PlayOnOpen = false; N.Player->SetLooping(false); N.Texture = NewObject<UMediaTexture>(F); N.Texture->AutoClear = true; N.Texture->NewStyleOutput = true; N.Texture->SetMediaPlayer(N.Player); N.Texture->UpdateResource(); F->Kept.Add(N.Player); F->Kept.Add(N.Texture);
        if (!IFileManager::Get().FileExists(*(FPaths::ProjectContentDir() / TEXT("Movies/Home") / R[I].Name + TEXT(".mp4")))) { ++F->Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING film %s"), R[I].Name); }
    }
    return F;
}

void AHomeFilm::Hide()
{
    if (GEngine && GEngine->GameViewport) { if (Full >= 0) GEngine->GameViewport->bDisableWorldRendering = false; if (Frame.IsValid()) GEngine->GameViewport->RemoveViewportWidgetContent(Frame.ToSharedRef()); }
    Full = -1; Frame.Reset(); Picture.Reset();
}
void AHomeFilm::EndPlay(const EEndPlayReason::Type Reason) { Hide(); for (FNow& N : Now) if (N.Player) N.Player->Close(); Super::EndPlay(Reason); }

void AHomeFilm::Stage(float T)
{
    const auto R = Rows(); int32 Want = -1;
    for (int32 I = 0; I < R.Num(); ++I)
    {
        FNow& N = Now[I]; const float First = R[I].Window > 0.f ? R[I].Window : R[I].From, Last = R[I].From > 900.f ? HomeTime::Out + 3.f : R[I].To, Go = R[I].From > 900.f ? First : R[I].From - R[I].Lead;
        if (N.Step == 0 && T >= FMath::Min(First, Go) - 3.f) { N.Step = 1; if (!N.Player->OpenFile(FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Movies/Home") / R[I].Name + TEXT(".mp4")))) UE_LOG(LogTemp, Warning, TEXT("CHUCK_HOME_FILM_BAD %s"), R[I].Name); }
        if (N.Step == 1 && T >= FMath::Min(First, Go) && N.Player->IsReady()) { N.Step = 2; N.Player->Play(); }
        if (N.Step == 2 && T >= Last) { N.Step = 3; N.Player->Close(); }
        if (T >= R[I].From && T < R[I].To) { if (N.Step == 2 && N.Texture->GetWidth() > 2 && N.Player->GetTime() > FTimespan::Zero()) Want = I; }
    }
    if (Want == Full) return; UGameViewportClient* View = GEngine ? GEngine->GameViewport : nullptr; if (!View) return;
    if (Want < 0) { Hide(); return; }
    ++Shown; const float By = T - R[Want].From, Off = float(Now[Want].Player->GetTime().GetTotalSeconds()) - (By + R[Want].Lead); Late += By > .12f; UE_LOG(LogTemp, Display, TEXT("CHUCK_HOME_FILM %s at=%.2f late=%.3f off=%.3f size=%dx%d"), R[Want].Name, T, By, Off, Now[Want].Texture->GetWidth(), Now[Want].Texture->GetHeight());
    Brush = FSlateBrush(); Brush.SetResourceObject(Now[Want].Texture); Brush.ImageSize = FVector2D(Now[Want].Texture->GetWidth(), Now[Want].Texture->GetHeight()); Brush.DrawAs = ESlateBrushDrawType::Image;
    if (!Frame.IsValid())
    {
        // (the picture fills the frame between the scene's bars, as the HUD draws them: to 2.2:1)
        auto Bars = TAttribute<FMargin>::CreateLambda([]() { FVector2D S(1920, 1080); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(S); float K = 1.f; if (GEngine && GEngine->GameViewport) if (const auto W = GEngine->GameViewport->GetDPIScale(); W > 0.f) K = W; return FMargin(0.f, float(FMath::Max(0., (S.Y - S.X / 2.2) * .5)) / K); });
        Frame = SNew(SOverlay).Visibility(EVisibility::HitTestInvisible) + SOverlay::Slot()[SNew(SImage).Image(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).ColorAndOpacity(FLinearColor::Black)]
            + SOverlay::Slot().Padding(Bars)[SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)[SNew(SScaleBox).Stretch(EStretch::ScaleToFill)[SAssignNew(Picture, SImage).Image(&Brush)]]];
        View->AddViewportWidgetContent(Frame.ToSharedRef(), 9000);
    }
    else Picture->SetImage(&Brush);
    Picture->Invalidate(EInvalidateWidgetReason::Layout); Full = Want; View->bDisableWorldRendering = true;
}
