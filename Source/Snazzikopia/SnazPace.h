#pragma once

// When to draw the handheld scene smaller, and when to dare more again.
// Plain C++, tested in tests/snaz_pace.cpp.
namespace SnazPace
{
    // Percent of the window's width and height, best first.
    inline constexpr int Steps[]={85,76,68,60,52,45,38};
    inline constexpr int Last=sizeof(Steps)/sizeof(Steps[0])-1;
    // Milliseconds of graphics work a frame. 60 fps leaves 16.7.
    inline constexpr double Late=15.4, Budget=13.6;

    // A small window stops at 60 percent. A laptop screen with far more pixels
    // than this game needs may go lower, but never under 600 drawn lines.
    inline int Lowest(int Height)
    {
        int I=3;
        while (I<Last && Height*Steps[I+1]>=60000) ++I;
        return I;
    }
    // About a third of the work does not care how many pixels there are.
    // Measured on an Intel UHD 770 at 1080p: 23.8 ms at 85, 15.8 at 60.
    inline double Guess(double Busy,int From,int To)
    {
        const auto Share=[](int I){const double R=double(Steps[I])/Steps[0]; return 1./3.+2./3.*R*R;};
        return Busy*Share(To)/Share(From);
    }

    class Governor
    {
    public:
        explicit Governor(int InFloor=3) : Floor(InFloor) {}
        void Limit(int InFloor) { Floor=InFloor; }
        // Dt in seconds and the chip's own time in ms. True when the step changed.
        bool Frame(double Dt,double Busy)
        {
            // Loading, a pause or a missing timer says nothing about the scene.
            if (!(Busy>.1) || Busy>200. || !(Dt>0.) || Dt>.25) return false;
            if (Rest>0.) { Rest-=Dt; return false; }
            Sum+=Busy; Time+=Dt; ++Count;
            if (Time<Window || Count<20) return false;
            Mean=Sum/Count;
            Sum=Time=0.; Count=0;
            if (Mean>Late && At<Floor)
            {
                // Straight to the sharpest step that should fit.
                const int From=At;
                do ++At; while (At<Floor && Guess(Mean,From,At)>Late);
                // Every failed climb makes the next one wait longer.
                if (bClimbed) Patience=Patience<120. ? Patience*2. : Patience;
                bClimbed=false; Calm=0.; Rest=.5;
                return true;
            }
            if (At>0 && Guess(Mean,At,At-1)<Budget) Calm+=Window; else Calm=0.;
            if (Calm<Patience) return false;
            --At;
            bClimbed=true; Calm=0.; Rest=.5;
            return true;
        }
        int Percent() const { return Steps[At]; }
        double Average() const { return Mean; }

    private:
        static constexpr double Window=1.;
        double Sum=0., Time=0., Mean=0., Calm=0., Rest=2., Patience=6.;
        int Count=0, At=0, Floor;
        bool bClimbed=false;
    };
}
