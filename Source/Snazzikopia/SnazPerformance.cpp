#include "SnazPerformance.h"
#include "SnazCity.h"
#include "SnazController.h"
#include "SnazPawn.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "DynamicRHI.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHIStats.h"
#include "RenderTimer.h"
#include "SnazPace.h"

bool SnazQuality::Handheld()
{
    // Nobody should need a launch option to play on a small laptop. Only
    // Direct3D 12 says whether a GPU is integrated, so elsewhere go by name:
    // every Intel one is, apart from Arc cards.
    static const bool Enabled=[]
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("SnazHandheld"))) return true;
        if (FParse::Param(FCommandLine::Get(),TEXT("SnazStandard"))) return false;
#if PLATFORM_MAC
        return false;
#else
        const bool bSmall=GRHIDeviceIsIntegrated || (IsRHIDeviceIntel() && !GRHIAdapterName.Contains(TEXT("Arc")));
        UE_LOG(LogTemp,Display,TEXT("Snazzikopia: %s profile on %s"),bSmall ? TEXT("handheld") : TEXT("standard"),*GRHIAdapterName);
        return bSmall;
#endif
    }();
    return Enabled;
}

// A small chip has bad moments: a furnished house, a crowd, a bigger window.
// The engine's own dynamic resolution is switched off on desktop Vulkan, so
// this one trades sharpness for speed in a few steps, seconds apart. Text and
// menus are drawn after the scene and stay sharp.
static bool KeepPace(float Dt)
{
    static SnazPace::Governor Pace;
    if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
        Pace.Limit(SnazPace::Lowest(GEngine->GameViewport->Viewport->GetSizeXY().Y));
    const double Busy=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
    if (Pace.Frame(Dt,Busy))
        if (auto* Setting=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
        {
            Setting->Set(float(Pace.Percent()),ECVF_SetByCode);
            UE_LOG(LogTemp,Display,TEXT("Snazzikopia: scene at %d%%, graphics %.1f ms a frame"),Pace.Percent(),Pace.Average());
        }
    return true;
}

void SnazQuality::Apply(bool bMeasuring)
{
    auto Set=[](const TCHAR* Name,float Value)
    {
        if (auto* Setting=IConsoleManager::Get().FindConsoleVariable(Name))
            Setting->Set(Value,ECVF_SetByCode);
    };
    // The street camera hangs 56 m back. The stock limit drops every caster
    // under one percent of that, which left the whole cast without a shadow.
    Set(TEXT("r.Shadow.RadiusThreshold"),.002f);
    if (!Handheld() && !bMeasuring) return;
    if (bMeasuring) Set(TEXT("r.VSync"),0);
    if (GEngine) GEngine->SetMaxFPS(bMeasuring?0.f:60.f);
    if (!Handheld()) return;
    // Scale the scene only. Menu text and the love note keep display
    // resolution even when the 3D picture is upsampled.
    Set(TEXT("r.ScreenPercentage"),SnazPace::Steps[0]);
    // A benchmark compares like with like, so it keeps one resolution.
    static FTSTicker::FDelegateHandle Pacing;
    if ((!bMeasuring || FParse::Param(FCommandLine::Get(),TEXT("SnazPace"))) && !Pacing.IsValid())
        Pacing=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&KeepPace));
    Set(TEXT("r.TemporalAA.Quality"),1);
    Set(TEXT("r.ShadowQuality"),2);
    Set(TEXT("r.Shadow.MaxResolution"),1024);
    Set(TEXT("r.Shadow.MaxCSMResolution"),1024);
    Set(TEXT("r.Shadow.CSM.MaxCascades"),1);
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
namespace SnazRoute
{
    // The last two keep moving: a run across a neighborhood boundary and a duel.
    static const TCHAR* const Areas[]={TEXT("home"),TEXT("bowery"),TEXT("coney"),TEXT("luna"),TEXT("lot"),
        TEXT("walk"),TEXT("battle")};
    constexpr int32 Settle=32;
    FName Start(FName Area)
    {
        return Area==TEXT("walk")?FName(TEXT("home")):Area==TEXT("battle")?FName(TEXT("bowery")):Area;
    }
    double At(TArray<double>& Values,double Share)
    {
        Values.Sort();
        return Values[FMath::Clamp(FMath::CeilToInt(Values.Num()*Share)-1,0,Values.Num()-1)];
    }
}

bool FSnazBenchmark::Begin(ASnazController& PC)
{
    PC.Action(TEXT("SkipIntro"));
    PC.Action(TEXT("Start"));
    PC.Action(TEXT("Close"));
    PC.DateStep=PC.City->Progress=PC.DateTotal;
    PC.Builder->bInputEnabled=true;
    Report=TEXT("mode,area,width,height,frames,mean_ms,p50_ms,p95_ms,p99_ms,over_33ms,components,vertices,triangles,")
        TEXT("game_ms,render_ms,rhi_ms,gpu_ms,draws,primitives,trial\n");
    FString Filter;
    TArray<FString> Wanted;
    FParse::Value(FCommandLine::Get(),TEXT("SnazAreas="),Filter,false);
    Filter.ParseIntoArray(Wanted,TEXT(","));
    for (const TCHAR* Area : SnazRoute::Areas)
        if ((Wanted.IsEmpty() || Wanted.Contains(Area)) && PC.City->FindPlace(SnazRoute::Start(Area))) Route.Add(Area);
#if !UE_BUILD_SHIPPING
    if (FParse::Value(FCommandLine::Get(),TEXT("SnazTry="),Filter,false)) Filter.ParseIntoArray(Trials,TEXT(";"));
#endif
    return !Route.IsEmpty();
}

void FSnazBenchmark::Arrive(ASnazController& PC)
{
    if (PC.Screen==TEXT("Battle")) PC.Battle.AutoFinish();
    if (PC.Screen!=TEXT("Play")) PC.Action(TEXT("Close"));
    const FName Area=Route[Pass];
    PC.Builder->CancelMove();
    PC.Builder->TeleportToSpot(PC.City->FindPlace(SnazRoute::Start(Area))->Position);
    PC.Builder->SetActorRotation(FRotator(0.,135.,0.));
    PC.Builder->SetMoveInput(FVector2D::ZeroVector,0.f,Area==TEXT("walk"));
    if (Area==TEXT("walk")) PC.Builder->MoveTo(PC.City->FindPlace(TEXT("bowery"))->Position);
    if (Area==TEXT("battle")) PC.Battle.Begin(&PC,TEXT("bowery"));
    for (auto& Channel : Samples) Channel.Reset();
    Draws=Primitives=0;
}

// The controller hands the whole tick to the benchmark, so it also has to
// advance a duel. The runner follows the same path a map click would give.
void FSnazBenchmark::Move(ASnazController& PC,float Dt)
{
    if (PC.Screen!=TEXT("Battle")) return;
    PC.Battle.AutoInput();
    PC.Battle.Tick(Dt);
}

void FSnazBenchmark::Change(ASnazController& PC,const FString& Settings)
{
    for (const auto& Old : Restore)
        if (auto* Setting=IConsoleManager::Get().FindConsoleVariable(*Old.Key))
            Setting->Set(*Old.Value,ECVF_SetByConsole);
    Restore.Reset();
    TArray<FString> Pairs;
    Settings.ParseIntoArray(Pairs,TEXT(","));
    for (const FString& Pair : Pairs)
    {
        FString Name,Value;
        // Anything without a value is a console command, such as ProfileGPU.
        if (!Pair.Split(TEXT("="),&Name,&Value)) { PC.ConsoleCommand(Pair); continue; }
        auto* Setting=IConsoleManager::Get().FindConsoleVariable(*Name);
        if (!Setting) { UE_LOG(LogTemp,Warning,TEXT("SnazProfile: no setting called %s"),*Name); continue; }
        Restore.Add(Name,Setting->GetString());
        Setting->Set(*Value,ECVF_SetByConsole);
    }
}

FString FSnazBenchmark::Trying() const
{
    return Trial%2 && Trials.IsValidIndex(Trial/2)?Trials[Trial/2]:FString();
}

void FSnazBenchmark::Write(ASnazController& PC)
{
    double Sum=0.;
    int32 Slow=0;
    for (double Value : Samples[Frame])
    {
        Sum+=Value;
        if (Value>1000./30.) ++Slow;
    }
    int32 W=0,H=0;
    PC.GetViewportSize(W,H);
    const auto Stats=PC.City->GeometryTotals();
    const int32 Count=Samples[Frame].Num();
    // A packaged build prints a name the way it was first spelled anywhere.
    const FString Area=Route[Pass].ToString().ToLower();
    // Medians for the threads: a single stall says nothing about the budget.
    Report+=FString::Printf(TEXT("%s,%s,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%lld,%lld,%s\n"),
        SnazQuality::Handheld()?TEXT("handheld"):TEXT("standard"),*Area,W,H,Count,
        Sum/Count,SnazRoute::At(Samples[Frame],.5),SnazRoute::At(Samples[Frame],.95),SnazRoute::At(Samples[Frame],.99),
        Slow,Stats.X,Stats.Y,Stats.Z,
        SnazRoute::At(Samples[Game],.5),SnazRoute::At(Samples[Render],.5),SnazRoute::At(Samples[RHI],.5),
        SnazRoute::At(Samples[GPU],.5),Draws/Count,Primitives/Count,
        *Trying().Replace(TEXT(","),TEXT(" ")));
    // Save as we go. A driver that dies on an experiment keeps the others.
    FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("SnazProfile.csv")));
}

void FSnazBenchmark::Tick(ASnazController& PC)
{
    const double Now=FPlatformTime::Seconds();
    if (Step==0)
    {
        if (Report.IsEmpty() && !Begin(PC)) { FPlatformMisc::RequestExit(false); return; }
        Arrive(PC);
    }
    Move(PC,PC.GetWorld()->GetDeltaSeconds());
    if (Step>=SnazRoute::Settle)
    {
        Samples[Frame].Add((Now-Last)*1000.);
        Samples[Game].Add(FPlatformTime::ToMilliseconds(GGameThreadTime));
        Samples[Render].Add(FPlatformTime::ToMilliseconds(GRenderThreadTime));
        Samples[RHI].Add(FPlatformTime::ToMilliseconds(GRHIThreadTime));
        Samples[GPU].Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
        Draws+=GNumDrawCallsRHI[0];
        Primitives+=GNumPrimitivesDrawnRHI[0];
    }
    Last=Now;
    if (++Step<SnazRoute::Settle+(Trials.IsEmpty()?90:180)) return;
    Write(PC);
    Step=0;
    // Laptop clocks drift, so every experiment has an untouched run before it.
    ++Trial;
    Change(PC,Trying());
    if (Trial<Trials.Num()*2) return;
    Trial=0;
    if (++Pass==Route.Num()) FPlatformMisc::RequestExit(false);
}
