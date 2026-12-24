// Optional isolated photo route. Each action goes through gameplay, including
// the driver's handbrake, the police timer and the M14's real moving chassis.
if (FParse::Param(FCommandLine::Get(),TEXT("SnazStreets")))
{
    const bool bFullPursuit=FParse::Param(FCommandLine::Get(),TEXT("SnazPursuit")) && !Capture.bMovie;
    switch (Capture.Scene)
    {
        case 0:
            Action(TEXT("SkipIntro"));
            Action(TEXT("Start"));
            Shot(TEXT("tour-managers"),1.3f);
            break;
        case 1:
            if (!FinishDialogue() || DateStep!=1) return EndCapture(TEXT("First destination"));
            Action(TEXT("Map"));
            Shot(TEXT("ten-stops"),2.0f);
            break;
        case 2:
            Action(TEXT("Close"));
            Builder->TeleportToSpot(Street.BusPosition(0));
            Shot(TEXT("tribeca-traffic"),1.65f);
            break;
        case 3:
            Action(TEXT("StreetUse"));
            if (Screen!=TEXT("Bus") || Street.BusStop()!=0) return EndCapture(TEXT("Bus shelter"));
            Shot(TEXT("m14-board"),1.5f);
            break;
        case 4:
            Action(TEXT("BusRide"),2);
            if (!Street.OnBus() || !Builder->bEnclosed) return EndCapture(TEXT("Boarding M14"));
            Shot(TEXT("bus-lanes"),1.2f);
            break;
        case 5:
            Shot(TEXT("bridge-crossing"),1.4f);
            break;
        case 6:
            Shot(TEXT("surf-avenue"),2.4f);
            break;
        case 7:
            if (Street.OnBus() || Builder->bEnclosed || Street.Heat()!=0 ||
                FVector::Dist2D(Builder->GetActorLocation(),Street.BusPosition(2))>100.)
                return EndCapture(TEXT("M14 arrival"));
            Builder->TeleportToSpot(Street.NearestCar());
            Builder->Zoom(3);
            Shot(TEXT("parked-car"),1.4f);
            break;
        case 8:
            Action(TEXT("StreetUse"));
            if (!Street.Stolen() || Street.Heat()!=1) return EndCapture(TEXT("Street car"));
            Shot(TEXT("getaway"),1.3f);
            break;
        case 9:
            Builder->TeleportToSpot(FVector(-6075,-2800,0));
            Builder->SetActorRotation(FRotator(0,0,0));
            Builder->SetMoveInput(FVector2D(0,1),0,true);
            Builder->bHandbrake=true;
            Shot(TEXT("burnout"),1.5f);
            break;
        case 10:
            Builder->bHandbrake=false;
            Builder->SetMoveInput(FVector2D(.668,.419),0,true);
            Shot(TEXT("launch"),.38f);
            break;
        case 11:
            Builder->bHandbrake=true;
            Builder->SetMoveInput(FVector2D(1.,.8),0,false);
            Shot(TEXT("drift"),.35f);
            break;
        case 12:
            Shot(TEXT("donut"),1.85f);
            break;
        case 13:
            Shot(TEXT("pursuit"),2.8f);
            if (bFullPursuit) Capture.Settle=24.f;
            break;
        case 14:
            if (Street.Heat()<(bFullPursuit?6:2)) return EndCapture(TEXT("Heat progression"));
            Action(TEXT("StreetUse"));
            if (Builder->bDriving || Street.Stolen()) return EndCapture(TEXT("Ditch car"));
            Builder->Zoom(-3);
            Shot(TEXT("practice-lot"),1.1f);
            break;
        default:
            EndCapture(nullptr);
            break;
    }
    return;
}
if (FParse::Param(FCommandLine::Get(),TEXT("SnazCast")))
{
    static const TCHAR* const Stops[]={TEXT("home"),TEXT("picnic"),TEXT("magic"),TEXT("bowery"),
        TEXT("jim"),TEXT("shed"),TEXT("golf"),TEXT("firehouse"),TEXT("coney"),TEXT("irving"),TEXT("townhall"),
        TEXT("lpr"),TEXT("carnegie"),TEXT("terminal5")};
    if (Capture.Scene>=int32(UE_ARRAY_COUNT(Stops))) return EndCapture(nullptr);
    if (!Capture.Scene)
    {
        Action(TEXT("SkipIntro"));
        Action(TEXT("Start"));
        Action(TEXT("Close"));
        City->Progress=DateStep=DateTotal;
    }
    if (Screen==TEXT("Talk")) Action(TEXT("Close"));
    const FName Id=Stops[Capture.Scene];
    const auto* PlaceInfo=City->FindPlace(Id);
    if (!PlaceInfo) return EndCapture(TEXT("Cast"));
    Builder->TeleportToSpot(PlaceInfo->Position);
    Builder->SetActorRotation(FRotator(0,135,0));
    Refresh();
    Talk(Id);
    Shot(Stops[Capture.Scene],1.35f);
    return;
}
