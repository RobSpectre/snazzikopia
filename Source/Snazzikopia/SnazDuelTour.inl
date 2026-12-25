// -SnazCapture -SnazDuels[=stop,stop] plays all six encounters through the
// normal input path and photographs the moments that matter in each: everyone
// on their marks, the four assists, a throw, a catch and the party after it.
FString DuelStops;
if (FParse::Param(FCommandLine::Get(),TEXT("SnazDuels")) ||
    FParse::Value(FCommandLine::Get(),TEXT("SnazDuels="),DuelStops,false))
{
    using SnazDuel::EPhase;
    struct FCue { const TCHAR* Stop; const TCHAR* Label; EPhase Phase; float At; };
    static const FCue Cues[]={
        {TEXT("bowery"),TEXT("marks"),EPhase::Strike,.3f},
        {TEXT("bowery"),TEXT("wiggle"),EPhase::Assist,.22f},
        {TEXT("bowery"),TEXT("leap"),EPhase::Assist,.52f},
        {TEXT("bowery"),TEXT("pounce"),EPhase::Assist,.76f},
        {TEXT("bowery"),TEXT("perfect"),EPhase::Clash,.33f},
        {TEXT("bowery"),TEXT("victory"),EPhase::Catch,2.62f},
        {TEXT("magic"),TEXT("marks"),EPhase::Strike,.3f},
        {TEXT("magic"),TEXT("hypno"),EPhase::Assist,1.1f},
        {TEXT("magic"),TEXT("aim"),EPhase::Aim,.3f},
        {TEXT("magic"),TEXT("throw"),EPhase::Flight,.32f},
        {TEXT("jim"),TEXT("marks"),EPhase::Strike,.3f},
        {TEXT("jim"),TEXT("guard"),EPhase::Incoming,.4f},
        {TEXT("jim"),TEXT("leap"),EPhase::Incoming,1.16f},
        {TEXT("jim"),TEXT("caught"),EPhase::Return,.3f},
        {TEXT("jim"),TEXT("return"),EPhase::Return,.94f},
        {TEXT("shed"),TEXT("marks"),EPhase::Strike,.3f},
        {TEXT("shed"),TEXT("zoomies"),EPhase::Assist,.92f},
        {TEXT("shed"),TEXT("skid"),EPhase::Assist,1.68f},
        {TEXT("picnic"),TEXT("marks"),EPhase::Strike,.3f},
        {TEXT("picnic"),TEXT("wave"),EPhase::Incoming,.95f},
        {TEXT("picnic"),TEXT("swallow"),EPhase::Catch,.16f},
        {TEXT("picnic"),TEXT("rock"),EPhase::Catch,.98f},
        {TEXT("picnic"),TEXT("victory"),EPhase::Catch,2.9f},
        {TEXT("firehouse"),TEXT("marks"),EPhase::Strike,.3f},
        {TEXT("firehouse"),TEXT("click"),EPhase::Catch,1.56f},
        {TEXT("firehouse"),TEXT("jump"),EPhase::Catch,1.88f},
        {TEXT("firehouse"),TEXT("hello"),EPhase::Catch,2.12f},
        {TEXT("firehouse"),TEXT("party"),EPhase::Catch,2.5f},
        {TEXT("firehouse"),TEXT("encore"),EPhase::Catch,3.2f}
    };
    static int32 Cue=0;
    static float Ready=-1.f, Left=0.f;
    TArray<FString> Wanted;
    DuelStops.ParseIntoArray(Wanted,TEXT(","));
    while (Cue<int32(UE_ARRAY_COUNT(Cues)) && !Wanted.IsEmpty() && !Wanted.Contains(Cues[Cue].Stop)) ++Cue;
    if (!Capture.bClockChanged)
    {
        // A slow disk must not make anyone miss their cue.
        Capture.bWasFixed=FApp::UseFixedTimeStep();
        Capture.PreviousStep=FApp::GetFixedDeltaTime();
        Capture.bClockChanged=true;
        FApp::SetFixedDeltaTime(1./30.);
        FApp::SetUseFixedTimeStep(true);
        Action(TEXT("SkipIntro"));
        Action(TEXT("Start"));
        Action(TEXT("Close"));
        // The evening after the date, with every friend already made.
        City->Progress=DateStep=DateTotal;
        for (const auto& Spot : City->Places) Visited.Add(Spot.Id);
    }
    if (Cue>=int32(UE_ARRAY_COUNT(Cues)))
    {
        if (Screen==TEXT("Battle")) this->Battle.AutoFinish();
        return EndCapture(nullptr);
    }
    const auto& Next=Cues[Cue];
    if (Ready<0.f)
    {
        if (Screen==TEXT("Battle")) this->Battle.AutoFinish();
        const auto* Spot=City->FindPlace(Next.Stop);
        if (!Spot) return EndCapture(Next.Stop);
        Builder->TeleportToSpot(Spot->Position);
        Builder->SetActorRotation(FRotator(0,135,0));
        if (!this->Battle.Begin(this,Next.Stop)) return EndCapture(TEXT("The duel did not start"));
        Toast.Reset();
        Ready=1.9f;
        Left=24.f;
        return;
    }
    auto& Round=this->Battle.State;
    if (Ready>0.f)
    {
        // Hold the first prompt until all four have trotted up.
        Ready=FMath::Max(0.f,Ready-Dt);
        Round.Elapsed=0.f;
        if (Ready>0.f) return;
    }
    if ((Left-=Dt)<=0.f) return EndCapture(Next.Label);
    // Whoever is this rival's soft spot gets the call. Boaty and the doctor
    // go straight to the throw instead.
    if (Next.Phase!=EPhase::Strike && Round.Calls==0 && Round.Phase==EPhase::Strike)
    {
        const FName Stop=Next.Stop;
        const int32 Who=Stop==TEXT("bowery") ? SnazDuel::Fleur : Stop==TEXT("magic") ? SnazDuel::Spook :
            Stop==TEXT("jim") ? SnazDuel::Ada : Stop==TEXT("shed") ? SnazDuel::Molly : SnazDuel::Nobody;
        if (Stop==TEXT("firehouse") || Stop==TEXT("magic")) Round.Guard=1;
        if (Who!=SnazDuel::Nobody)
        {
            Round.Fill(SnazDuel::FullMeter);
            this->Battle.Action(TEXT("BattleAssist"),1+Who);
        }
    }
    if (Round.Phase!=Next.Phase || Round.Elapsed+1.e-3f<Next.At) return;
    ++Cue;
    const bool bLast=Cue>=int32(UE_ARRAY_COUNT(Cues)) || FCString::Strcmp(Cues[Cue].Stop,Next.Stop)!=0;
    if (bLast) Ready=-1.f;
    Shot(*FString::Printf(TEXT("%s-%s"),Next.Stop,Next.Label),0.f);
    return;
}
