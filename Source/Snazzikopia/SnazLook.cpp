// Moonlight, lamps, snowfall and the overall picture.
#include "SnazCity.h"
#include "SnazMeshBatch.h"
#include "SnazPawn.h"
#include "SnazHouseRules.h"
#include "SnazPerformance.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "SceneView.h"
#include "SceneViewExtension.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#if WITH_EDITOR
#include "HAL/IConsoleManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCustom.h"

// tools/prepare.py builds the materials, but the editor hides the vertex
// offset channel from Python. Connect the one custom node it leaves for us.
static FAutoConsoleCommand WireOffset(TEXT("Snaz.WireOffset"),TEXT("Connect a generated material's vertex offset."),
    FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
    {
        auto* Material=Args.Num()==1?LoadObject<UMaterial>(nullptr,*Args[0]):nullptr;
        if (!Material) return;
        for (UMaterialExpression* Node : Material->GetExpressions())
            if (Node && Node->IsA<UMaterialExpressionCustom>())
            {
                Material->GetEditorOnlyData()->WorldPositionOffset.Connect(0,Node);
                Material->bAlwaysEvaluateWorldPositionOffset=true;
            }
    }));
#endif

// Fits the moon's one shadow map to what the street camera shows. The engine
// treats an orthographic lens as if it opened ninety degrees. Ours hangs 56 m
// back, so the map covered 165 m of city at 16 cm a texel and drew everything
// in it. Only a strip of ground is in the picture, a third of that way across.
class FSnazMoonlight : public FWorldSceneViewExtension
{
public:
    FSnazMoonlight(const FAutoRegister& Register,UWorld* World,UDirectionalLightComponent* InMoon)
        : FWorldSceneViewExtension(Register,World), Moon(InMoon) {}

    virtual void SetupViewFamily(FSceneViewFamily&) override {}
    virtual void BeginRenderViewFamily(FSceneViewFamily&) override {}
    virtual void SetupView(FSceneViewFamily&,FSceneView& View) override
    {
        if (!bFitted || View.IsPerspectiveProjection()) return;
        const FMatrix& Lens=View.ViewMatrices.GetProjectionMatrix();
        const FMatrix Turn=View.ViewMatrices.GetOverriddenTranslatedViewMatrix();
        const FGround Ground(View.ViewMatrices.GetViewOrigin(),Turn.GetColumn(2),Turn.GetColumn(1),1./Lens.M[1][1]);
        // Start above the nearest rooftops and open just wide enough to hold
        // the picture where the snow begins. In steps, or jumping would make
        // every shadow edge crawl.
        const double Near=FMath::FloorToDouble(Ground.Near/250.)*250.;
        const double Wide=1./(Lens.M[0][0]*FMath::Max(Near,.2*Range));
        View.ShadowViewMatrices.HackOverrideViewMatrixForShadows(Turn*FScaleMatrix(FVector(Wide,Wide,1.)));
        View.NearClippingDistance=FMath::Clamp(Near-1000.,1.,.8*Range);
    }

    void Aim(UWorld* World,ELevelTick,float)
    {
        const auto* PC=World==GetWorld() ? World->GetFirstPlayerController() : nullptr;
        if (!PC || !PC->PlayerCameraManager || !Moon.IsValid()) return;
        const FMinimalViewInfo& Eye=PC->PlayerCameraManager->GetCameraCacheView();
        const bool bFlat=Eye.ProjectionMode==ECameraProjectionMode::Orthographic;
        double Wanted=SnazQuality::Handheld() ? 7200. : 20000.;
        if (bFlat)
        {
            int32 W=0,H=0;
            PC->GetViewportSize(W,H);
            const FRotationMatrix Turn(Eye.Rotation);
            const FGround Ground(Eye.Location,Turn.GetUnitAxis(EAxis::X),Turn.GetUnitAxis(EAxis::Z),.5*Eye.OrthoWidth*H/FMath::Max(1,W));
            // The last three percent fade out, and the river lies lower.
            Wanted=FMath::Clamp(FMath::CeilToDouble(1.05*Ground.Far/500.)*500.,1000.,30000.);
            if (bFitted && Wanted<Range && Range-Wanted<1000.) Wanted=Range;
        }
        if (bFlat==bFitted && Wanted==Range) return;
        Range=Wanted;
        bFitted=bFlat;
        Moon->SetDynamicShadowDistanceMovableLight(Range);
        Moon->SetDynamicShadowCascades(bFlat ? 1 : 3);
    }

private:
    // How far along the lens the snow starts and ends in the picture.
    struct FGround
    {
        double Near=0., Far=0.;
        FGround(const FVector& Eye,const FVector& Forward,const FVector& Up,double HalfHeight)
        {
            const double Fall=FMath::Max(.05,-Forward.Z);
            Near=(Eye.Z-HalfHeight*Up.Z)/Fall;
            Far=(Eye.Z+HalfHeight*Up.Z)/Fall;
        }
    };
    TWeakObjectPtr<UDirectionalLightComponent> Moon;
    double Range=0.;
    bool bFitted=false;
};

namespace
{
    constexpr float LampStrength=34.f;

    // Amber pools read against blue snow. Neon washes keep their own hue.
    FLinearColor Pool(FLinearColor Shine)
    {
        return Shine.R>=Shine.G && Shine.G>Shine.B ? Shine*FLinearColor(1.f,.92f,.38f) : Shine;
    }

    // A gentle photographic grade. Shadows lean violet, bulbs bleed warm.
    void Grade(ASnazCity& City)
    {
        auto* Picture=NewObject<UPostProcessComponent>(&City);
        Picture->SetupAttachment(City.GetRootComponent());
        Picture->bUnbound=true;
        auto& P=Picture->Settings;
#define SNAZ_GRADE(Name,Wanted) P.bOverride_##Name=true; P.Name=Wanted
        SNAZ_GRADE(BloomIntensity,.8f);
        SNAZ_GRADE(BloomThreshold,.85f);
        SNAZ_GRADE(VignetteIntensity,.34f);
        SNAZ_GRADE(FilmSlope,.84f);
        SNAZ_GRADE(FilmToe,.5f);
        SNAZ_GRADE(ColorSaturation,FVector4(1.,1.,1.,1.1));
        SNAZ_GRADE(ColorOffsetShadows,FVector4(.006,.003,.018,0.));
        SNAZ_GRADE(ColorGainHighlights,FVector4(1.03,1.,.965,1.));
        // The material carries its own occlusion, so the screen pass is waste.
        SNAZ_GRADE(AmbientOcclusionIntensity,0.f);
#undef SNAZ_GRADE
        Picture->RegisterComponent();
    }

    // One buffer of little discs. The material drifts, wraps and faces them
    // to the camera, so nothing moves on the CPU however hard it snows.
    void Snowfall(ASnazCity& City,ASnazPawn& Hero)
    {
        auto* Snow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_SnazSnow.M_SnazSnow"));
        if (!Snow) return;
        constexpr int32 Corners=6;
        const int32 Count=SnazQuality::Handheld()?620:1100;
        TArray<FVector> Pos;
        TArray<int32> Indices;
        TArray<FVector2D> Disc,Flake;
        TArray<FColor> Colors;
        FRandomStream RNG(1225);
        for (int32 I=0; I<Count; ++I)
        {
            const FVector At(RNG.FRandRange(-1900,1900),RNG.FRandRange(-1900,1900),RNG.FRandRange(-850,850));
            const double Size=FMath::Lerp(1.5,4.4,FMath::Square(RNG.FRand())), Speed=RNG.FRand();
            const FColor Tint=I%9==0?FColor(255,232,205):FColor(214,226,252);
            for (int32 J=0; J<Corners; ++J)
            {
                const double Angle=J*2.*UE_DOUBLE_PI/Corners;
                Pos.Add(At);
                Disc.Emplace(.5+.5*FMath::Cos(Angle),.5+.5*FMath::Sin(Angle));
                Flake.Emplace(Size,Speed);
                Colors.Add(Tint);
                if (J>1) Indices.Append({I*Corners,I*Corners+J,I*Corners+J-1});
            }
        }
        auto* Sky=NewObject<UProceduralMeshComponent>(&City);
        // Riding along with the player's feet costs one transform when they move.
        Sky->SetupAttachment(Hero.GetRootComponent());
        Sky->SetUsingAbsoluteRotation(true);
        Sky->SetRelativeLocation(FVector(0,0,780));
        Sky->SetCastShadow(false);
        Sky->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Sky->SetMaterial(0,Snow);
        Sky->RegisterComponent();
        Sky->CreateMeshSection(0,Pos,Indices,{},Disc,Flake,{},{},Colors,{},false);
    }
}

UPointLightComponent* ASnazCity::AddLamp(FVector At,FLinearColor Shine,float Radius)
{
    auto* Lamp=NewObject<UPointLightComponent>(this);
    Lamp->SetupAttachment(GetRootComponent());
    Lamp->SetMobility(EComponentMobility::Movable);
    Lamp->SetRelativeLocation(At);
    Lamp->SetLightColor(Pool(Shine));
    Lamp->SetIntensityUnits(ELightUnits::Candelas);
    Lamp->SetIntensity(0.f);
    Lamp->SetAttenuationRadius(Radius);
    Lamp->SetSourceRadius(14.f);
    Lamp->SetCastShadows(false);
    Lamp->SetVisibility(false);
    Lamp->RegisterComponent();
    Lamps.Add(Lamp);
    LampPower.Add(LampStrength);
    return Lamp;
}

int32 ASnazCity::HouseLamp(FVector At,FLinearColor Color,float Radius,float Power)
{
    int32 Slot=INDEX_NONE;
    if (!FreeLamps.IsEmpty())
    {
        Slot=FreeLamps.Pop(EAllowShrinking::No);
        Lamps[Slot]->SetRelativeLocation(At);
        Lamps[Slot]->SetLightColor(Pool(Color));
        Lamps[Slot]->SetAttenuationRadius(Radius);
    }
    else if (HouseLamps<SnazHouse::MaxLamps)
    {
        ++HouseLamps;
        Slot=Lamps.Num();
        AddLamp(At,Color,Radius);
    }
    else return INDEX_NONE;
    LampPower[Slot]=Power;
    LampTimer=0.f;
    return Slot;
}

void ASnazCity::DimHouseLamp(int32 Slot,float Power)
{
    if (LampPower.IsValidIndex(Slot) && LampPower[Slot]>0.f) LampPower[Slot]=FMath::Max(Power,.01f);
}

void ASnazCity::FreeHouseLamp(int32 Slot)
{
    // Only a house lamp in use can be given back, and only once.
    if (!Lamps.IsValidIndex(Slot) || Slot<Lamps.Num()-HouseLamps || LampPower[Slot]<=0.f) return;
    LampPower[Slot]=0.f;
    Lamps[Slot]->SetIntensity(0.f);
    Lamps[Slot]->SetVisibility(false);
    LightOrder.Remove(Slot);
    FreeLamps.Add(Slot);
    LampTimer=0.f;
}

void ASnazCity::Illuminate(const TSharedPtr<FJsonObject>& Data)
{
    // The violet fill and the ambient sky are part of M_Snaz. This is the only
    // directional light, and the only one that pays for shadows.
    auto* Moon=NewObject<UDirectionalLightComponent>(this);
    Moon->SetupAttachment(GetRootComponent());
    Moon->SetMobility(EComponentMobility::Movable);
    Moon->SetRelativeRotation(FRotator(-51,36,0));
    Moon->SetIntensity(1.75f);
    Moon->SetLightColor(FLinearColor(.515f,.67f,1.f));
    Moon->SetCastShadows(true);
    // Paws, boots and tyres touch the snow. Screen traces cost too much handheld.
    Moon->SetShadowBias(.3f);
    Moon->SetShadowSlopeBias(.35f);
    if (!SnazQuality::Handheld()) Moon->ContactShadowLength=.04f;
    Moon->ShadowDistanceFadeoutFraction=Moon->CascadeTransitionFraction=.03f;
    Moon->RegisterComponent();
    // Once everybody has moved, camera included, and before the frame is drawn.
    Moonlight=FSceneViewExtensions::NewExtension<FSnazMoonlight>(GetWorld(),Moon);
    FWorldDelegates::OnWorldPostActorTick.AddSP(Moonlight.ToSharedRef(),&FSnazMoonlight::Aim);
    for (const auto& V : Data->GetArrayField(TEXT("lights")))
    {
        const auto& A=V->AsArray();
        AddLamp(SnazData::Point(A),FLinearColor::FromSRGBColor(FColor::FromHex(A[3]->AsString())),A[4]->AsNumber());
    }
    Grade(*this);
    if (Hero) Snowfall(*this,*Hero);
    const FColor ConfettiColors[]={FColor(255,82,136),FColor(255,189,72),FColor(116,252,201)};
    for (int32 I=0; I<36; ++I)
    {
        auto* Bit=Prop({FSnazPart(FVector::ZeroVector,FVector(5,13,7),ConfettiColors[I%3],true)},FVector::ZeroVector);
        Bit->SetVisibility(false);
        Confetti.Add(Bit);
    }
}

void ASnazCity::UpdateLights(FVector Feet,float Dt)
{
    BlowSteam(Hero ? Hero->GetActorLocation() : Feet);
    // Budget nearby point lights only. The colored glass and festive string
    // lights are emissive geometry, so the skyline never loses its glow.
    const int32 MaxLights=SnazQuality::Handheld()?8:24;
    const bool bJump=FVector::DistSquared(Feet,LastLightFocus)>FMath::Square(1500.);
    LampTimer-=Dt;
    if (LampTimer<=0.f || FVector::DistSquared(Feet,LastLightFocus)>FMath::Square(250.))
    {
        LampTimer=.10f;
        LastLightFocus=Feet;
        const double MaxRange=SnazQuality::Handheld()?2550.:3800.;
        LightOrder.Reset(Lamps.Num());
        for (int32 I=0; I<Lamps.Num(); ++I)
            if (LampPower[I]>0.f && FVector::DistSquared2D(Feet,Lamps[I]->GetComponentLocation())<MaxRange*MaxRange) LightOrder.Add(I);
        LightOrder.Sort([&](int32 I,int32 J)
        {
            // Favor already lit fixtures slightly to keep ties from flickering.
            auto Cost=[&](int32 Index)
            {
                const auto* L=Lamps[Index];
                return FVector::DistSquared2D(Feet,L->GetComponentLocation())*(L->IsVisible()?.8:1.);
            };
            return Cost(I)<Cost(J);
        });
        if (LightOrder.Num()>MaxLights) LightOrder.SetNum(MaxLights,EAllowShrinking::No);
    }
    // Lamps warm up and cool down. A newcomer waits for a free place in the
    // budget, except after a camera cut where everything switches at once.
    const float Step=bJump?1.f:Dt/.45f;
    int32 Burning=0;
    for (int32 I=0; I<Lamps.Num(); ++I)
    {
        auto* Lamp=Lamps[I];
        if (!Lamp->IsVisible()) continue;
        const bool bWanted=LightOrder.Contains(I);
        const float Power=LampPower[I];
        if (!bWanted || Lamp->Intensity!=Power)
            Lamp->SetIntensity(FMath::Clamp(Lamp->Intensity+(bWanted?Step:-Step)*Power,0.f,Power));
        if (!bWanted && Lamp->Intensity<=0.f) Lamp->SetVisibility(false);
        else ++Burning;
    }
    for (int32 I : LightOrder)
    {
        if (Burning>=MaxLights) break;
        if (Lamps[I]->IsVisible()) continue;
        Lamps[I]->SetIntensity(FMath::Min(Step,1.f)*LampPower[I]);
        Lamps[I]->SetVisibility(true);
        ++Burning;
    }
}
