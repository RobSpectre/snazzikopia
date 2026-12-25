#include "../Source/Snazzikopia/SnazBoroughs.h"
#include <cassert>
#include <cmath>
#include <cstring>
#include <fstream>
#include <regex>
#include <string>

using namespace SnazBoroughs;
static bool Same(Spot A,Spot B) { return std::fabs(A.East-B.East)<.01 && std::fabs(A.South-B.South)<.01; }

int main()
{
    // The table is a copy of src/world/boroughs.js. Read that file and compare.
    std::ifstream File("src/world/boroughs.js");
    const std::string Text((std::istreambuf_iterator<char>(File)),{});
    assert(!Text.empty());
    const std::string N="(-?[0-9.]+)", Comma=",";
    int Lands=0, Spans=0;
    const std::regex Land("\n  island\\("+N+Comma+N+Comma+N+Comma+N);
    for (std::sregex_iterator I(Text.begin(),Text.end(),Land),End; I!=End; ++I)
    {
        const double W=std::stod((*I)[1]), No=std::stod((*I)[2]), E=std::stod((*I)[3]), S=std::stod((*I)[4]);
        bool bFound=false;
        for (const Area& A : Areas) bFound|=A.West==W && A.North==No && A.East==E && A.South==S;
        assert(bFound);
        ++Lands;
    }
    assert(Lands==int(sizeof(Areas)/sizeof(Areas[0])));
    const std::regex Span("bridge\\(kit,"+N+Comma+N+Comma+N+",(true|false)");
    for (std::sregex_iterator I(Text.begin(),Text.end(),Span),End; I!=End; ++I)
    {
        const double X=std::stod((*I)[1]), Z=std::stod((*I)[2]), Half=std::stod((*I)[3])*.5;
        const bool bUp=(*I)[4]=="true";
        const Spot A{X-(bUp ? 0. : Half),Z-(bUp ? Half : 0.)}, B{X+(bUp ? 0. : Half),Z+(bUp ? Half : 0.)};
        bool bFound=false;
        for (const Bridge& Way : Bridges)
            bFound|=(Same(Way.A,A) && Same(Way.B,B)) || (Same(Way.A,B) && Same(Way.B,A));
        assert(bFound);
        ++Spans;
    }
    assert(Spans==Crossings-1);

    // Every end is on the island it claims, give or take a step.
    for (const Bridge& B : Bridges)
    {
        const auto On=[](Spot P,int Which)
        {
            for (const Area& A : Areas) if (A.Island==Which && A.Holds(P,1.)) return true;
            return false;
        };
        assert(On(B.A,B.From) && On(B.B,B.To));
    }

    // From the Bowery the arrow leads over the Brooklyn Bridge to Coney.
    const Spot Bowery{20.,-1.3}, Coney{33.,58.}, Golf{-53.,62.}, Park{-6.,-54.};
    assert(Same(Toward(Bowery,Coney),{17.,21.}));
    assert(Same(Toward({17.,19.},Coney),{17.,35.}));
    assert(Same(Toward({17.,28.},Coney),{17.,35.}));
    assert(Same(Toward({17.,28.},Bowery),{17.,21.}));
    assert(Same(Toward({17.,37.},Coney),Coney));
    // Across town it is a straight line, and over open water too.
    assert(Same(Toward(Bowery,Park),Park));
    assert(Same(Toward({0.,28.},Coney),Coney));
    // Coney to the golf course goes over the Verrazzano. The Shed to Tribeca does not leave Manhattan.
    assert(Same(Toward(Coney,Golf),{0.,40.}));
    assert(Same(Toward({-26.,-20.8},{0.,6.}),{0.,6.}));
    // Two bridges away the arrow still starts with the nearest right one.
    assert(Same(Toward({29.,-84.},{60.,0.}),{29.,-78.}));
    // From anywhere to anywhere there is a way.
    for (const Area& A : Areas)
        for (const Area& B : Areas)
            assert(Walk(A.Island,{(A.West+A.East)*.5,(A.North+A.South)*.5},B.Island,{(B.West+B.East)*.5,(B.North+B.South)*.5}).Cost<1000.);

    assert(!std::strcmp(Name({-75.,68.}),"Staten Island"));
    assert(!std::strcmp(Name({60.,-10.}),"Queens"));
    assert(!std::strcmp(Name({29.,-84.}),"The Bronx"));
    assert(!std::strcmp(Name({42.,-28.}),"Queensboro Bridge"));
    assert(!std::strcmp(Name({0.,28.}),"New York Harbor"));
}
