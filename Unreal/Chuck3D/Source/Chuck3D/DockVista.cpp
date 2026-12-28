#include "DockVista.h"
#include "DockSurface.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

namespace
{
const FVector2D Isle0(7600.f,-17500.f);
float Ground(float X,float Y)
{
    // Three overlapping land masses form one mainland around the north of
    // the harbor. Negative heights let the coastline emerge from the sea.
    const float West=-X-5800.f+700.f*FMath::Sin(Y*.00019f);
    const float North=Y-6100.f+550.f*FMath::Sin(X*.00024f);
    const float East=X-(6500.f+FMath::Max(0.f,-Y)*.65f)+650.f*FMath::Sin(Y*.00028f);
    const float Inland=FMath::Max3(West,North,East);
    const float Rise=FMath::Clamp(Inland/6500.f,0.f,1.f);
    const float Rolling=650.f+380.f*FMath::Sin(X*.00023f+Y*.0001f)+280.f*FMath::Cos(Y*.00031f-X*.00013f);
    const float Ridge=(3000.f+1200.f*FMath::Sin(Y*.00021f)+500.f*FMath::Sin(Y*.00049f))*FMath::Exp(-FMath::Square((X+24000.f)/10000.f))
        +(3300.f+1300.f*FMath::Sin(X*.00017f)+650.f*FMath::Cos(X*.00041f))*FMath::Exp(-FMath::Square((Y-30000.f)/11500.f));
    // A prominent rocky coastal summit above the western city, with a shoulder
    // and a lower inland ridge. Uneven spurs keep the outline from a smooth cone.
    auto Peak=[](float DX,float DY,float RX,float RY,float Height,float Phase)
    {
        const float D=FMath::Sqrt(FMath::Square(DX/RX)+FMath::Square(DY/RY));
        const float A=FMath::Atan2(DY,DX);
        const float Spur=1+.12f*FMath::Sin(A*5+Phase)+.055f*FMath::Sin(A*9-Phase);
        const float T=FMath::Clamp(1-D/Spur,0.f,1.f);
        const float Gullies=1+.07f*FMath::Sin(A*13+Phase+D*8)*T*(1-T);
        // (2026-12-28) crags: ridged noise, more of it the higher up
        const FVector2D Q(DX/2300.f+Phase*7.f,DY/2300.f);const float Crag=(1-2*FMath::Abs(FMath::PerlinNoise2D(Q)))*.6f+(1-2*FMath::Abs(FMath::PerlinNoise2D(Q*2.3f)))*.28f+(1-2*FMath::Abs(FMath::PerlinNoise2D(Q*5.1f)))*.12f;
        return Height*FMath::Pow(T,1.45f)*Gullies*(1+.26f*Crag*FMath::Min(1.f,T*2.2f));
    };
    const float Mountain=FMath::Max3(Peak(X+32000,Y-6500,15500,14500,12000,.7f),
        Peak(X+36000,Y-15500,12500,10000,8000,2.1f),Peak(X+27000,Y+4300,11000,9500,6500,1.6f));
    const float Isle=Peak(X-Isle0.X,Y-Isle0.Y,3000,2300,1500,2.6f)+Peak(X-Isle0.X-1500,Y-Isle0.Y+900,1500,1300,700,.4f);   // (2026-12-28) the fortress's rock in the bay
    return -180.f+Isle+FMath::Clamp(Inland*.18f,0.f,380.f)+Rise*(Rolling+Ridge+Mountain);
}
}

void BuildCoastalVista(UWorld* World)
{
    FActorSpawnParameters Named; Named.Name=TEXT("DockVista"); Named.NameMode=FActorSpawnParameters::ESpawnActorNameMode::Requested; auto* Owner=World->SpawnActor<AActor>(Named); Owner->Tags.Add(TEXT("CoastalVista"));
    auto* Root=NewObject<USceneComponent>(Owner); Owner->SetRootComponent(Root); Root->RegisterComponent();
    // About 25k vertices for the whole distant countryside; no physics cooking.
    auto* Terrain=NewObject<UProceduralMeshComponent>(Owner); Terrain->SetupAttachment(Root);
    Terrain->SetCollisionEnabled(ECollisionEnabled::NoCollision); Terrain->SetCastShadow(false);
    Terrain->RegisterComponent();
    TArray<FVector> V,N; TArray<int32> Indices; TArray<FVector2D> UV; TArray<FLinearColor> Colors;
    constexpr int32 NX=231, NY=226; constexpr float Step=400.f;
    for(int32 Y=0;Y<NY;++Y) for(int32 X=0;X<NX;++X)
    {
        const float WX=-52000+X*Step,WY=-40000+Y*Step,H=Ground(WX,WY);
        V.Add(FVector(WX,WY,H)); UV.Add(FVector2D(WX/3000,WY/3000));
        const FVector Normal=FVector(Ground(WX-100,WY)-Ground(WX+100,WY),Ground(WX,WY-100)-Ground(WX,WY+100),200).GetSafeNormal();
        N.Add(Normal);
        const float Variation=.5f+.5f*FMath::Sin(WX*.00065f)*FMath::Cos(WY*.00048f);
        FLinearColor C=FMath::Lerp(FLinearColor(.105f,.15f,.085f),FLinearColor(.24f,.25f,.13f),Variation);
        if(H<130) C=FMath::Lerp(FLinearColor(.27f,.24f,.19f),C,FMath::Clamp((H+40)/170,0.f,1.f));
        if(Normal.Z<.90f) C=FLinearColor(.24f,.25f,.25f);
        const float Rock=FMath::Max(1-Normal.Z,FMath::Clamp((H-4500)/6500,0.f,1.f));
        const float Strata=.5f+.5f*FMath::Sin(H*.002f+WX*.0004f+FMath::Sin(WY*.0007f)*2);
        const FLinearColor RockColor=FMath::Lerp(FLinearColor(.20f,.215f,.21f),FLinearColor(.39f,.37f,.31f),Variation*.5f+Strata*.5f);
        C=FMath::Lerp(C,RockColor,FMath::Clamp(Rock*1.7f,0.f,1.f));
        Colors.Add(C);
    }
    for(int32 Y=0;Y<NY-1;++Y) for(int32 X=0;X<NX-1;++X)
    {
        const int32 A=Y*NX+X,B=A+1,C=A+NX,D=C+1;
        // This submerged vista seabed must not cross the playable pantry.
        if(V[B].X>-310 && V[A].X<310 && V[C].Y>420 && V[A].Y<990) continue;
        Indices.Append({A,C,B,B,C,D});   // (facing up: the new land is one-sided)
    }
    Terrain->CreateMeshSection_LinearColor(0,V,Indices,N,UV,Colors,TArray<FProcMeshTangent>(),false);
    Terrain->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Waterdeep/M_WdLand.M_WdLand")));

    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Cone=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
    auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    TMap<FString,UInstancedStaticMeshComponent*> Batches;
    auto Shape=[&](FVector P,FVector Size,const TCHAR* Mat,FRotator Rot=FRotator::ZeroRotator,bool Spire=false)
    {
        const FString Key=FString(Mat)+(Spire?TEXT("cone"):TEXT("cube"));
        auto*& B=Batches.FindOrAdd(Key);
        if(!B) { B=NewObject<UInstancedStaticMeshComponent>(Owner); B->SetupAttachment(Root); B->SetStaticMesh(Spire?Cone:Cube);
            B->SetMaterial(0,DockSurface(Mat));
            B->SetCollisionEnabled(ECollisionEnabled::NoCollision); B->SetCastShadow(false); B->RegisterComponent(); }
        B->AddInstance(FTransform(Rot,P,Size/100.f));
    };
    auto Solid=[&](UStaticMesh* Mesh,FVector P,FVector Size,const TCHAR* Mat,FRotator Rot=FRotator::ZeroRotator)
    {
        const FString Key=FString(Mat)+Mesh->GetName()+TEXT("_far"); auto*& B=Batches.FindOrAdd(Key);
        if(!B) { B=NewObject<UInstancedStaticMeshComponent>(Owner); B->SetupAttachment(Root); B->SetStaticMesh(Mesh); if(Mat[0]) B->SetMaterial(0,DockSurface(Mat));
            B->SetCollisionEnabled(ECollisionEnabled::NoCollision); B->SetCastShadow(false); B->RegisterComponent(); }
        B->AddInstance(FTransform(Rot,P,Size/100.f));
    };
    // (2026-12-28) The city's great places, seen over its roofs (the Realms' Waterdeep: its castle on the mountain's shoulder,
    // the many-towered palace, a black tower without a door, the domes of its temples, a fortress on the rock in the bay).
    auto Battlements=[&](FVector A,FVector B,float Top,float Wide,const TCHAR* Mat)
    { const FVector D=(B-A);const float L=D.Size2D();const FRotator R(0,D.Rotation().Yaw,0);for(float X=40;X<L;X+=130) Shape(A+D/L*X+FVector(0,0,Top+35-A.Z),FVector(70,Wide,70),Mat,R); };
    auto Tower=[&](FVector P,float Radius,float High,const TCHAR* Mat,const TCHAR* Cap,float CapHigh=0)
    {
        Solid(Cylinder,P+FVector(0,0,High*.5f-150),FVector(Radius*2,Radius*2,High+300),Mat);
        Solid(Cylinder,P+FVector(0,0,High-30),FVector(Radius*2.3f,Radius*2.3f,70),Mat);
        for(float Z=High*.35f;Z<High-120;Z+=High*.21f) for(int32 I=0;I<6;++I) { const float A=I*PI/3+Z; Shape(P+FVector(FMath::Cos(A)*Radius,FMath::Sin(A)*Radius,Z),FVector(12,34,90),TEXT("Glass"),FRotator(0,FMath::RadiansToDegrees(A),0)); }
        if(CapHigh>0) { Solid(Cone,P+FVector(0,0,High+CapHigh*.5f),FVector(Radius*2.6f,Radius*2.6f,CapHigh),Cap); Shape(P+FVector(0,0,High+CapHigh+45),FVector(14,14,130),TEXT("Amber")); }
        else for(int32 I=0;I<10;++I) { const float A=I*PI/5; Shape(P+FVector(FMath::Cos(A)*Radius,FMath::Sin(A)*Radius,High+38),FVector(40,Radius*.34f,76),Mat,FRotator(0,FMath::RadiansToDegrees(A),0)); }
    };
    auto Wall=[&](FVector A,FVector B,float High,float Wide,const TCHAR* Mat)
    { const float Base=FMath::Min(A.Z,B.Z);const FVector M=(A+B)*.5f;const FRotator R(0,(B-A).Rotation().Yaw,0);const float Top=FMath::Max(A.Z,B.Z)+High;Shape(FVector(M.X,M.Y,(Base-300+Top)*.5f),FVector((B-A).Size2D(),Wide,Top-Base+300),Mat,R);Battlements(FVector(A.X,A.Y,0),FVector(B.X,B.Y,0),Top,Wide,Mat); };
    auto Castle=[&](FVector2D At,float Yaw,float Scale,const TCHAR* Mat,const TCHAR* Cap)
    {
        const FRotator R(0,Yaw,0);auto Q=[&](float X,float Y){const FVector V=R.RotateVector(FVector(X,Y,0)*Scale);const float PX=At.X+V.X,PY=At.Y+V.Y;return FVector(PX,PY,FMath::Max(0.f,Ground(PX,PY)));};
        const FVector C[]={Q(-1500,-1000),Q(-300,-1250),Q(1300,-900),Q(1500,700),Q(100,1200),Q(-1400,900)};
        for(int32 I=0;I<6;++I) { Wall(C[I],C[(I+1)%6],800*Scale,130*Scale,Mat); Tower(C[I],230*Scale,(1250+(I%3)*180)*Scale,Mat,Cap,I%2?520*Scale:0); }
        const FVector K=Q(0,0);Shape(K+FVector(0,0,900*Scale),FVector(1300,900,2300)*Scale,Mat,R);for(const FVector2D& T : {FVector2D(-650,-450),FVector2D(650,-450),FVector2D(650,450),FVector2D(-650,450)}) { FVector P=Q(T.X,T.Y);P.Z=K.Z;Tower(P,190*Scale,2500*Scale,Mat,Cap,620*Scale); }
        FVector G=Q(150,60);G.Z=K.Z;Tower(G,300*Scale,3300*Scale,Mat,Cap,900*Scale);
    };
    // where nothing else is built: round each great place
    const FVector Palace(-5600,-13000,0),BlackTower(-4350,-6300,0),Dome(-900,-12300,0),Dome2(-7300,9800,0);
    auto Free=[&](float X,float Y){const FVector2D P(X,Y);return FVector2D::Distance(P,FVector2D(Palace))>1950 && FVector2D::Distance(P,FVector2D(BlackTower))>620 && FVector2D::Distance(P,FVector2D(Dome))>1150 && FVector2D::Distance(P,FVector2D(Dome2))>1150;};
    auto House=[&](float X,float Y,float Z,float W,float D,float H,float Angle,int32 Style)
    {
        if(!Free(X,Y)) return;
        const FRotator R(0,Angle,0); const FVector P(X,Y,Z);
        Shape(P+FVector(0,0,H*.5f),FVector(W,D,H),Style%3?DockHousePlaster(P):TEXT("Stone"),R);
        for(float S : {-1.f,1.f})
            Shape(P+R.RotateVector(FVector(S*W*.25f,0,H+W*.1443f)),FVector(W*.57735f+25,D+30,15),DockHouseRoof(P),FRotator(-S*30,Angle,0));
        // Boarded gable closes the space under both slopes.
        for(int32 J=0;J<8;++J)
        {
            const float LX=-W*.5f+(J+.5f)*W/8,GH=FMath::Max(2.f,W*.288675f-FMath::Abs(LX)*.57735f);
            for(float Side : {-1.f,1.f}) Shape(P+R.RotateVector(FVector(LX,Side*D*.5f,H+GH*.5f)),FVector(W/8,8,GH),TEXT("Wood"),R);
        }
        for(float ZZ=180;ZZ<H-25;ZZ+=230)
        {
            Shape(P+FVector(0,0,ZZ-65),FVector(W+8,D+8,8),TEXT("Wood"),R);
            for(float S : {-1.f,1.f}) for(float Offset : {-.27f,.27f})
            {
                Shape(P+R.RotateVector(FVector(S*(W*.5f+3),D*Offset,ZZ)),FVector(5,42,66),TEXT("Glass"),R);
                Shape(P+R.RotateVector(FVector(W*Offset,S*(D*.5f+3),ZZ)),FVector(42,5,66),TEXT("Glass"),R);
            }
        }
        if(Style%3==0) Shape(P+R.RotateVector(FVector(W*.2f,D*.2f,H+W*.2f)),FVector(40,45,140),TEXT("Stone"),R);
    };
    // (2026-12-28) The harbour bed where the terrain is left out for the pantry (above): clear of the tavern's cellar.
    Shape(FVector(645,800,-190),FVector(610,1500,20),TEXT("Stone")); Shape(FVector(-705,800,-190),FVector(690,1500,20),TEXT("Stone"));
    // An unbroken strip behind the existing north walls joins both banks.
    Shape(FVector(1900,6340,-125),FVector(10500,1050,250),TEXT("Stone"));
    Shape(FVector(1200,5860,22),FVector(4600,65,95),TEXT("Stone"));
    // The old opposite waterfront is backed by continuous land rather than
    // unsupported houses. Its inland edge blends into the terrain shore.
    Shape(FVector(6500,1800,-130),FVector(3200,9000,260),TEXT("Stone"));
    FRandomStream Rng(31871);
    // Inland streets beyond the plaza gate: supported scenery connects west
    // into the existing city, while the harbor mouth remains open to the east.
    Shape(FVector(-1700,-7600,-130),FVector(6200,6500,260),TEXT("Stone"));
    // (2026-12-28) Castle Ward (DockQuarter.cpp) stands on X -2370..1570, Y -8970..-4345 now; the town goes on all round it.
    Shape(FVector(-2600,-11600,-130),FVector(9400,5200,260),TEXT("Stone"));
    for(int32 Row=0;Row<11;++Row) for(int32 Col=0;Col<14;++Col)
    {
        const float X=-6900+Col*640.f+Rng.FRandRange(-90,90),Y=-5000-Row*760.f+Rng.FRandRange(-90,90);
        if(X>-2850 && Y>-9420) continue;
        if(X>1500) continue;
        House(X,Y,0,Rng.FRandRange(400,560),Rng.FRandRange(420,600),Rng.FRandRange(480,1150),Rng.FRandRange(-12,12),Row+Col);
    }
    for(int32 Row=0;Row<6;++Row) for(int32 Col=0;Col<18;++Col)
    {
        const float X=-7300+Col*850.f+Rng.FRandRange(-160,160), Y=7000+Row*860.f+Rng.FRandRange(-140,140);
        const float Z=FMath::Max(0.f,Ground(X,Y)-25);
        House(X,Y,Z,Rng.FRandRange(350,630),Rng.FRandRange(390,630),Rng.FRandRange(420,1050),Rng.FRandRange(-12,12),Col+Row);
    }
    for(int32 Row=0;Row<4;++Row) for(int32 Col=0;Col<12;++Col)
    {
        const float X=6500+Row*820.f+Rng.FRandRange(-100,100),Y=-2800+Col*700.f;
        House(X,Y,FMath::Max(0.f,Ground(X,Y)-20),430,490,Rng.FRandRange(430,950),Rng.FRandRange(-15,15),Col+Row);
    }
    for(int32 Row=0;Row<5;++Row) for(int32 Col=0;Col<15;++Col)
    {
        const float X=-7100-Row*900.f,Y=-5200+Col*800.f;
        House(X,Y,FMath::Max(0.f,Ground(X,Y)-25),480,550,Rng.FRandRange(550,1050),Rng.FRandRange(-12,12),Col+Row);
    }
    // A few taller civic silhouettes break the roof rows; no new playable sites.
    for(FVector P : {FVector(-9200,2300,0),FVector(-4200,10700,0),FVector(4600,12000,0),FVector(9100,4100,0)})
    {
        P.Z=Ground(P.X,P.Y);
        Shape(P+FVector(0,0,900),FVector(380,380,1800),TEXT("Stone"));
        Shape(P+FVector(0,0,1990),FVector(560,560,520),TEXT("Roof"),FRotator::ZeroRotator,true);
        House(P.X+600,P.Y,P.Z,900,650,1100,0,0);
    }
    // ---- the mountain's castle, the palace, the black tower, two domes, the bay's fortress and the harbour's lights
    Castle(FVector2D(-20500,1800),-12,1.5f,TEXT("Stone"),TEXT("Roof"));
    Castle(Isle0+FVector2D(-150,150),28,.8f,TEXT("Stone"),TEXT("Roof"));
    {
        const FVector P=Palace;Shape(P+FVector(0,0,800),FVector(2100,1300,1600),TEXT("StoneFine"));Shape(P+FVector(0,0,1750),FVector(1300,900,700),TEXT("StoneFine"));
        struct FT{float X,Y,Z,W;};const FT T[]={{-1050,-650,190,2300},{1050,-650,190,2300},{1050,650,200,2500},{-1050,650,200,2500},{-600,300,150,3100},{620,-260,160,3400},{0,520,130,2900},{-240,-300,230,4100},{330,250,120,3700}};
        for(const auto& Q : T) Tower(P+FVector(Q.X,Q.Y,0),Q.Z,Q.W,TEXT("StoneFine"),TEXT("RoofTile"),Q.Z*4.2f);
        for(float X=-900;X<=900;X+=150) for(float Z=350;Z<1500;Z+=380) Shape(P+FVector(X,652,Z),FVector(60,8,170),TEXT("Glass"));
    }
    Tower(BlackTower,250,1900,TEXT("Stone"),TEXT("Stone"));
    for(const FVector& D : {Dome,Dome2})
    {
        const FVector P(D.X,D.Y,FMath::Max(0.f,Ground(D.X,D.Y)));Shape(P+FVector(0,0,500),FVector(1500,1500,1100),TEXT("StoneFine"));Solid(Cylinder,P+FVector(0,0,1250),FVector(1160,1160,420),TEXT("StoneFine"));
        Solid(Sphere,P+FVector(0,0,1440),FVector(1160,1160,1300),TEXT("Sage"));Solid(Cylinder,P+FVector(0,0,2130),FVector(170,170,220),TEXT("StoneFine"));Solid(Cone,P+FVector(0,0,2360),FVector(230,230,260),TEXT("Amber"));
        for(const FVector2D& C : {FVector2D(-700,-700),FVector2D(700,-700),FVector2D(700,700),FVector2D(-700,700)}) Tower(P+FVector(C,0),110,1500,TEXT("StoneFine"),TEXT("Sage"),380);
    }
    for(const FVector& L : {FVector(4700,-4300,0),FVector(2350,-10300,0)}) { Solid(Cylinder,L+FVector(0,0,-60),FVector(760,760,200),TEXT("Stone"));Tower(L,170,1500,TEXT("StoneFine"),TEXT("RoofTile"),360); }
    // ships at anchor and under way in the bay
    {
        auto* A=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Waterdeep/Kit/SM_WdShipFarA.SM_WdShipFarA"));auto* B=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Waterdeep/Kit/SM_WdShipFarB.SM_WdShipFarB"));
        struct FAnchored{float X,Y,Yaw;bool bA;};const FAnchored Fleet[]={{4300,-2300,70,true},{3300,-6700,205,false},{6000,-9800,300,true},{3900,-13800,250,false},{12200,-14500,265,true},{10800,-23800,240,false},{4400,-24500,285,true},{17500,-29000,230,true},{4700,900,95,false},{4100,4200,10,true}};
        for(const auto& F : Fleet) if(auto* M=F.bA?A:B) { const FBox Bx=M->GetBoundingBox();Solid(M,FVector(F.X,F.Y,-62-Bx.Min.Z-(Bx.Max.X-Bx.Min.X)*.095f),FVector(100),TEXT(""),FRotator(0,F.Yaw,0)); }
    }
    // woods in the country beyond the roofs, and trees among them
    {
        auto* Oak=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Waterdeep/Kit/SM_WdFarOak.SM_WdFarOak"));auto* Fir=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Waterdeep/Kit/SM_WdFarFir.SM_WdFarFir"));
        int32 Trees=0;for(int32 I=0;I<9000 && Trees<1700 && Oak && Fir;++I)
        {
            const float X=Rng.FRandRange(-31000,26000),Y=Rng.FRandRange(-24000,30000),H=Ground(X,Y);const bool bTown=X>-12500 && X<11000 && Y>-15000 && Y<13000;
            if(H<(bTown?60:150) || H>6500 || (bTown && (Rng.FRand()<.86f || (X>-2900 && X<1700 && Y>-9600 && Y<6200)))) continue;
            if(!bTown && FMath::PerlinNoise2D(FVector2D(X,Y)/3600.f)<-.02f+.0f*H) continue;
            const bool bFir=H>2100+900*FMath::PerlinNoise2D(FVector2D(Y,X)/2500.f);const float S=Rng.FRandRange(5.f,9.5f);
            Solid(bFir?Fir:Oak,FVector(X,Y,H-20),FVector(S,S,S*Rng.FRandRange(.85f,1.2f))*100.f,TEXT(""),FRotator(0,Rng.FRandRange(0,360),0));++Trees;
        }
        UE_LOG(LogTemp,Display,TEXT("CHUCK_VISTA_BUILT trees=%d"),Trees);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ChuckVistaCapture")))
    {
        // Ear-height above the highest current Dock Street roof (~10.5 m).
        const FVector Roof(-770,2830,1150);
        const FVector Targets[]={FVector(-10000,2830,1400),FVector(0,16000,1200),FVector(12000,1500,900),FVector(2000,-16000,0),FVector(1700,6100,200),FVector(-32000,6500,6500)};
        auto* Camera=World->SpawnActor<ACameraActor>(); Camera->GetCameraComponent()->SetFieldOfView(85);
        for(int32 I=0;I<UE_ARRAY_COUNT(Targets);++I)
        {
            FTimerHandle H,S;
            const FVector P=I==5?FVector(2260,3080,100):Roof;
            World->GetTimerManager().SetTimer(H,[World,Camera,T=Targets[I],P]()
            { Camera->SetActorLocationAndRotation(P,(T-P).Rotation()); if(auto* PC=World->GetFirstPlayerController()) PC->SetViewTarget(Camera); },4.f+I*4,false);
            World->GetTimerManager().SetTimer(S,[I]()
            { const FString D=FPaths::ScreenShotDir()/TEXT("Vista"); IFileManager::Get().MakeDirectory(*D,true); FScreenshotRequest::RequestScreenshot(D/FString::Printf(TEXT("View%d.png"),I),false,false); },6.f+I*4,false);
        }
        FTimerHandle Q; World->GetTimerManager().SetTimer(Q,[World]() { if(auto* PC=World->GetFirstPlayerController()) PC->ConsoleCommand(TEXT("quit")); },30.f,false);
    }
}
