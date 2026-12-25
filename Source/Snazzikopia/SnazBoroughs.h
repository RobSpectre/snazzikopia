#pragma once

// Which island she is standing on, which bridges join them, and which one to
// cross first. Metres east and south, as in src/world/boroughs.js. No Unreal
// types, so tests/snaz_boroughs.cpp can check it against the baked city.
namespace SnazBoroughs
{
    enum EIsland : int { Water=-1, Manhattan, Staten, Brooklyn, Queens, Bronx, Liberty, Islands };
    struct Spot { double East=0., South=0.; };
    struct Area
    {
        int Island;
        double West, North, East, South;
        constexpr bool Holds(Spot P,double Edge=0.) const
        {
            return P.East>=West-Edge && P.East<=East+Edge && P.South>=North-Edge && P.South<=South+Edge;
        }
    };
    // Luna Park and the Cyclone stand on the same island as Coney.
    inline constexpr Area Areas[]={
        {Manhattan,-35.,-72.,35.,21.},{Manhattan,35.,-24.2,47.,-3.2},{Staten,-78.,35.,-14.,71.},
        {Brooklyn,0.,35.,78.,71.},{Brooklyn,78.,-6.,155.,71.},{Brooklyn,155.,-6.,195.,148.},
        {Queens,49.,-36.,78.,21.},{Bronx,12.,-90.,45.,-78.},{Liberty,-53.,7.,-43.,18.}};
    inline constexpr const char* Names[Islands]={"Manhattan","Staten Island","Brooklyn","Queens","The Bronx","Liberty Island"};

    // The two ends of each crossing, on the shore. The last one is not a
    // bridge: Queens and Luna Park simply touch.
    struct Bridge
    {
        const char* Name;
        int From, To;
        Spot A, B;
        double Half;
    };
    inline constexpr Bridge Bridges[]={
        {"Brooklyn Bridge",Manhattan,Brooklyn,{17.,21.},{17.,35.},3.8},
        {"The ferry pier",Manhattan,Staten,{-23.,21.},{-23.,35.},2.2},
        {"The ferry pier",Liberty,Manhattan,{-43.,12.},{-35.,12.},2.2},
        {"Verrazzano Bridge",Staten,Brooklyn,{-14.,40.},{0.,40.},3.8},
        {"Pulaski Bridge",Queens,Brooklyn,{60.,21.},{60.,35.},3.8},
        {"Queensboro Bridge",Manhattan,Queens,{35.,-28.},{49.,-28.},3.8},
        {"Willis Avenue Bridge",Manhattan,Bronx,{29.,-72.},{29.,-78.},3.8},
        {"Madison Avenue Bridge",Manhattan,Bronx,{18.,-72.},{18.,-78.},3.8},
        {"Queens",Queens,Brooklyn,{77.,8.},{79.,8.},12.}};
    inline constexpr int Crossings=sizeof(Bridges)/sizeof(Bridges[0]);

    constexpr double Magnitude(double V) { return V<0. ? -V : V; }
    // Good enough to compare two walks, and it needs no square root.
    constexpr double Between(Spot A,Spot B)
    {
        const double E=Magnitude(A.East-B.East), S=Magnitude(A.South-B.South);
        return (E>S ? E : S)+.41*(E>S ? S : E);
    }
    constexpr int Island(Spot P)
    {
        for (const Area& A : Areas) if (A.Holds(P)) return A.Island;
        return Water;
    }
    // The bridge under her feet, or -1.
    constexpr int Deck(Spot P)
    {
        if (Island(P)!=Water) return -1;
        for (int I=0; I<Crossings; ++I)
        {
            const Bridge& B=Bridges[I];
            const bool bUp=B.A.East==B.B.East;
            const Area Road{Water,(B.A.East<B.B.East ? B.A.East : B.B.East)-(bUp ? B.Half : 0.),
                (B.A.South<B.B.South ? B.A.South : B.B.South)-(bUp ? 0. : B.Half),
                (B.A.East>B.B.East ? B.A.East : B.B.East)+(bUp ? B.Half : 0.),
                (B.A.South>B.B.South ? B.A.South : B.B.South)+(bUp ? 0. : B.Half)};
            if (Road.Holds(P)) return I;
        }
        return -1;
    }
    constexpr const char* Name(Spot P)
    {
        const int Here=Island(P), Over=Deck(P);
        return Here!=Water ? Names[Here] : Over>=0 ? Bridges[Over].Name : "New York Harbor";
    }

    struct Leg { double Cost=1.e9; Spot First; bool bCross=false; };
    // The shortest way from a point on one island to a point on another, and
    // the shore end of the first bridge on it. Three bridges reach anywhere.
    constexpr Leg Walk(int From,Spot Start,int To,Spot End,int Depth=3)
    {
        if (From==To) return {Between(Start,End),End,false};
        Leg Best;
        if (!Depth) return Best;
        for (const Bridge& B : Bridges)
        {
            const bool bOut=B.From==From;
            if (!bOut && B.To!=From) continue;
            const Spot Near=bOut ? B.A : B.B, Far=bOut ? B.B : B.A;
            const double Cost=Between(Start,Near)+Between(Near,Far)+Walk(bOut ? B.To : B.From,Far,To,End,Depth-1).Cost;
            if (Cost<Best.Cost) Best={Cost,Near,true};
        }
        return Best;
    }
    // Where the arrow should point. At the foot of a bridge it already looks
    // across, so that it never swings round under her.
    constexpr Spot Toward(Spot Feet,Spot Goal)
    {
        const int Target=Island(Goal), Over=Deck(Feet);
        int Here=Island(Feet);
        if (Target==Water || (Here==Water && Over<0)) return Goal;
        if (Over>=0)
        {
            const Bridge& B=Bridges[Over];
            const double Back=Between(Feet,B.A)+Walk(B.From,B.A,Target,Goal).Cost;
            const double On=Between(Feet,B.B)+Walk(B.To,B.B,Target,Goal).Cost;
            return On<Back ? B.B : B.A;
        }
        const Leg Way=Walk(Here,Feet,Target,Goal);
        if (!Way.bCross) return Goal;
        for (const Bridge& B : Bridges)
        {
            if (Between(Way.First,B.A)==0. && Between(Feet,B.A)<4.) return B.B;
            if (Between(Way.First,B.B)==0. && Between(Feet,B.B)<4.) return B.A;
        }
        return Way.First;
    }
}
