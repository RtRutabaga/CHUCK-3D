#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HomeFilm.generated.h"

class UMediaPlayer;
class UMediaTexture;
class UMaterialInstanceDynamic;
class SImage;

/**
 * The films of the real worlds mending (made by WorldHeal.h, Content/Movies/Home/<name>.mp4), played in the way home's cutscene
 * (Claude, 2027-01-01). Each is opened a little before it is wanted, started just before its cut, and closed after it. While one has the
 * whole picture the live world is not drawn. A film may also be looked at through a rent in the vortex (Texture, M_HomeWindow).
 */
UCLASS()
class CHUCK3D_API AHomeFilm : public AActor
{
    GENERATED_BODY()
public:
    /** From: full picture from this time to To. Window: seen in the vortex from this time (0: not). Lead: how far into the film From is. */
    struct FRow { const TCHAR* Name; float From, To, Window, Lead; };
    static TArrayView<const FRow> Rows();
    static AHomeFilm* Make(UWorld* World);
    /** The films as they are at T. */
    void Stage(float T);
    /** True while a film has the whole picture. */
    bool IsFull() const { return Full >= 0; }
    /** The picture of row I, for a window on it. */
    UMediaTexture* Texture(int32 I) const { return Now.IsValidIndex(I) ? Now[I].Texture : nullptr; }
    static int32 Find(const TCHAR* Name);
    void Hide();
    int32 GetShown() const { return Shown; }
    int32 GetMissing() const { return Missing; }
    int32 GetLate() const { return Late; }
protected:
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    struct FNow { UMediaPlayer* Player = nullptr; UMediaTexture* Texture = nullptr; int32 Step = 0; };
    TArray<FNow> Now; UPROPERTY() TArray<TObjectPtr<UObject>> Kept;
    TSharedPtr<SImage> Picture; TSharedPtr<class SWidget> Frame; FSlateBrush Brush; int32 Full = -1, Shown = 0, Missing = 0, Late = 0;
};
