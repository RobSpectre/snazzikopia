#pragma once

// What the placed pieces do when somebody touches them. Plain C++, so
// tests/snaz_house.cpp can check it without Unreal.
#include <cmath>
#include <cstdint>
#include <cstring>

namespace SnazHouse
{
    // The `use` tag of a block in src/blocks. State 0 always looks the way the
    // piece did before pieces did anything, so old saves open unchanged.
    enum class EUse : std::uint8_t { None, Lamp, Fire, Sit, Piano, Record, Gift, Dish, Knock };

    inline EUse Tag(const char* Name)
    {
        constexpr const char* Names[]={"","lamp","fire","sit","piano","record","gift","dish","knock"};
        for (int I=1; I<9; ++I)
        {
            // Unreal names do not care about capitals, and neither does this.
            const char *A=Name, *B=Names[I];
            while (*A && *B && (*A|32)==*B) { ++A; ++B; }
            if (!*A && !*B) return EUse(I);
        }
        return EUse::None;
    }

    // The songs a record player knows, in the order it plays them.
    constexpr int Songs=6;
    inline const char* Song(int State)
    {
        constexpr const char* Names[]={"music_date","music_finale","music_bowery","music_carnegie","music_lpr","music_townhall"};
        return State>=1 && State<=Songs ? Names[State-1] : "";
    }

    // The upright piano knows one tune, "Jingle Bells" from 1857. Every press
    // plays its next note, counted in half steps from the C of piano.wav.
    // Whoever sits down after a pause starts from the top.
    constexpr int TuneNotes=49;
    constexpr double TuneRest=6.;
    inline int TuneStep(int Note)
    {
        constexpr signed char Steps[TuneNotes]={
            4,4,4, 4,4,4, 4,7,0,2,4, 5,5,5,5, 5,4,4,4, 4,2,2,4, 2,7,
            4,4,4, 4,4,4, 4,7,0,2,4, 5,5,5,5, 5,4,4,4, 7,7,5,2, 0};
        return Steps[Note<0 ? 0 : Note%TuneNotes];
    }
    inline float TunePitch(int Step) { return float(std::pow(2.,Step/12.)); }

    inline int States(EUse Use)
    {
        switch (Use)
        {
        case EUse::Lamp: case EUse::Fire: case EUse::Gift: case EUse::Dish: return 2;
        case EUse::Record: return Songs+1;
        default: return 1;
        }
    }

    // Numbers from a damaged or a newer save become 0, never a refused save.
    inline std::uint8_t Known(EUse Use,int State) { return std::uint8_t(State>0 && State<States(Use) ? State : 0); }
    inline std::uint8_t Next(EUse Use,int State) { return std::uint8_t((Known(Use,State)+1)%States(Use)); }
    inline bool GoesDark(EUse Use) { return Use==EUse::Lamp || Use==EUse::Fire; }
    inline bool Shines(EUse Use,int State) { return !(GoesDark(Use) && State==1); }

    // Dye n is entry n-1. Saves hold the number, so only ever add to the end.
    constexpr int Dyes=12;
    inline std::uint32_t DyeColor(int Dye)
    {
        constexpr std::uint32_t Colors[Dyes]={0xd73848,0xf08a3c,0xf6b744,0xffebc4,0x41c5aa,0x20705a,
            0x54b8c6,0x3a4a8c,0x7b4a9c,0xf06aa0,0x7a4a38,0x3a2d4a};
        return Dye>=1 && Dye<=Dyes ? Colors[Dye-1] : 0;
    }
    inline std::uint8_t KnownDye(int Dye) { return std::uint8_t(Dye>=1 && Dye<=Dyes ? Dye : 0); }

    // The pots on the paint shelf. Pot 0 is the rinse, which brings back the
    // paint a piece came with. Belts in old saves may hold these names.
    constexpr int DyeVanilla=4;
    inline const char* PotId(int Dye)
    {
        constexpr const char* Ids[Dyes+1]={"dye_rinse","dye_cranberry","dye_marmalade","dye_honey","dye_vanilla","dye_mint","dye_spruce",
            "dye_robin","dye_midnight","dye_plum","dye_bubblegum","dye_cocoa","dye_ink"};
        return Dye>=0 && Dye<=Dyes ? Ids[Dye] : "";
    }
    inline const char* PotName(int Dye)
    {
        constexpr const char* Names[Dyes+1]={"Rinse","Cranberry","Marmalade","Honey","Vanilla","Mint","Spruce",
            "Robin\xE2\x80\x99s egg","Midnight","Plum","Bubblegum","Cocoa","Ink plum"};
        return Dye>=0 && Dye<=Dyes ? Names[Dye] : "";
    }

    // At most this many placed pieces own a light. The rest only glow.
    constexpr int MaxLamps=48;
    constexpr float LampPower=8.f;
    // A log fire breathes slowly and shivers a little on top of it.
    inline double Flicker(double Time) { return 1.+.10*std::sin(9.1*Time)+.06*std::sin(23.7*Time); }

    // Lamps in a crowd turn each other down, or a row of lanterns would bleach
    // the snow. Crowd adds up how close the others are, 1 for one on top of it.
    constexpr double CrowdRange=450.;
    inline double Crowd(double Distance) { return Distance<CrowdRange ? 1.-Distance/CrowdRange : 0.; }
    inline double Share(double Crowd) { return 1./std::sqrt(1.+1.4*Crowd); }

    // Neighbours of one colour burn as a single light, every second bulb on a
    // string of them. A small computer has eight lights for the whole street.
    constexpr double Together=190.;
    inline double Joined(int Others) { return 1.+.25*(Others<3 ? Others : 3); }

    // Who is close enough. Offsets run from her feet to the middle of the base
    // of the piece, in cm. Within Beside she need not even turn around.
    struct Reach { double Range, Cosine, Beside; };
    constexpr Reach Usual{140.,.5,112.}, Polite{95.,.75,35.}, Guest{160.,-1.,160.};
    inline bool Faces(double X,double Y,double FacingX,double FacingY,Reach Limit)
    {
        const double Range=std::sqrt(X*X+Y*Y);
        // Standing on it counts as facing it.
        return Range<35. || X*FacingX+Y*FacingY>=Limit.Cosine*Range;
    }
    // The lowest number is meant, and a negative one is out of reach. What is
    // in front of her beats what is behind her, unless it is twice as far.
    inline double Rank(double X,double Y,double Z,double FacingX,double FacingY,Reach Limit)
    {
        const double Range=std::sqrt(X*X+Y*Y);
        if (Range>Limit.Range || Z<-60. || Z>160.) return -1.;
        const double Full=X*X+Y*Y+Z*Z;
        if (Faces(X,Y,FacingX,FacingY,Limit)) return Full;
        return Range<=Limit.Beside ? Full*4. : -1.;
    }
    inline bool Near(double X,double Y,double Z,double FacingX,double FacingY,Reach Limit)
    {
        return Rank(X,Y,Z,FacingX,FacingY,Limit)>=0.;
    }

    // Three knocks, and then a while to answer.
    constexpr double Knocks[]={0.,.22,.50};
    constexpr float KnockTone[]={.80f,.80f,.72f};
    constexpr double KnockRest=6.;
    constexpr double SongReach=1400.;

    // What is inside a present. It depends on where it stands and on how many
    // were opened before it, so two side by side are seldom the same.
    constexpr const char* Surprises[]={"tree","snowman","neon","candle","sofa","keys","turntable","pumpkin","lights","snooze"};
    inline int Surprise(int X,int Y,int Z,int Opened)
    {
        std::uint32_t H=std::uint32_t(X)*73856093u^std::uint32_t(Y)*19349663u^std::uint32_t(Z)*83492791u;
        H^=H>>15; H*=0x2c1b3c6du; H^=H>>12;
        return int((H+std::uint32_t(Opened)*7u)%10u);
    }

    // What the pets would like her to do with the place, one bit each in the
    // journal. Only ever add to the end.
    enum EWish { FleurSill, MollySill, FullDish, Cave, Hearth, Couch, Record, Present, Wishes };
    constexpr int AllWishes=(1<<Wishes)-1, WishPay=10;
    // A journal from before the wishes holds 0. Nonsense is not refused.
    inline int KnownWishes(int Bits) { return Bits<0 ? 0 : Bits&AllWishes; }
    inline int Granted(int Bits,int Wish) { return Wish>=0 && Wish<Wishes ? KnownWishes(Bits)|1<<Wish : KnownWishes(Bits); }
    // The one to bring up next, or -1. The quick ones come first, and getting
    // everybody onto one piece of furniture comes last.
    inline int NextWish(int Bits)
    {
        constexpr int Order[Wishes]={FleurSill,MollySill,FullDish,Cave,Present,Record,Hearth,Couch};
        for (int Wish : Order) if (!(Bits>>Wish&1)) return Wish;
        return -1;
    }

    // Down, up a little past its size, and back within .18 seconds.
    inline double Pop(double Age) { return Age<0. || Age>=.18 ? 1. : 1.+.06*std::sin(3.14159265358979*Age/.18); }
    // What lands comes up out of the floor, a little too big, and settles.
    constexpr double LandTime=.2;
    inline double Landing(double Age)
    {
        if (Age>=LandTime) return 1.;
        const double T=Age<=0. ? 0. : Age/LandTime;
        return .78+.22*T+.2*std::sin(3.14159265358979*T)*T;
    }

    // Holding the button and pulling lays a row or a floor. Less than this many
    // pixels is a click by a shaky hand.
    constexpr double PullPixels=24.;
    constexpr int PullMost=100;
    struct Cells { int North, East; };
    inline Cells Pull(double North,double East)
    {
        // The shorter side has to mean it, so that a row stays a row.
        const bool bNorth=std::fabs(North)>=std::fabs(East);
        const auto Steps=[](double Way,double Share)
        {
            const int Count=int(std::floor(std::fabs(Way)/100.+Share));
            return Way<0. ? -Count : Count;
        };
        Cells Far{Steps(North,bNorth ? .5 : .25),Steps(East,bNorth ? .25 : .5)};
        const auto Size=[](int Way) { return (Way<0 ? -Way : Way)+1; };
        while (Size(Far.North)*Size(Far.East)>PullMost)
        {
            int& Long=Size(Far.North)>=Size(Far.East) ? Far.North : Far.East;
            Long+=Long<0 ? 1 : -1;
        }
        return Far;
    }

    // Furniture, rugs and candles stand on the real top of what is under them.
    // Plain cubes keep to the grid, and what hangs on a wall stays up there.
    inline bool Rests(double Wide,double Deep,double Low,double High,double Height,bool bSolid,bool bSculpt)
    {
        if (Low>(bSolid ? 12. : 2.)) return false;
        return bSculpt || Wide<96. || Deep<96. || High<Height-4.;
    }

    // The room she stands in, cell by cell, with her own in the middle. Column
    // tells about one cell of the plan, measured from her floor: how high the
    // lowest thing over her head is there (0 for the open sky), and whether a
    // wall fills it from the floor to over her head.
    constexpr double HeadRoom=180., Loft=900.;
    struct Room
    {
        static constexpr int Reach=9, Side=2*Reach+1;
        double Cover[Side][Side]={};  // 0 is not in the room
        bool Floor[Side][Side]={};    // has to be in sight
        double Lid=0.;                // what is this high or higher comes off
        int Cells=0;

        bool Has(int X,int Y) const
        {
            return X>=-Reach && X<=Reach && Y>=-Reach && Y<=Reach && Cover[X+Reach][Y+Reach]>0.;
        }
        template <class Look> static Room Around(Look Column)
        {
            Room Out;
            struct { double Cover; int Count; } Heights[8]={};
            int Queue[Side*Side], Head=0, Tail=0;
            const auto Enter=[&](int X,int Y)
            {
                if (X<-Reach || X>Reach || Y<-Reach || Y>Reach || Out.Has(X,Y)) return;
                bool bWall=false;
                const double Cover=Column(X,Y,bWall);
                if (Cover<=0. || (bWall && (X || Y))) return;
                Out.Cover[X+Reach][Y+Reach]=Cover;
                Queue[Tail++]=(X+Reach)*Side+Y+Reach;
                for (auto& Height : Heights)
                {
                    if (Height.Count && std::fabs(Height.Cover-Cover)>1.) continue;
                    Height.Cover=Cover;
                    ++Height.Count;
                    break;
                }
            };
            Enter(0,0);
            while (Head<Tail)
            {
                const int X=Queue[Head]/Side-Reach, Y=Queue[Head]%Side-Reach;
                ++Head;
                Enter(X+1,Y); Enter(X-1,Y); Enter(X,Y+1); Enter(X,Y-1);
            }
            Out.Cells=Tail;
            // Nobody has to see the floor of a doorway, or its posts would go.
            // A passage that is nothing but doorways is a room all the same.
            int Seen=0;
            for (int Pass=0; Pass<2 && !Seen; ++Pass)
                for (int I=0; I<Tail; ++I)
                {
                    const int X=Queue[I]/Side-Reach, Y=Queue[I]%Side-Reach;
                    const bool bDoor=(!Out.Has(X-1,Y) && !Out.Has(X+1,Y)) || (!Out.Has(X,Y-1) && !Out.Has(X,Y+1));
                    if (bDoor && !Pass) continue;
                    Out.Floor[X+Reach][Y+Reach]=true;
                    ++Seen;
                }
            // The ceiling most of the room has. A low doorway is not the roof.
            int Most=0;
            for (const auto& Height : Heights) if (Height.Count>Most) { Most=Height.Count; Out.Lid=Height.Cover; }
            return Out;
        }
        // Whether a piece in cell X,Y from Low to High has to go. SlopeX and
        // SlopeY are how far the line to the camera moves for each cm it climbs.
        bool Hides(int X,int Y,double Low,double High,double SlopeX,double SlopeY) const
        {
            if (!Cells || High<=1.) return false;
            const bool bInside=Has(X,Y);
            // Furniture and whatever hangs under the ceiling.
            if (bInside && Low<Cover[X+Reach][Y+Reach]-1. && Low<Lid-1.) return false;
            if (Low>=Lid-1.)
                for (int I=-2; I<=2; ++I) for (int J=-2; J<=2; ++J) if (Has(X+I,Y+J)) return true;
            // Does it, or anything it stands on, come between the lens and any
            // part of the floor? Half a wall may stay, but never its upper half.
            for (double Z=12.; Z<High+12.; Z+=25.)
            {
                const double Up=Z<High ? Z : High;
                for (int I=-1; I<=1; ++I) for (int J=-1; J<=1; ++J)
                {
                    const int AtX=int(std::floor((X*100.+I*33.-SlopeX*Up)/100.+.5));
                    const int AtY=int(std::floor((Y*100.+J*33.-SlopeY*Up)/100.+.5));
                    if (Has(AtX,AtY) && Floor[AtX+Reach][AtY+Reach]) return true;
                }
            }
            return false;
        }
    };

    // While she builds, whatever is this near to the cursor stays in the way.
    constexpr double AimRoom=130.;

    // Whether a box stands on the line from From to a lens far along Way.
    template <class Vector>
    bool Between(const Vector& From,const Vector& Way,const Vector& Low,const Vector& High)
    {
        double In=0., Out=1.e9;
        for (int I=0; I<3; ++I)
        {
            if (std::fabs(Way[I])<1.e-9)
            {
                if (From[I]<=Low[I] || From[I]>=High[I]) return false;
                continue;
            }
            double A=(Low[I]-From[I])/Way[I], B=(High[I]-From[I])/Way[I];
            if (A>B) { const double C=A; A=B; B=C; }
            In=A>In ? A : In;
            Out=B<Out ? B : Out;
            if (In>=Out) return false;
        }
        return true;
    }
}
