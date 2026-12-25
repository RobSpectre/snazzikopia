#pragma once

// How the staff stand, work, listen and get about, without any Unreal types,
// so tests/snaz_staff.cpp can check every pose for jumps. Degrees and
// centimetres. Forward is positive, whichever way the rig's axes run.
#include <algorithm>
#include <cmath>
#include <cstring>

namespace SnazStaff
{
    constexpr double Pi=3.14159265358979323846;
    enum EWho { Bartender, Ticket, Usher, DoorGoblin, Sound, Operator, Balcony, Gate, Starter, Marshal, Anybody };
    enum EMove { Step, Scamper, Slide };

    inline EWho Who(const char* Id)
    {
        static const char* const Names[]={"staff-bartender","staff-ticket","staff-usher","staff-doorgoblin",
            "staff-sound","staff-operator","staff-balcony","staff-gate","staff-starter","staff-marshal"};
        for (int I=0; I<Anybody; ++I) if (!std::strcmp(Id,Names[I])) return EWho(I);
        return Anybody;
    }
    inline EMove Move(const char* Id)
    {
        return !std::strcmp(Id,"scamper") ? Scamper : !std::strcmp(Id,"slide") ? Slide : Step;
    }

    inline double Clamp(double V,double Low,double High) { return std::min(High,std::max(Low,V)); }
    inline double Smooth(double T) { T=Clamp(T,0.,1.); return T*T*(3.-2.*T); }
    // A swell from 0 to 1 and back that lasts Hold, once every Every seconds.
    inline double Beat(double Time,double Every,double Hold)
    {
        const double T=std::fmod(Time,Every)/Hold;
        return T<1. ? std::pow(std::sin(T*Pi),2.) : 0.;
    }
    // Up quickly, held, and down again. For looking at things.
    inline double Hold(double Time,double Every,double Length,double Edge)
    {
        const double T=std::fmod(Time,Every);
        return Smooth(T/Edge)*Smooth((Length-T)/Edge);
    }

    struct FPose
    {
        double Lift=0., Lean=0., Turn=0., Roll=0.;          // the whole figure
        double Nod=0., Look=0., Tip=0., Neck=0.;            // the head
        double Raise[2]={}, Out[2]={};                      // left arm, right arm
        double Leg[2]={};
        double Jaw=0.;
    };

    // From the post to the mark, or back. Along runs from 0 to 1.
    inline double Length(EMove Kind,double Metres)
    {
        switch (Kind)
        {
        case Scamper: return 1.1;
        case Slide: return 1.2;
        default: return Clamp(.35+Metres*.3,.5,1.4);
        }
    }
    struct FTravel { double Along=0., Lift=0., Lean=0., Roll=0., Stride=0.; };
    // T is the share of the time gone by, whichever way he is going.
    inline FTravel Travel(EMove Kind,double T)
    {
        T=Clamp(T,0.,1.);
        FTravel Out;
        const double Air=Smooth(T*8.)*Smooth((1.-T)*8.);
        switch (Kind)
        {
        case Scamper: // five hops of six centimetres
            Out.Along=Smooth(T);
            Out.Lift=6.*std::fabs(std::sin(T*5.*Pi));
            Out.Lean=11.*Air;
            Out.Stride=std::sin(T*10.*Pi)*34.*Air;
            break;
        case Slide:
        {
            // On the belly for the first three quarters. Then he gets up and
            // hopes that nobody saw.
            const double Down=Smooth(T/.14)*(1.-Smooth((T-.75)/.25));
            const double Go=Clamp(T/.75,0.,1.);
            Out.Along=1.-std::pow(1.-Go,2.2);
            Out.Lean=80.*Down;
            Out.Lift=27.*Down;
            Out.Roll=5.*std::sin(T*9.)*Down;
            break;
        }
        default:
            Out.Along=Smooth(T);
            Out.Roll=6.*std::sin(T*4.*Pi)*Air;
            Out.Lift=1.6*std::fabs(std::sin(T*4.*Pi));
            Out.Stride=std::sin(T*4.*Pi)*22.*Air;
            break;
        }
        return Out;
    }

    // The arms are sculpted at the job: glass, list, watch and lever are always
    // on the right (1) and already up, so every raise below adds to that. These
    // five have a left arm that hangs and can be lifted to make a point.
    inline bool Hangs(EWho Kind) { return Kind==Ticket || Kind==Usher || Kind==Sound || Kind==Operator || Kind==Balcony; }

    // Work, Heed and Talk are weights from 0 to 1: at the job, listening to
    // somebody, and speaking. They always fade, so the sum is smooth.
    inline FPose Pose(EWho Kind,double Time,double Work,double Heed,double Talk)
    {
        FPose P;
        const double Breath=std::sin(Time*2.3);
        P.Lift=.5*Breath;
        P.Nod=-1.4*Breath;
        P.Out[0]=P.Out[1]=3.;
        const auto Hum=[&](double Rate,double Shift=0.){return std::sin(Time*Rate+Shift);};
        switch (Kind)
        {
        case Bartender:
        {
            // Polishes, then holds the glass to the light and finds a spot.
            const double Light=Hold(Time,7.,2.1,.4);
            const double Rub=(1.-Light)*Work;
            P.Raise[1]=30.*Light*Work; P.Out[1]-=13.*Rub;
            P.Raise[0]=20.*Rub+7.*Rub*std::sin(Time*2.*Pi*1.4); P.Out[0]-=13.*Rub-6.*Rub*std::cos(Time*2.*Pi*1.4);
            P.Nod+=(12.*(1.-Light)-9.*Light)*Work; P.Look-=(3.+13.*Light)*Work; P.Tip+=7.*Light*Work;
            break;
        }
        case Ticket:
        {
            // Three gulls slowly run out of height, and pull themselves together.
            const double T=std::fmod(Time,8.);
            const double Sag=Smooth(T/6.6)*(1.-Smooth((T-6.9)/.35));
            const double Snap=Smooth((T-6.9)/.25)*(1.-Smooth((T-7.3)/.6));
            P.Lift-=5.*Sag*Work; P.Lean+=5.*Sag*Work; P.Roll+=(2.6*Hum(1.1)+3.*Sag*Hum(2.7))*Work;
            P.Look+=13.*Hum(.63)*Work; P.Tip+=6.*Hum(.9,1.)*Work-6.*Snap*Work; P.Nod+=(8.*Sag-9.*Snap)*Work;
            P.Out[0]+=(8.*Snap+4.*Sag)*Work; P.Out[1]+=(8.*Snap+4.*Sag)*Work;
            break;
        }
        case Usher:
            P.Roll+=5.*Hum(1.9)*Work; P.Lift+=1.1*std::fabs(Hum(1.9))*Work;
            P.Raise[1]=9.*Work; P.Out[1]+=(3.+12.*Hum(.95))*Work; P.Look+=12.*Hum(.95)*Work;
            break;
        case DoorGoblin:
        {
            // Tick, look up, count the queue, nod.
            const double Up=Hold(Time,4.6,1.7,.25), Mark=1.-Up;
            P.Raise[1]=9.*Mark*Work; P.Out[1]-=9.*Mark*Work;
            P.Raise[0]=(13.*Mark-12.*Up+4.*Hum(9.)*Mark)*Work; P.Out[0]-=18.*Mark*Work;
            P.Nod+=(17.*Mark-4.*Up+6.*Up*Hum(8.))*Work; P.Look+=(16.*Up-9.*Mark)*Work;
            break;
        }
        case Sound:
        {
            const double Pulse=std::pow(.5+.5*std::cos(Time*2.*Pi*146./60.),1.6);
            P.Nod+=(3.+10.*Pulse)*Work; P.Lift-=1.3*Pulse*Work; P.Tip+=4.*Hum(1.3)*Work;
            P.Raise[1]=(9.*Pulse-4.)*Work; P.Out[0]+=5.*Pulse*Work;
            break;
        }
        case Operator:
            // Into a wind that only he has.
            P.Roll+=(8.+1.6*Hum(3.1)*Hum(.7))*Work; P.Tip-=(5.+1.5*Hum(2.6))*Work;
            P.Raise[1]=(5.+9.*Hum(.8))*Work; P.Out[0]+=(9.+4.*Hum(3.6))*Work; P.Look+=8.*Hum(.55)*Work;
            break;
        case Balcony:
        {
            // The tall gentleman is in the way on both sides.
            const double Side=std::tanh(3.4*Hum(1.15))/std::tanh(3.4);
            P.Roll+=14.*Side*Work; P.Look+=9.*Side*Work; P.Raise[1]=30.*Work; P.Out[1]-=14.*Work; P.Nod-=5.*Work;
            break;
        }
        case Gate:
        {
            const double Wide=Hold(Time,5.2,2.8,.55);
            P.Raise[0]=P.Raise[1]=(3.+15.*Wide)*Work; P.Out[0]+=30.*Wide*Work; P.Out[1]+=30.*Wide*Work;
            P.Look+=11.*Wide*Hum(3.2)*Work; P.Tip+=6.*Wide*Work; P.Roll+=2.*Hum(1.2)*Work;
            break;
        }
        case Starter:
        {
            // He checks the watch. It has not moved. He leans in.
            const double Peer=Hold(Time,6.4,3.1,.8);
            P.Neck+=6.*Peer*Work; P.Nod+=16.*Peer*Work; P.Look-=15.*Peer*Work;
            P.Raise[1]=24.*Peer*Work; P.Out[1]-=13.*Peer*Work; P.Roll+=1.4*Hum(.9)*Work;
            break;
        }
        case Marshal:
        {
            // A squirrel's head is always already somewhere else.
            const double Every=1.25, N=std::floor(Time/Every), T=std::fmod(Time,Every);
            const auto Spot=[](double K){return 34.*std::sin(K*2.399+.7)*std::cos(K*1.31);};
            P.Look+=(Spot(N-1.)+(Spot(N)-Spot(N-1.))*Smooth(T/.11))*Work;
            P.Lift+=1.4*std::fabs(Hum(11.))*Beat(Time,3.7,1.4)*Work;
            P.Raise[0]=P.Raise[1]=5.*Work; P.Out[0]-=5.*Work; P.Out[1]-=5.*Work;
            break;
        }
        default:
            P.Look+=10.*Hum(.7)*Work; P.Roll+=1.6*Hum(1.1)*Work;
            break;
        }
        // Whoever is not speaking listens, with the head a little to one side.
        P.Tip+=6.*Heed*(1.-Talk); P.Nod+=2.2*Heed*(1.-Talk)*Hum(1.7);
        // The speaker nods along with himself and the free hand joins in.
        const double Word=std::sin(Time*2.*Pi*3.2);
        P.Nod+=5.*Talk*Word; P.Tip+=4.*Talk*Hum(2.1);
        const double Free=Hangs(Kind) ? 1. : .3;
        P.Raise[0]+=Talk*Free*(35.+10.*Hum(4.3))*(1.-Work); P.Out[0]+=Talk*(3.+6.*Free+7.*Hum(2.9))*(1.-Work);
        P.Lift+=.8*Talk*std::fabs(Hum(5.1));
        P.Jaw=Talk*(.5+.5*std::sin(Time*2.*Pi*3.9))*(.72+.28*Hum(2.2));
        return P;
    }
}
