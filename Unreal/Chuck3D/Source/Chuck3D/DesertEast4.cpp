// Collided Desert E4. The three fords from desert_east_4.txt become a
// column chain, a gorge wall run and a hand traverse by the northern fall.
#include "DesertSetting.h"
#include "DesertLayout.h"
#include "FeyMesh.h"
#include "PhlegethosCreatures.h"
#include "Components/PointLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/StaticMesh.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "Engine/World.h"

namespace
{
    using Desert::E4Top;
    using Desert::E4Lava;
    using Desert::E4Lane;
    constexpr float South = -1350, North = 4950;
    struct FChannel { float West, East, Phase; };
    constexpr FChannel Rivers[] = {{88400,89625,0}, {91250,92200,2}, {93800,95200,4}};
    // Hold each ford straight at the crossing. Beyond it the river meanders
    // between matching banks, widening toward the broken ends of the slab.
    float Edge(const FChannel& River, float Y, bool bEast)
    {
        const float D = Y - E4Lane;
        const float Bend = FMath::SmoothStep(350.f, 2100.f, FMath::Abs(D));
        return (bEast ? River.East : River.West) + Bend *
            (310.f * FMath::Sin(D / 610.f + River.Phase) + (bEast ? 110.f : -110.f));
    }

    void Sheet(FMapSurf& S, FVector A, FVector B, FVector C, FVector D,
               FVector N, FColor Color, float Scale, float V = 0.f)
    {
        const float U = FVector::Distance(A,B) / Scale, End = V + FVector::Distance(A,D) / Scale;
        const int32 I = S.Vert(A,N,{0,V},Color);
        S.Vert(B,N,{U,V},Color); S.Vert(C,N,{U,End},Color); S.Vert(D,N,{0,End},Color);
        S.TriFacing(I,I+1,I+2,N); S.TriFacing(I,I+2,I+3,N);
    }
}

bool DesertLava7(const FVector& L);   // DesertEast7.cpp
bool DesertLavaSwallows(const FVector& Feet)
{
    if (InDesert(Feet) && DesertLava7(DesertLocal(Feet))) return true;
    if (Feet.Z > E4Lava + 8 || !InDesert(Feet)) return false;
    const FVector P = DesertLocal(Feet);
    if (P.Y < South || P.Y > North || P.X < 87500 || P.X > 96000) return false;
    for (const auto& River : Rivers)
        if (P.X >= Edge(River,P.Y,false) && P.X <= Edge(River,P.Y,true)) return true;
    return false;
}

void ADesertSetting::BuildEast4()
{
    FRandomStream R(130004);
    FMapSurf Stone, Lava, Sea, Sandstone, Shards, Bands;
    const FColor Cold(38,135,95), Hot(154,86,20), Ash(45,90,172), Rust(225,212,198);
    const FVector Up = FVector::UpVector;
    auto Block = [&](float A, float B, float L, float H, float Top, FColor Color)
    {
        Stone.Box(FVector((A+B)*.5f,(L+H)*.5f,(Top+400)*.5f),
                  FVector((B-A)*.5f,(H-L)*.5f,(Top-400)*.5f),0,Color);
    };
    auto Prism = [&](FMapSurf& S, float X, float Y, float Z, float Radius, float Height, FColor Color, int32 Sides=7)
    {
        const float Rim = FMath::Min(18.f,Radius*.09f);
        const FVector2D Profile[] = {{0,0},{Radius-Rim,0},{Radius,-Rim},{Radius*.96f,-Height*.4f},
            {Radius*1.03f,-Height},{0,-Height}};
        const int32 First=S.V.Num();
        const FVector Base(X,Y,Z);
        S.Lathe(Base,Profile,Sides,Color);
        // Sheared facets along the cooling joints. Keep the playable stepping
        // stones flat and the ashlar ruin columns plumb.
        if (Color.A==0 || Color==Ash) return;
        const float Phase=X*.037f+Y*.016f;
        const FQuat Q(Up,Phase);
        for (int32 I=First; I<S.V.Num(); ++I)
        {
            FVector D=Q.RotateVector(S.V[I]-Base);
            const float V=Desert::Noise(D.X/Radius+Phase,D.Y/Radius);
            const float Wear=.77f+.28f*V;
            D.X*=Wear; D.Y*=Wear;
            D.Z+=FMath::Min(Height*.35f,Radius*.65f)*(V-.5f);
            D.X+=D.Z*.055f*FMath::Sin(Phase);
            S.V[I]=Base+D;
            S.N[I]=Q.RotateVector(S.N[I]);
            S.Tan[I].TangentX=Q.RotateVector(S.Tan[I].TangentX);
        }
    };

    // E3's east wall is split at the gate. Overlapping sandstone shoulders
    // meet the first black columns without a lip across the walking line.
    for (int32 Side : {-1,1})
    {
        for (int32 I=0; I<15; ++I)
        {
            const float X=78600+I*500, Radius=R.FRandRange(600,980);
            const float Y=E4Lane+Side*(Radius+R.FRandRange(510,760));
            Prism(Sandstone,X,Y,R.FRandRange(3200,5800),Radius,8500,Rust,11);
        }
        for (int32 I=0; I<8; ++I)
            Prism(Sandstone,80700+R.FRandRange(-400,400),E4Lane+Side*(2150+I*880),R.FRandRange(4800,8200),1200,11000,Rust,11);
    }

    // Continuous black banks with vertical, broken undersides. No sand under
    // the three rivers, so missing a stone actually drops him into the flow.
    constexpr int32 Rows=63;
    for (int32 J=0; J<Rows; ++J)
    {
        const float Y=South+100*J, Y1=Y+100;
        float L=84000, L1=L;
        for (int32 I=0; I<=3; ++I)
        {
            const float H=I==3 ? 100000 : Edge(Rivers[I],Y,false);
            const float H1=I==3 ? 100000 : Edge(Rivers[I],Y1,false);
            const FVector A(L,Y,E4Top), B(H,Y,E4Top), C(H1,Y1,E4Top), D(L1,Y1,E4Top);
            const FVector Drop(0,0,2100);
            // A cool walking line bordered by fractured, still-hot basalt.
            const auto Paint = [&](float X, float RowY) {
                const float Heat = FMath::SmoothStep(100.f,620.f,FMath::Abs(RowY-E4Lane))
                    * Desert::Noise(X/500.f,RowY/330.f);
                return FColor(55+160*Heat,125,95-65*Heat);
            };
            const int32 Count=FMath::CeilToInt((H-L)/180.f);
            for (int32 K=0; K<=Count; ++K)
            {
                for (FVector P : {FMath::Lerp(A,B,double(K)/Count),FMath::Lerp(D,C,double(K)/Count)})
                    Stone.Vert(P,Up,FVector2D(P)/400.,Paint(P.X,P.Y));
                if (K)
                {
                    const int32 Base=Stone.V.Num()-4;
                    Stone.Quad(Base,Base+1,Base+3,Base+2);
                }
            }
            Stone.Face(A,D,D-Drop,A-Drop,-FVector::ForwardVector,Hot);
            Stone.Face(B,C,C-Drop,B-Drop,FVector::ForwardVector,Hot);
            if (!J) Stone.Face(A,B,B-Drop,A-Drop,-FVector::RightVector,Cold);
            if (J==Rows-1) Stone.Face(D,C,C-Drop,D-Drop,FVector::RightVector,Cold);
            if (I==3) break;
            L=Edge(Rivers[I],Y,true); L1=Edge(Rivers[I],Y1,true);
            Sheet(Lava,{H1,Y1,E4Lava},{L1,Y1,E4Lava},{L,Y,E4Lava},{H,Y,E4Lava},
                  Up,FColor(0,65,0),400,(North-Y1)/400);
        }
    }
    // The bank breaks into basalt organ pipes. Keep each side separate at
    // the river mouths so there is no path behind the crossings.
    for (int32 Side : {-1,1})
    {
        for (int32 I=0; I<82; ++I)
        {
            const float X=84200+I*195, Y=E4Lane+Side*R.FRandRange(2700,3260);
            const float Radius=R.FRandRange(150,350);
            bool bMouth=false;
            for (const auto& River : Rivers)
                if (X > Edge(River,Y,false)-Radius && X < Edge(River,Y,true)+Radius) bMouth=true;
            if (bMouth) continue;
            const float Z=E4Top+R.FRandRange(520,1700)*(1.2f+.6f*FMath::Cos(I*.41f));
            Prism(Stone,X,Y,Z,Radius,Z+1500,Cold);
            Prism(Stone,X,Y-Side*Radius,Z*.47f+550,Radius*.6f,3500,Hot);
            for (int32 N=0; N<5; ++N)
            {
                const float Size=R.FRandRange(60,175);
                const float LipY=Y-Side*(Radius+N*125);
                Prism(Stone,X+R.FRandRange(-90,90),LipY,940+Size*(5-N)*.68f,Size,1600,Hot);
            }
        }
    }
    // (2026-12-22, Claude) E4's east wall is gone: E5's courtyard lies past it (DesertEast5.cpp). The draws are kept so every
    // later piece of E4 stays where it was.
    for (int32 I=0; I<18; ++I) { R.FRandRange(0,340); R.FRandRange(3600,6800); }

    // Each stride leaves 60–75 cm of open lava between the bevels.
    for (int32 I=0; I<4; ++I)
        Prism(Stone,88600+I*275,E4Lane+(I%2 ? -18 : 18),E4Top+(I%2 ? 4 : 10),112,550,Ash,8);

    // A 240 cm gap, matching the Phlegethos gorge's first side run.
    Block(91200,91600,1778,1990,E4Top,Ash);
    Block(91840,92250,1778,1990,E4Top,Ash);
    Block(90800,92500,1050,1778,2350,Cold);
    // Narrow mineral bands mark the runnable face and handhold in the shade.
    const FColor Ochre(245,196,128,0);
    Bands.Box({91670,1779,980},{500,1,5},0,Ochre);
    for (int32 I=0; I<11; ++I)
        Prism(Stone,90880+I*150,1350,R.FRandRange(2350,2980),184,3200,Cold);

    // Approach the pale projecting lip facing south, then shimmy east.
    // A recessed wall denies the pull-up until the shelf widens at the exit.
    Block(93750,94300,1700,1990,E4Top,Ash);
    Block(94000,94900,1683,1700,984,Ash);
    Block(93950,94720,1050,1683,2450,Cold);
    Block(94720,95350,1290,1700,984,Ash);
    Block(95100,95450,1330,1820,952,Cold);
    Bands.Box({94445,1701,976},{440,1,7},0,Ochre);
    for (float X : {90900.f,92300.f,94100.f,94600.f})
        for (int32 I=0; I<8; ++I)
            Prism(Stone,X+R.FRandRange(-230,230),R.FRandRange(690,1100),R.FRandRange(1360,2590),R.FRandRange(95,220),2900,Hot);
    for (int32 I=0; I<6; ++I)
        Prism(Stone,94080+I*115,1320,R.FRandRange(2440,2790),155,3000,Cold);

    // Northern cataract, three braided curtains. On the southern lip the
    // channel spills freely into the starfield beneath the slab.
    for (int32 I=0; I<13; ++I)
    {
        const float X=93600+I*145, Z=3900+400*FMath::Cos(I*.7f);
        Prism(Stone,X,4800,Z,290,5700,Hot);
    }
    for (int32 I=0; I<3; ++I)
    {
        const float X=94060+I*235, Y=4490-45*I, W=220+I*18;
        Sheet(Lava,{X,Y,3900},{X+W,Y,3900},{X+W+70,Y-190,E4Lava},{X-60,Y-190,E4Lava},
              -FVector::RightVector,FColor(0,255,0),400);
    }
    for (const auto& River : Rivers)
    {
        const float L=Edge(River,South,false), H=Edge(River,South,true);
        Sheet(Lava,{L,South,E4Lava},{H,South,E4Lava},{H-160,South-260,-3300},{L+100,South-260,-3300},
              -FVector::RightVector,FColor(0,255,0),400);
    }
    Sheet(Sea,{80000,-13000,-3150},{107000,-13000,-3150},{107000,16000,-3150},{80000,16000,-3150},Up,FColor::White,1000);
    // Wind-scoured rubble and broken desert colonnades framing the route.
    for (int32 I=0; I<370; ++I)
    {
        const float X=84200+R.FRand()*14900, Y=E4Lane+R.FRandRange(390,2400)*(I%2 ? -1 : 1);
        bool bLand=true;
        for (const auto& River : Rivers)
            if (X > Edge(River,Y,false)-100 && X < Edge(River,Y,true)+100) bLand=false;
        if (bLand) Prism(Shards,X,Y,E4Top+R.FRandRange(5,32),R.FRandRange(12,65),70,Cold,6);
    }
    for (int32 I=0; I<6; ++I)
    {
        const float X=(I<3 ? 85600 : 97900)+420*(I%3), Y=E4Lane+(I%2 ? 610 : -640);
        Sandstone.Box({X,Y,949},{135,135,50},0,FColor(240,227,207,0));
        Prism(Sandstone,X,Y,1000+R.FRandRange(260,850),82,1000,FColor(240,227,207,0),12);
    }
    // (2026-12-23) Hell's slick round the whole slab: its ragged meeting with the sand at the way in, and its broken south and
    // north lips between the rivers (its east end is the castle's border, DesertEast5.cpp). The old flat sheets' draws are kept, so
    // every later piece stays where it was.
    for (int32 I=0; I<24; ++I) R.FRandRange(160,320);
    {
        TArray<FVector> In;
        for (float Y=South; Y<=North; Y+=90) In.Add({84000+170*FMath::Sin(Y/180),Y,E4Top-8});
        VeilLine(4,In,150,false);
        for (const float Y : {South,North})
        {
            float From=84000;
            for (int32 I=0; I<=3; ++I)
            {
                const float To=I==3 ? 100000 : Edge(Rivers[I],Y,false);
                TArray<FVector> Lip; for (int32 K=0; K<=12; ++K) Lip.Add({FMath::Lerp(From,To,K/12.f),Y,E4Top-8});
                VeilLine(4,Lip,150,false);
                if (I<3) From=Edge(Rivers[I],Y,true);
            }
        }
    }
    // Broken collars interrupt the straight gully edges without adding any
    // collision over the lava. Small outcrops trail off into the sand at entry.
    for (const auto& River : Rivers)
        for (int32 Side : {-1,1})
            for (int32 I=0; I<70; ++I)
            {
                const float Y=South+90*I;
                if (FMath::Abs(Y-E4Lane)<370) continue;
                const float Rad=R.FRandRange(30,110);
                Prism(Shards,Edge(River,Y,Side>0)+Side*Rad*.55f,Y,R.FRandRange(820,927),Rad,385,Hot);
            }
    for (int32 I=0; I<135; ++I)
    {
        const float Y=R.FRandRange(-870,870);
        const float X=84000+170*FMath::Sin(Y/180)+R.FRandRange(-240,170);
        const float Size=R.FRandRange(14,65);
        Prism(Shards,X,E4Lane+Y,902+Size*FMath::Clamp(FMath::Abs(Y)/720.f,.04f,1.f),Size,130,Cold);
    }
    Emit(TEXT("E4Basalt"),Stone,TEXT("/Game/Art/Phlegethos/M_PhlegBasalt.M_PhlegBasalt"),true,true);
    Emit(TEXT("E4Rubble"),Shards,TEXT("/Game/Art/Phlegethos/M_PhlegBasalt.M_PhlegBasalt"),false,true);
    Emit(TEXT("E4Lava"),Lava,TEXT("/Game/Art/Phlegethos/M_PhlegLava.M_PhlegLava"),false,false);
    Emit(TEXT("E4Astral"),Sea,TEXT("/Game/Art/Materials/M_AstralDepth.M_AstralDepth"),false,false);
    Emit(TEXT("E4Gate"),Sandstone,TEXT("M_DesertWeatheredRock"),true,true);
    Emit(TEXT("E4Bands"),Bands,TEXT("M_DesertWeatheredRock"),false,false);
    auto* Rumble=LoadObject<USoundWave>(nullptr,TEXT("/Game/Art/Audio/SFX/SFX_ForgeLoop_00.SFX_ForgeLoop_00"));
    if (!Rumble) ++Missing;
    for (const auto& River : Rivers)
    {
        auto* Glow=NewObject<UPointLightComponent>(this);
        Glow->SetupAttachment(RootComponent);
        Glow->SetRelativeLocation({(River.West+River.East)*.5f,E4Lane+235,970});
        Glow->SetLightColor(FLinearColor(1,.28f,.06f));
        Glow->SetIntensityUnits(ELightUnits::Candelas);
        Glow->SetAttenuationRadius(900); Glow->SetIntensity(88);
        Glow->SetCastShadows(true); Glow->SetVisibility(false); Glow->RegisterComponent(); Day.Add(Glow);
        if (Rumble)
        {
            auto* Audio=NewObject<UAudioComponent>(this);
            Audio->SetupAttachment(RootComponent);
            Audio->SetRelativeLocation(Glow->GetRelativeLocation());
            Audio->bAutoActivate=false; Audio->bAutoDestroy=false;
            Audio->SetSound(Rumble); Audio->SetVolumeMultiplier(.31f); Audio->SetPitchMultiplier(.74f+River.Phase*.04f);
            Audio->bOverrideAttenuation=true;
            auto& Att=Audio->AttenuationOverrides;
            Att.bAttenuate=true; Att.bSpatialize=true; Att.AttenuationShape=EAttenuationShape::Sphere;
            Att.AttenuationShapeExtents=FVector(420,0,0); Att.FalloffDistance=1900;
            Audio->RegisterComponent(); Loops.Add(Audio);
        }
    }
    auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto* Ember=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Phlegethos/M_PhlegEmber.M_PhlegEmber"));
    if (!Plane || !Ember) { ++Missing; return; }
    E4Embers=NewObject<UInstancedStaticMeshComponent>(this,TEXT("E4Cinders"));
    E4Embers->SetupAttachment(RootComponent);
    E4Embers->SetStaticMesh(Plane); E4Embers->SetMaterial(0,Ember);
    E4Embers->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    E4Embers->NumCustomDataFloats=1; E4Embers->SetCastShadow(false); E4Embers->RegisterComponent();
}

void ADesertSetting::TickEast4()
{
    if (!E4Embers) return;
    auto* Cam=UGameplayStatics::GetPlayerCameraManager(this,0);
    if (!Cam) return;
    const FVector Eye=DesertLocal(Cam->GetCameraLocation());
    if (Eye.X<80700 || Eye.X>101000 || FMath::Abs(Eye.Y-E4Lane)>7200)
    {
        if (E4Embers->GetInstanceCount()) E4Embers->ClearInstances();
        return;
    }
    // A local updraft at each river. Reuse the ember shader and heat data
    // from Phlegethos, with short ballistic splashes at the fall's foot.
    const float Clock=GetWorld()->GetTimeSeconds();
    FRandomStream R(13404);
    constexpr int32 Count=720;
    TArray<FTransform> Frames;
    Frames.Reserve(Count);
    const bool Init=!E4Embers->GetInstanceCount();
    for (int32 I=0; I<Count; ++I)
    {
        const auto& River=Rivers[I%3];
        const bool Splash=I>=600;
        const float Age=FMath::Frac(Clock/R.FRandRange(3,8)*(Splash ? 4.f : 1.f)+R.FRand());
        float X=R.FRandRange(River.West,River.East), Y=R.FRandRange(150,3650);
        float Z=E4Lava+Age*R.FRandRange(430,1150);
        X+=130*Age+32*FMath::Sin(I+Age*6);
        if (Splash)
        {
            X=R.FRandRange(94020,94800)+R.FRandRange(-230,230)*Age;
            Y=4250-Age*R.FRandRange(180,540);
            Z=E4Lava+Age*(1-Age)*R.FRandRange(300,1260);
        }
        const FVector P(X,Y,Z);
        const float Size=R.FRandRange(.018f,.052f)*FMath::Sin(PI*Age)*(Splash ? 3.f : 1.f);
        Frames.Emplace(FRotationMatrix::MakeFromZ(Eye-P).ToQuat(),P,FVector(Size));
    }
    if (Init)
    {
        E4Embers->AddInstances(Frames,false,false);
        for (int32 I=0; I<Count; ++I)
            E4Embers->SetCustomDataValue(I,0,I%5 ? .76f : .3f,I==Count-1);
    }
    else E4Embers->BatchUpdateInstancesTransforms(0,Frames,false,true,true);
}

void ADesertSetting::WakeEast4()
{
    E4Devils=0;
    FActorSpawnParameters Params;
    Params.Owner=this;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    // Three looking west, one across the path, after the last ford.
    const FVector Seats[]={{97500,2200,980},{98000,1210,992},{98800,2470,965},{96900,1140,970}};
    for (int32 I=0; I<UE_ARRAY_COUNT(Seats); ++I)
    {
        APhlegSpinedDevil::FPerch P;
        P.Seat=DesertWorld(Seats[I]); P.Yaw=I==3 ? 90.f : 180.f;
        P.Aim=DesertWorld({Seats[I].X-400,E4Lane,935}); P.Delay=I*.65f;
        if (auto* Devil=GetWorld()->SpawnActor<APhlegSpinedDevil>(P.Seat,FRotator(0,P.Yaw,0),Params))
        {
            Devil->Init(P);
            Life.Add(Devil);
            ++E4Devils;
        }
    }
}
