#include "SnazPerformance.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazPawn.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void SnazQuality::Apply(bool bMeasuring)
{
    if (!Handheld() && !bMeasuring) return;
    auto Set=[](const TCHAR* Name,float Value)
    {
        if (auto* Setting=IConsoleManager::Get().FindConsoleVariable(Name))
            Setting->Set(Value,ECVF_SetByCode);
    };
    if (bMeasuring) Set(TEXT("r.VSync"),0);
    if (GEngine) GEngine->SetMaxFPS(bMeasuring?0.f:30.f);
    if (!Handheld()) return;
    // Scale the scene only. Menu text and the love note keep display
    // resolution even when the 3D picture is upsampled.
    Set(TEXT("r.ScreenPercentage"),70);
    Set(TEXT("r.TemporalAA.Quality"),1);
    Set(TEXT("r.ShadowQuality"),2);
    Set(TEXT("r.Shadow.MaxResolution"),512);
    Set(TEXT("r.Shadow.MaxCSMResolution"),512);
    Set(TEXT("r.Shadow.CSM.MaxCascades"),1);
    Set(TEXT("r.Shadow.DistanceScale"),.36f);
    // The isometric camera has explicit cutaways. Avoid querying hundreds
    // of small meshes against the previous frame as we cross a bridge.
    Set(TEXT("r.AllowOcclusionQueries"),0);
    Set(TEXT("r.AmbientOcclusionLevels"),0);
    Set(TEXT("r.BloomQuality"),2);
    Set(TEXT("r.SSR.Quality"),0);
    Set(TEXT("r.LensFlareQuality"),0);
    Set(TEXT("r.MotionBlurQuality"),0);
}

// Measure uncapped real frame intervals in ordinary gameplay with no PNG
// readback, profile HUD or saved progress. Ignore map loading and camera cuts.
void FSnazBenchmark::Tick(ASnazController& PC)
{
    static const TCHAR* const Places[]={TEXT("home"),TEXT("bowery"),TEXT("coney"),TEXT("luna"),TEXT("lot")};
    constexpr int32 Settle=32, Count=90;
    const double Now=FPlatformTime::Seconds();
    if (Frame==0)
    {
        if (Pass==0)
        {
            PC.Action(TEXT("SkipIntro"));
            PC.Action(TEXT("Start"));
            PC.Action(TEXT("Close"));
            PC.DateStep=PC.City->Progress=PC.DateTotal;
            PC.Builder->bInputEnabled=true;
            Report=TEXT("mode,area,width,height,frames,mean_ms,p50_ms,p95_ms,p99_ms,over_33ms,components,vertices,triangles\n");
        }
        const auto* Spot=PC.City->FindPlace(Places[Pass]);
        if (!Spot) { FPlatformMisc::RequestExit(false); return; }
        PC.Builder->TeleportToSpot(Spot->Position);
        PC.Builder->SetActorRotation(FRotator(0.,135.,0.));
        FrameTimes.Reset(Count);
    }
    if (Frame>=Settle) FrameTimes.Add((Now-Last)*1000.);
    Last=Now;
    if (++Frame<Settle+Count) return;
    FrameTimes.Sort();
    double Sum=0.;
    int32 Slow=0;
    for (double Value:FrameTimes)
    {
        Sum+=Value;
        if (Value>1000./30.) ++Slow;
    }
    int32 W=0,H=0;
    PC.GetViewportSize(W,H);
    const auto Stats=PC.City->GeometryTotals();
    Report+=FString::Printf(TEXT("%s,%s,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%d\n"),
        SnazQuality::Handheld()?TEXT("handheld"):TEXT("standard"),Places[Pass],W,H,Count,
        Sum/Count,FrameTimes[(Count-1)/2],FrameTimes[FMath::CeilToInt(Count*.95)-1],
        FrameTimes[FMath::CeilToInt(Count*.99)-1],Slow,Stats.X,Stats.Y,Stats.Z);
    Frame=0;
    if (++Pass==int32(UE_ARRAY_COUNT(Places)))
    {
        FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("SnazProfile.csv")));
        FPlatformMisc::RequestExit(false);
    }
}
