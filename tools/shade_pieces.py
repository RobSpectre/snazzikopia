"""Finishes of the building pieces for M_Snaz. tools/prepare.py puts them ahead of the city's."""

# Tile, tartan, knitting and pressed tin on the flat faces of a cube. Every
# pattern repeats a whole number of times in 100 cm, so neighbours line up, and
# melts into its own colour before it is finer than a pixel. The ids are in
# src/world/surfaces.js. src/finishes.js draws the same patterns for pictures.
PIECES = """
    BRANCH
    if (Id>19.5)
    {
        struct FDraw
        {
            // How much of a pixel lies inside an edge, or on a line.
            float Fill(float Out,float Pixel) { return saturate(.5-Out/Pixel); }
            float Line(float Off,float Thick,float Pixel) { return saturate((Thick-abs(Off))/Pixel+.5)*saturate(2.*Thick/Pixel); }
            float Hash(float2 P) { return frac(sin(dot(P,float2(12.99,78.23)))*4375.85); }
            float2 Loop(float2 P,float Count) { return P-Count*floor(P/Count); }
            // The relief of one square of pressed ceiling tin.
            float Tin(float2 P)
            {
                P=(frac(P/50.)-.5)*50.;
                float2 A=abs(P);
                float M=max(A.x,A.y), R=length(P), C=P.x*P.x/max(R*R,.01);
                C=2.*C-1.; C=2.*C*C-1.; C=2.*C*C-1.;
                float Along=(frac(min(A.x,A.y)/4.375)-.5)*4.375;
                float Bead=1.-length(float2(Along,M-17.5))/1.9;
                float Raised=max(max(1.-abs(M-22.)/2.2,1.-abs(R-9.-4.5*C)/2.),max(1.-R/3.2,Bead));
                return smoothstep(0.,.8,Raised);
            }
        } Draw;
        const float3 Cream=float3(1.,.86,.62), Brass=float3(.90,.55,.12), Ink=float3(.045,.028,.08);
        const float Pi=3.14159265;
        // Seen from the front, U runs right and up on every wall, whichever way
        // the piece was turned. A build has no bevels where its cubes meet.
        float Flip=Wall?(dot(Turn?B:T,cross(float3(0,0,1),N))<0.?-1.:1.):1.;
        float2 U=float2(F.x*Flip,F.y);
        float Pm=max(Px.x,Px.y);
        float3 Home=WSDemote(GetObjectWorldPosition(Parameters));
        float Own=floor(64.*Draw.Hash(floor(Home.xy/25.+.5)+floor(Home.z/25.+.5)*7.));
        Base=Paint*Paint*lerp(.92,1.07,Far.r)*(1.+.16*Edge*Edge);
        Rough=.8;
        BRANCH
        if (Id<20.5)
        {
            // Glazed squares, each a little out of true.
            float2 C=U/12.5, In=(frac(C)-.5)*2.;
            float2 Gap=(1.-abs(In))*6.25;
            float Seen=saturate(1.8-Pm*.16), Grout=max(Draw.Line(Gap.x,.62,Px.x),Draw.Line(Gap.y,.62,Px.y));
            float Tone=Draw.Hash(floor(C)+Own), Lift=Draw.Hash(floor(C)*3.+Own+5.);
            // Pale tiles get a darker joint, or the wall turns into paper.
            float3 Joint=lerp(lerp(Base,Cream,.72),Base*.42,smoothstep(.30,.55,dot(Base,float3(.3,.6,.1))));
            Base*=lerp(1.,.88+.20*Tone,Seen);
            Base=lerp(Base,Joint,Grout);
            // From afar the glints of the glaze would be finer than a pixel and
            // glitter, so the wall takes one soft shine instead.
            float Near=saturate(1.7-Pm*.9);
            Lean=(In*In*In*.22+(float2(Tone,Lift)-.5)*.09)*Near*(1.-Grout);
            Shine=1.-Grout;
            Rough=.36-.18*Near;
        }
        else if (Id<21.5)
        {
            // White penny hexes. Seven of them make a flower every half metre.
            float2 S=float2(100./12.,101.035/7.), V2=float2(U.x,U.y*1.01035);
            float2 A=V2-S*floor(V2/S+.5), D=V2-S*(floor(V2/S)+.5);
            if (dot(D,D)<dot(A,A)) A=D;
            float2 Mid=V2-A, X=abs(A);
            float Rim=4.1667-max(X.x,X.x*.5+X.y*.8660254);
            float2 One=Mid-float2(50.,101.035)*floor(Mid/float2(50.,101.035)+.5);
            float2 Two=Mid-float2(29.1667,50.5175);
            Two-=float2(50.,101.035)*floor(Two/float2(50.,101.035)+.5);
            float Away=min(length(One),length(Two));
            float3 White=float3(.93,.84,.72)*lerp(.92,1.07,Far.r);
            float Tone=Draw.Hash(Draw.Loop(floor(Mid*float2(.24,.13857)+.5),24.)+.5);
            float Seen=saturate(1.8-Pm*.24);
            Base=Away<2.?Brass:(Away<10.?Base:White);
            Base*=lerp(1.,.90+.16*Tone,Seen);
            float Grout=Draw.Line(Rim,.42,Pm);
            Base=lerp(Base,float3(.23,.19,.25),Grout*.85);
            Lean=A/4.1667*dot(A,A)*.012*Seen;
            Shine=1.-Grout;
            Rough=.2;
        }
        else if (Id<22.5)
        {
            // Oak parquet, three to one, turning a corner at every plank.
            float2 C=(U+50.)*.12, I=floor(C), In=C-I;
            float K=I.x-I.y-6.*floor((I.x-I.y)/6.);
            bool Along=K<2.5;
            float2 Plank=Along?float2(I.x-K,I.y):float2(I.x,I.y-(5.-K));
            float2 L=Along?float2(In.y,(K+In.x)/3.):float2(In.x,(5.-K+In.y)/3.);
            Plank=Draw.Loop(Plank,12.);
            float Tone=Draw.Hash(float2(Plank.x*3.+7.,Plank.y)), Seen=saturate(1.8-Pm*.24);
            float2 Grid=float2(L.y*25./150.,L.x*8.333/24.)+float2(Tone*7.3,Tone*3.1);
            float Vein=Texture2DSampleLevel(Noise,NoiseSampler,Grid,0.).r-.5;
            float Ring=sin((L.x*8.333+Vein*18.)*2.3+Tone*40.)*saturate(1.6-Pm*.9);
            Base*=lerp(1.,.70+.52*Tone,Seen)*(1.+Vein*.5*Seen+Ring*.07);
            Base=lerp(Base,Base*float3(1.04,.96,.92),Seen*frac(Tone*7.));
            float2 Gap=float2(.5-abs(L.x-.5),.5-abs(L.y-.5))*float2(8.333,25.);
            float Joint=max(Draw.Line(Gap.x,.34,Pm),Draw.Line(Gap.y,.34,Pm));
            Base*=1.-.62*Joint;
            Rough=.5;
            Spec=.3;
        }
        else if (Id<23.5)
        {
            // Tartan. Whichever thread is on top shows its colour.
            float2 P=frac(U/50.+.25)*50.;
            float Twill=frac((U.x+U.y)/2.5), Fade=saturate(1.9-Pm*1.3);
            float Over=lerp(.5,Twill<.5?1.:0.,Fade);
            float2 Wide2=float2(Draw.Line(P.x-15.,9.,Px.x),Draw.Line(P.y-15.,9.,Px.y));
            float2 Thin=float2(Draw.Line(P.x-36.,1.,Px.x),Draw.Line(P.y-36.,1.,Px.y));
            float2 Gilt=float2(Draw.Line(P.x-15.,1.15,Px.x),Draw.Line(P.y-15.,1.15,Px.y));
            float2 Show=float2(lerp(.35,1.,Over),lerp(1.,.35,Over));
            float3 Dark=Base*.24;
            Base=lerp(Base,Dark,.52*Wide2.x);
            Base=lerp(Base,Dark,.52*Wide2.y);
            Base=lerp(Base,Cream,.80*max(Thin.x*Show.x,Thin.y*Show.y));
            Base=lerp(Base,Brass,.72*max(Gilt.x*Show.x,Gilt.y*Show.y));
            Base*=1.+(Over-.5)*.22;
            Lean=float2(1.,1.)*(Twill-.5)*.35*Fade;
            Rough=.9;
            Fuzz=.5;
        }
        else if (Id<24.5)
        {
            // Buttoned diamonds that puff up between their seams.
            float2 P=float2(U.x+U.y,U.x-U.y)/25., In=(frac(P)-.5)*2., Knot=floor(P+.5);
            float M=max(abs(In.x),abs(In.y)), Seen=saturate(1.8-Pm*.12);
            float Out=length(U-float2(Knot.x+Knot.y,Knot.x-Knot.y)*12.5);
            Base*=lerp(1.,1.14-.72*pow(M,7.),Seen);
            float2 Puff=In*In*In*.55+In*.12;
            Lean=float2(Puff.x+Puff.y,Puff.x-Puff.y)*Seen;
            float Button=Draw.Fill(Out-2.2,Pm)*saturate(4.4/Pm);
            Base=lerp(Base,Brass,Button);
            Lean=lerp(Lean,(U-float2(Knot.x+Knot.y,Knot.x-Knot.y)*12.5)*.3,Button);
            Metal=Button;
            Rough=lerp(.6,.3,Button);
            Spec=.3;
            Fuzz=.4*(1.-Button);
        }
        else if (Id<25.5)
        {
            // Two braids to a face, a rib either side and moss stitch between.
            float X=(frac(U.x/50.+.5)-.5)*50., Turned=U.y*Pi*.08;
            float Swing=sin(Turned)*6.6, Steep=cos(Turned)*1.66, Fade=saturate(1.9-Pm*.62), Close=saturate(1.9-Pm*1.1);
            bool Over=Steep>0.;
            // Measured across the strand, so it keeps its width where it leans.
            Steep=1./sqrt(1.+Steep*Steep);
            float Near2=(X-(Over?Swing:-Swing))*Steep, Under=(X+(Over?Swing:-Swing))*Steep;
            float A=1.-Near2*Near2/20., C=1.-Under*Under/20.;
            float Stitch=abs(frac(U.y*.24+(A>0.?abs(Near2):abs(Under))*.20)-.5)*2.;
            float3 Yarn=Base;
            if (A>0.)
            {
                Base=Yarn*(.62+.52*sqrt(A))*lerp(1.,.84+.26*Stitch,Close);
                Lean=float2(Near2*.16,(Stitch-.5)*.3*Close)*Fade;
            }
            else if (C>0.)
            {
                Base=Yarn*(.42+.46*sqrt(C))*lerp(1.,.84+.26*Stitch,Close);
                Lean=float2(Under*.16,(Stitch-.5)*.3*Close)*Fade;
            }
            else
            {
                float Rib=1.-abs(abs(X)-14.)/1.7;
                float2 Moss=sin(U*Pi*.5);
                Base=Yarn*lerp(.66,.66+.13*Moss.x*Moss.y,Fade);
                Lean=cos(U*Pi*.5)*Moss.yx*-.28*Fade;
                if (Rib>0.) { Base=Yarn*(.80+.34*sqrt(Rib)); Lean=float2((abs(X)-14.)*sign(X)*.4,0.)*Fade; }
            }
            Rough=.95;
            Fuzz=.6;
        }
        else if (Id<26.5)
        {
            // Two sizes of chips, ground flat and polished.
            for (int Layer=0; Layer<2; ++Layer)
            {
                float Count=Layer?14.:8., Size=100./Count, Seen=saturate(1.8-Pm*(Layer?.42:.20));
                float2 Cell=floor(U/Size-.5);
                for (int I=0; I<4; ++I)
                {
                    float2 At=Cell+float2(I%2,I/2), Id2=Draw.Loop(At,Count)+Count;
                    float R1b=Draw.Hash(Id2), R2b=Draw.Hash(Id2.yx+31.), S, C;
                    float2 D=U-(At+.3+.4*float2(R1b,R2b))*Size;
                    sincos(R1b*6.283,S,C);
                    D=abs(float2(D.x*C+D.y*S,D.y*C-D.x*S));
                    float Out=max(max(D.x*(1.+R2b),D.y*1.2),(D.x+D.y)*.82)-Size*.32*(.55+.6*R2b);
                    float Pick=frac(R1b*7.7+R2b)*5.;
                    float3 Chip=Pick<1.?Cream:(Pick<2.?float3(.42,.04,.14):(Pick<3.?float3(.85,.42,.08):(Pick<4.?float3(.05,.32,.28):Ink)));
                    Base=lerp(Base,Chip,Draw.Fill(Out,Pm)*Seen);
                }
            }
            Shine=1.;
            Rough=.2;
        }
        else if (Id<27.5)
        {
            // Pressed ceiling tin with a beaded frame and an eight-petal flower.
            float Seen=saturate(1.8-Pm*.36), Step2=max(.55,Pm*.5);
            float Height=Draw.Tin(U);
            Lean=(Height-float2(Draw.Tin(U+float2(Step2,0.)),Draw.Tin(U+float2(0.,Step2))))/Step2*.95*Seen;
            float2 Sheet=abs(frac(U/50.)-.5)*50.;
            float Seam=Draw.Line(25.-max(Sheet.x,Sheet.y),.4,Pm);
            // From across the street only the frames are left.
            float Frame=Draw.Line(max(Sheet.x,Sheet.y)-21.5,3.,Pm)*saturate(1.8-Pm*.12);
            Base*=lerp(.76+.34*Frame,.46+.80*Height,Seen)*(1.-.5*Seam);
            Metal=1.;
            Rough=.34;
            Spec=.5;
        }
        else if (Id<28.5)
        {
            // Wallpaper with moons and stars in gold foil, half dropped.
            float2 Size=float2(25.,100./3.);
            float Strip=floor(U.x/Size.x);
            float2 P=float2(frac(U.x/Size.x)-.5,frac(U.y/Size.y+.5*(Strip-2.*floor(Strip*.5)))-.5)*Size;
            float Foil=Draw.Fill(max(length(P-float2(0.,4.))-6.6,5.5-length(P-float2(-3.2,5.6))),Pm);
            float3 Stars[3]={float3(-3.,6.4,3.4),float3(7.2,-8.8,3.4),float3(-6.6,-8.,2.6)};
            for (int I=0; I<3; ++I)
            {
                float2 D=sqrt(abs(P-Stars[I].xy)/Stars[I].z);
                Foil=max(Foil,Draw.Fill((D.x+D.y-1.)*Stars[I].z*.6,Pm)*saturate(2.4/Pm));
            }
            Foil*=saturate(1.9-Pm*.2);
            Base*=1.-.18*Draw.Line((frac(U.x/50.)-.5)*50.,.3,Px.x)+(Near.r-.5)*.10*Fine;
            Base=lerp(Base,float3(.95,.62,.22),Foil);
            Metal=step(.5,Foil)*.6;
            Rough=lerp(.85,.35,Foil);
        }
        else if (Id<29.5)
        {
            // Wavy glass set in pale mortar.
            float2 P=(frac(U/50.)-.5)*50., A=abs(P);
            float M=max(A.x,A.y), Seen=saturate(1.8-Pm*.12);
            float Mortar=Draw.Fill(22.8-M,Pm), Bend=P.x*.52+sin(P.y*.251)*1.15;
            float Wave=.5+.5*sin(Bend), Rim=saturate((M-15.5)/7.), Sheen=saturate(1.-abs(P.x-P.y*.6+6.)/5.);
            float3 Glass=lerp(Base*lerp(.8,.52+.52*Wave,Seen),float3(.78,.95,1.),.50*Rim*Rim+.34*Sheen*Seen);
            Base=lerp(Glass,float3(.55,.58,.66),Mortar);
            Lean=(float2(cos(Bend)*.28,0.)+P*Rim*.035)*Seen*(1.-Mortar);
            Lamp+=.13*(1.-Mortar)*(1.-Rim*.5);
            Shine=1.-Mortar;
            Rough=lerp(.12,.8,Mortar);
        }
        else if (Id<30.5)
        {
            // Corrugated sheet, eight ribs to a cube.
            float Seen=saturate(1.8-Px.x*.16), S, C;
            sincos(U.x*Pi*.16,S,C);
            Base*=lerp(1.,.80+.30*S,Seen);
            Lean.x=-C*.85*Seen;
            Metal=1.;
            Rough=.34;
            Spec=.5;
        }
        else if (Id<31.5)
        {
            // Peppermint. The stripes climb round the corners.
            float K=frac((U.x+U.y)/50.+.25), Pixel=length(Px)/50.;
            float White=max(Draw.Line(K-.43,.18,Pixel),Draw.Line(K-.72,.03,Pixel));
            Base=lerp(Base,float3(1.,.90,.80),White);
            Lean=(K<.61?K-.43:K-.93)*.10;
            Shine=1.;
            Rough=.2;
        }
        else if (Id<32.5)
        {
            // Gingerbread, piped with sugar and dotted with sweets.
            float Seen=saturate(1.8-Pm*.30), S, C, S2, C2;
            sincos(U.x*Pi*.04,S,C);
            sincos(U.x*Pi*.08,S2,C2);
            float Wave=(U.y-9.*S)/sqrt(1.+1.28*C*C);
            float Edge2=(abs(U.y)-37.5-3.4*abs(S2))/sqrt(1.+.72*C2*C2);
            float Off=abs(Wave)<abs(Edge2)?Wave:Edge2*sign(U.y);
            float Sugar=Draw.Line(Off,1.75,Pm);
            float2 Dot=float2((frac(U.x*.04)-.5)*25.,(abs(U.y)-24.)*sign(U.y));
            float Pick=floor(U.x*.04)+(U.y>0.?0.:2.);
            Pick-=4.*floor(Pick*.25);
            float Sweet=Draw.Fill(length(Dot)-2.7,Pm);
            float Crumb=Texture2DSampleLevel(Noise,NoiseSampler,U/50.,0.).r-.5;
            Base*=1.+Crumb*.34*Seen+Grain.x*.5*Fine;
            Base*=1.-.35*saturate(1.-(abs(Off)-1.75)/1.6)*Seen;
            Base=lerp(Base,float3(1.,.93,.84),Sugar);
            Base=lerp(Base,Pick<.5?float3(.75,.03,.09):(Pick<1.5?float3(.05,.50,.30):(Pick<2.5?float3(.95,.50,.06):float3(.35,.10,.60))),Sweet);
            Lean=float2(0.,Off*.42)*Sugar+Dot*.30*Sweet;
            Shine=max(step(.5,Sugar)*.55,step(.5,Sweet));
            Rough=lerp(.88,.35,max(Sugar,Sweet));
        }
        else
        {
            // Leopard. Broken rings around a darker middle.
            float Size=100./6., Seen=saturate(1.8-Pm*.22);
            float2 Cell=floor(U/Size-.5);
            float3 Coat=Base*(1.+Grain.y*.5*Fine);
            Base=Coat;
            for (int I=0; I<4; ++I)
            {
                float2 At=Cell+float2(I%2,I/2), Id2=Draw.Loop(At,6.);
                float R1b=Draw.Hash(Id2+float2(0.,9.)), R2b=Draw.Hash(Id2.yx+float2(4.,0.));
                float2 D=U-(At+.3+.4*float2(R1b,R2b))*Size;
                float Bend=atan2(D.y,D.x), Long=length(D*float2(1.+.3*R2b,1.)), R=5.2+1.2*sin(3.*Bend+R1b*9.);
                float Ring=Draw.Fill(abs(Long-R*.76)-R*.24,Pm)*saturate((sin(Bend*2.+R1b*20.)+.72)*4.+.5);
                Base=lerp(Base,Coat*.52,Draw.Fill(Long-R*.6,Pm)*Seen);
                Base=lerp(Base,Ink,Ring*Seen);
            }
            Rough=.92;
            Fuzz=.8;
        }
        Lean.x*=Flip;
    }
    else"""
