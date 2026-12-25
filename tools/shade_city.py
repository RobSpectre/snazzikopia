"""City finishes for M_Snaz. tools/prepare.py inserts this into the toy shader."""

# Brick, stone, windows, planks and street setts, drawn on the flat faces of
# city boxes. src/world/surfaces.js picks the id and SnazMeshBatch.h gives each
# box its own random number in place of the fuzz.
CITY = """
    // City finishes are drawn on the flat faces of a box. F runs across and up
    // the face in centimetres, Seed belongs to the box and Px is a pixel.
    float Seed=Fur.x, R1=frac(Seed*17.3), R2=frac(Seed*71.7), R3=frac(Seed*43.1), R4=frac(Seed*139.1);
    float2 F=Face, H=Half, Px=Wide;
    bool Wall=abs(N.z)<.7, Turn=Wall && abs(T.z)>abs(B.z);
    if (Turn) { F=float2(Face.y,Face.x*sign(T.z)); H=float2(Half.y,Half.x); Px=float2(Wide.y,Wide.x); }
    else if (Wall) F.y*=sign(B.z);
    Px=max(Px,.02);
    float2 Lean=0;
    BRANCH
    if (Id<7.5)
    {
        if (Wall && min(H.x,H.y)>13.)
        {
            float2 In=H-clamp(min(H.x,H.y)*.12,2.5,7.), A=abs(F), U=F/H;
            float Glass=saturate((In.x-A.x)/Px.x+.5)*saturate((In.y-A.y)/Px.y+.5);
            // The upper sash is divided. The lower one stays clear for the cat.
            float Across=H.x<27.?1.:(H.x<80.?2.:4.), Meet=H.y<34.?-In.y:In.y*(R2<.5?.12:.38);
            float Pane=abs(frac((F.x/In.x*.5+.5)*Across+.5)-.5)*2.*In.x/Across;
            float Bars=max(saturate((1.5-Pane)/Px.x+.5)*saturate(3./Px.x)*(Across>1.5?1.:0.)*step(Meet,F.y),
                saturate((2.-abs(F.y-Meet))/Px.y+.5)*saturate(4./Px.y));
            float Wood=1.-Glass*(1.-Bars), Low=saturate(.5-.5*U.y), On=Lamp>.3?1.:0.;

            // Lamplight pools near the sill and turns amber under the ceiling.
            float3 Tone=On>.5?Base*lerp(float3(1.,1.,1.),Base,.45):float3(.10,.15,.36);
            float2 Spot=float2(U.x-(R3-.5)*.9,U.y+.25)*float2(1.,1.2);
            float3 Room=lerp(Tone*lerp(float3(1.,1.,1.),Tone,.8)*.30,Tone,saturate(Low*.75+.55*saturate(1.-dot(Spot,Spot))));

            // Up close there is a real little room. A ray from the eye finds
            // the floor, a side wall, the ceiling or the paper at the back.
            float Afar=saturate((max(Px.x,Px.y)-5.)/3.), Deep=clamp(In.y*.64,26.,82.);
            float3 XWay=Turn?B:T, YWay=Turn?T*sign(T.z):B*sign(B.z);
            float2 Slant=-float2(dot(V,XWay),dot(V,YWay))/max(dot(V,N),.2);
            BRANCH
            if (Afar<1.)
            {
                float2 Walls=float2(In.x*1.12+3.,In.y);
                float2 Meets=(Walls-F*sign(Slant))/max(abs(Slant),.001);
                float Back=min(Deep,min(Meets.x,Meets.y));
                float3 At3=float3(F+Slant*Back,Back);
                bool OnSide=Meets.x<=Back+.01, OnLevel=!OnSide && Meets.y<=Back+.01, OnBack=!OnSide && !OnLevel;
                float Sharp=saturate(2.-max(Px.x,Px.y)*.4), Shop=step(80.,H.x);
                float3 Paper=R4<.35?float3(1.,.86,.62):(R4<.55?float3(.62,.80,.56):(R4<.78?float3(.98,.55,.47):float3(.55,.70,.92)));
                float3 Skin=Paper*(OnBack?1.05:.78);
                float High=At3.y+In.y;
                if (!OnLevel)
                {
                    // Striped paper above a wooden rail.
                    float Along=OnBack?At3.x:At3.z;
                    Skin*=1.-.16*step(.5,frac(Along/13.+.25))*Sharp;
                    if (High<In.y*.52) Skin=float3(.50,.27,.17)*(1.-.25*step(.86,frac(Along/9.))*Sharp);
                }
                else if (Slant.y<0.)
                {
                    // Floorboards, and a rug if somebody unrolled one.
                    Skin=float3(.62,.34,.19)*(1.-.22*step(.86,frac(At3.x/11.))*Sharp);
                    float2 Rug=float2((At3.x-(R2-.5)*In.x*.5)/(In.x*.62),(At3.z-Deep*.55)/(Deep*.36));
                    float Woven=max(abs(Rug.x),abs(Rug.y));
                    if (R1>.3 && Woven<1.) Skin=lerp(float3(.78,.16,.20),float3(1.,.78,.44),step(.80,Woven)*Sharp);
                }
                else Skin=float3(.95,.84,.66)*.7;
                if (OnBack && Shop>.5)
                {
                    // A shop has three shelves of parcels and bottles.
                    float2 Slot=float2(At3.x/17.,High/(In.y*.62)), Pick2=floor(Slot), Rest=frac(Slot);
                    float Good=frac(sin(dot(Pick2,float2(12.99,78.23))+Seed*37.)*4375.85), Tall=.35+.45*frac(Good*17.);
                    float3 Ware=Good<.3?float3(.90,.20,.24):(Good<.55?float3(.16,.62,.52):(Good<.75?float3(.36,.30,.70):float3(1.,.80,.40)));
                    Skin=lerp(Skin,Ware,step(.12,Good)*step(Rest.y,Tall)*step(abs(Rest.x-.5),.2+.2*frac(Good*7.))*Sharp);
                    Skin=lerp(Skin,float3(.34,.16,.12),step(.90,Rest.y));
                }
                else if (OnBack && R1>.4)
                {
                    // One hung picture: a small moon over a small sea.
                    float2 Hung=float2(At3.x-(R3-.5)*In.x*.8,At3.y-In.y*.42), Frame=float2(13.,10.)*min(1.,In.y/55.);
                    float2 Edge2=abs(Hung)/Frame;
                    if (max(Edge2.x,Edge2.y)<1.)
                    {
                        float3 Scene=Hung.y<-2.?float3(.10,.36,.42):(length(Hung-float2(4.,3.))<2.8?float3(1.,.95,.7):float3(.20,.22,.46));
                        Skin=lerp(Scene,float3(.80,.52,.20),step(.78,max(Edge2.x,Edge2.y)));
                    }
                }
                // One lamp hangs in the middle and leaves the corners soft.
                float3 Lit3=float3((R3-.5)*In.x*.8,In.y*.45,Deep*.5), Gap3=(At3-Lit3)/float3(max(In.x,30.),max(In.y,30.),Deep);
                float Pool=2.5/(1.+1.5*dot(Gap3,Gap3));
                float Corner=min(min(Walls.x-abs(At3.x),OnLevel?999.:Walls.y-abs(At3.y)),OnBack?999.:Deep-At3.z);
                Pool*=lerp(.72,1.,saturate(Corner/9.));
                float3 Tint3=On>.5?lerp(float3(1.,1.,1.),Base,.6):float3(.16,.24,.55);
                float3 Close=Skin*Tint3*Pool;
                // The shade itself, on its cord.
                float2 Shade=F+Slant*Lit3.z-Lit3.xy;
                float Dome=saturate((6.5-length(float2(Shade.x*.8,Shade.y))-max(0.,-Shade.y)*2.)/max(Px.x,Px.y)+.5);
                float Cord=saturate((.7-abs(Shade.x))/max(Px.x,.7)+.5)*step(0.,Shade.y)*step(.3,R2)*(1.-Shop);
                Dome*=step(.3,R2)*(1.-Shop);
                Close=lerp(Close,float3(.10,.05,.06),Cord*.7);
                Close=lerp(Close,On>.5?float3(1.9,1.45,.7):float3(.10,.13,.25),Dome);
                Room=lerp(Close,Room,Afar);
            }

            float Cloth=0., Fold=1.;
            if (R1<.44)
            {
                // Tied back at the sides.
                float Edge=lerp(.30,.82,smoothstep(.95,-.35,U.y))*In.x;
                Cloth=saturate((A.x-Edge)/Px.x+.5);
                Fold=1.+.28*sin(A.x*.62+U.y*2.)*saturate(2.-Px.x*.35);
            }
            else if (R1<.62) Cloth=saturate((F.y-In.y*(.75-1.05*R2))/Px.y+.5);
            else if (R1<.74)
            {
                Cloth=saturate((-.08*In.y-F.y)/Px.y+.5);
                Fold=1.+.24*sin(F.x*.8)*saturate(2.-Px.x*.35);
            }
            float3 Dye=R3<.3?float3(.80,.13,.17):(R3<.5?float3(.16,.50,.40):(R3<.82?float3(1.,.80,.52):float3(.50,.22,.55)));
            Room=lerp(Room,Dye*(Tone*.7+.16)*Fold*lerp(.55,1.,Low),Cloth*.94);

            // Somebody home: a cat, a plant, a small tree or a bobble hat.
            BRANCH
            if (R4<.27 && min(H.x,H.y)>20.)
            {
                float Size=min(In.x*.82,In.y*.66);
                float2 Sill=F+Slant*Deep*.28*(1.-Afar);
                float2 P=float2(Sill.x-(R2-.5)*In.x*.9,Sill.y+In.y)/Size;
                float Side=abs(P.x), D;
                if (R4<.10)
                {
                    D=min(length(float2(P.x*1.35,P.y-.36))-.46,length(P-float2(0.,1.))-.27);
                    D=min(D,max(max(abs(Side-.165)*1.7+P.y-1.42,1.02-P.y),-.1));
                    D=min(D,abs(length(P-float2(.50,.36))-.24)-.055+saturate(.35-P.x)*2.);
                }
                else if (R4<.15)
                {
                    float2 Leaf=P-float2(0.,.88);
                    D=max(max(Side-.19-P.y*.14,P.y-.42),-P.y);
                    D=min(D,length(Leaf)-.36-.13*sin(Leaf.x*13.+1.)*sin(Leaf.y*11.));
                }
                else if (R4<.23) D=max(Side-(1.55-P.y)*.40+.13*frac(P.y*2.2),.12-P.y)*.8;
                else D=min(min(length(P-float2(0.,1.12))-.30,length(P-float2(0.,1.52))-.12),length(float2(P.x*.8,P.y-.1))-.62);
                // Whoever it is stands on the floor of the room.
                D=max(D,-P.y);
                float Shape=saturate(-D*Size/max(Px.x,Px.y)+.5);
                Room=lerp(Room,Tone*.025+float3(.03,.01,.03),Shape*.97);
                if (R4>.15 && R4<.23)
                {
                    float2 Dot=frac(P*float2(4.,4.4)+float2(.5*floor(P.y*4.4),0.))-.5;
                    Room+=Shape*saturate((.22-length(Dot))*Size*.24/max(Px.x,Px.y)+.5)*float3(1.1,.72,.25);
                }
            }
            // A few people string bulbs along the top of the glass.
            if (On>.5 && R2>.74)
            {
                float Bead=frac(F.x/11.)-.5, Which=frac(floor(F.x/11.)*.381);
                float Hang=F.y-In.y+4.5+2.*abs(sin(F.x*.071));
                float Bulb=saturate((2.3-length(float2(Bead*11.,Hang)))/max(Px.x,Px.y)+.5)*saturate(3.4/max(Px.x,Px.y));
                Room=lerp(Room,Which<.34?float3(2.2,.25,.22):(Which<.67?float3(.3,1.7,.9):float3(2.2,1.3,.3)),Bulb);
            }
            float3 Trim=R3<.55?float3(.80,.66,.50):(R3<.8?float3(.13,.24,.21):float3(.33,.10,.12));
            Base=lerp(Room,Trim,Wood);
            float Burn=On*lerp(.20,.52,frac(Seed*5.7))*(R1>.93?.4:1.);
            // The last few centimetres of frame catch the light from inside.
            Lamp=lerp(Lamp*Burn+(1.-On)*.10,Lamp*(.02+.10*Low),Wood);
            Tilt*=Wood;
            Gold*=.4;
            Hearth=1.;
            Rough=lerp(.22,.7,Wood);
            Spec=lerp(.5,.16,Wood);
        }
        else Lamp*=.3;
    }
    else if (Id<9.5 || (Id>10.5 && Id<11.5))
    {
        // Brick, dressed stone and street setts are courses of pillows. Whole
        // numbers of them fit every face, so corners never show a sliver.
        float2 Unit=Id<8.5?float2(27.,11.5):(Id<9.5?float2(52.,31.):float2(25.,15.));
        float2 Count=max(1.,floor(H*2./Unit+.5));
        // Even courses on a building cube, so the bond runs on up the wall.
        if (abs(H.x-50.)+abs(H.y-50.)<.2) Count.y=max(2.,floor(Count.y*.5+.5)*2.);
        float2 C=(F/H*.5+.5)*Count;
        float Course=floor(C.y);
        C.x+=.5*(Course-2.*floor(Course*.5));
        float2 In=(frac(C)-.5)*2., Cell=H*2./Count;
        float2 Gap=(1.-abs(In))*.5*Cell;
        float Seen=saturate(1.7-max(Px.x*.12,Px.y*.24)), Soft=Id<9.5?1.6:2.6;
        float Joint=1.-saturate((Gap.x-.5)/max(Soft,Px.x))*saturate((Gap.y-.5)/max(Soft,Px.y));
        // Thinner than a pixel, a joint only tints it.
        Joint*=saturate(2.*Soft/max(Px.x,Px.y));
        float Hue=frac(sin(dot(float2(floor(C.x),Course)+floor(Seed*64.),float2(12.99,78.23)))*4375.85);
        float Vary=Id<8.5?.34:(Id<9.5?.13:.20);
        Base*=1.+Seen*Vary*(Hue-.5)+(Hue>.93?.22*Seen*Vary*2.:0.);
        if (Id<8.5) Base=lerp(Base,Base*float3(1.16,.92,.80),Seen*frac(Hue*7.));
        Base=lerp(Base,Id>9.5?Base*.7+float3(.10,.12,.18):Base*(Id<8.5?.50:.72)+.012,Joint*Seen*.85);
        Lean=In*In*In*(Id<8.5?.34:.26)*Seen;
        Rough=Id>9.5?.62:.85;
        // Snow blown against the foot of a wall and into the gutters.
        if (Wall) Base=lerp(Base,float3(.66,.75,.92),(H.y>110.?1.:0.)*.75*saturate((20.+34.*(Far.r-.35)+8.*(Near.r-.5)-F.y-H.y)/18.));
        else if (Id>9.5)
        {
            // Slush drifts softly over the setts and fills the joints first.
            float Slush=Far.r+(Near.r-.5)*.35+(Hue-.5)*.07*Seen+Joint*Seen*.10;
            Base=lerp(Base,float3(.58,.68,.90),.55*smoothstep(.50,.86,Slush));
        }
    }
    else if (Id<10.5)
    {
        if (Wall && min(H.x,H.y)>22.)
        {
            // Painted clapboard. Each board throws a line of shade on the next.
            float Count=max(1.,floor(H.y/8.5+.5)), Y=(F.y/H.y*.5+.5)*Count, Lap=frac(Y), Seen=saturate(1.8-Px.y*.2);
            Base*=lerp(1.,lerp(.94,1.07,frac(sin(floor(Y)*12.9)*437.5))*lerp(1.06,.52,smoothstep(.74,.97,Lap)),Seen);
            Lean.y=-(Lap-.5)*.5*Seen;
        }
        else
        {
            // Planks: long grain, two nails at each end and snow in the seams.
            bool Long=H.x>H.y;
            float2 L=Long?F:float2(F.y,F.x), E=Long?H:float2(H.y,H.x), D=Long?Px:float2(Px.y,Px.x);
            // One wide box is a whole deck.
            float Deck=max(1.,floor(E.y/24.+.5));
            if (abs(E.y-50.)<.1) Deck=4.;
            float Row=(L.y/E.y*.5+.5)*Deck;
            E.y/=Deck;
            L.y=(frac(Row)-.5)*2.*E.y;
            Seed=frac(Seed+.381*floor(Row));
            float3 Paint=Base;
            Base*=lerp(1.,.5+.5*saturate((E.y-abs(L.y))/max(1.6,D.y)),Deck>1.5?saturate(1.6-D.y*.12):0.);
            float2 Grid=L/float2(210.,26.)+Seed*float2(7.3,3.1);
            float Vein=Texture2DSampleLevel(Noise,NoiseSampler,Grid,0.).r-.5;
            float Ring=sin((L.y+Vein*26.)*1.25+Seed*40.)*saturate(1.6-D.y*.7);
            Base*=(1.+(Seed-.5)*.24)*(1.+Vein*.45+Ring*.055);
            Base=lerp(Base,Base*float3(1.10,.96,.90),R1);
            if (E.x>40.)
            {
                float2 Nail=float2(E.x-7.-abs(L.x),abs(abs(L.y)-E.y*.5));
                Base*=1.-.6*saturate((1.3-length(Nail))/max(D.x,D.y)+.5)*saturate(2.6/max(D.x,D.y));
            }
            // Stage floors are painted dark and stay swept.
            float Open=smoothstep(.03,.09,dot(Paint,float3(.3,.6,.1)));
            // Snow blows into the cracks of a pier, not of a floor she laid.
            if (N.z>.7 && abs(H.x-50.)+abs(H.y-50.)>.2) Base=lerp(Base,float3(.60,.69,.88),.60*Open*saturate((Far.r*3.+Near.r*4.-4.1-(E.y-abs(L.y))*.32)));
        }
        Rough=.72;
    }
    else if (Id>13.5)
    {
        BRANCH
        if (abs(Id-15.)>.5)
        {
            // Bulbs are round and carry no face, only a number of their own.
            // One in three breathes. A marquee runs its lights along the sign.
            float Clock=View.GameTime, Sway=.5+.5*sin(Clock*(1.1+R1*1.6)+Seed*39.);
            float Run=frac(W.y/123.-Clock*.8);
            float On=Id<14.5?lerp(.8,Sway,step(.66,R2)):smoothstep(0.,.14,Run)*smoothstep(.46,.32,Run);
            Lamp*=lerp(.14,1.25,On);
            Base*=lerp(.4,1.,On);
        }
        else if (N.z>.7)
        {
            // The harbour at night. The street camera always looks along a
            // diagonal, so Away is the nearest one and Across runs along the
            // picture. The waves use them, because both hold still.
            float2 Ahead=float2(View.ViewForward.x<0.?-1.:1.,View.ViewForward.y<0.?-1.:1.);
            float Across=(W.y*Ahead.x-W.x*Ahead.y)*.7071, Away=dot(W.xy,Ahead)*.7071, Clock=View.GameTime, Dot=max(Px.x,Px.y);
            float2 Flow=float2(Across,Away);
            // Two trains of waves cross at a slant, so no grid shows in them.
            float Blur=log2(max(Dot,.1)*256.);
            float2 Bow=Texture2DSampleLevel(Noise,NoiseSampler,Flow/2600.+Clock*float2(.003,-.004),max(0.,Blur-11.3)).rb-.5;
            float2 First=float2(Across,Away+Across*.22)/float2(820.,300.), Second=float2(Across,Away-Across*.31)/float2(570.,190.);
            float Swell=Texture2DSampleLevel(Noise,NoiseSampler,First+Bow*.22+Clock*float2(.005,-.013),max(0.,Blur-8.7)).r;
            float Chop=Texture2DSampleLevel(Noise,NoiseSampler,Second-Bow.yx*.2-Clock*float2(.008,.016),max(0.,Blur-8.)).r;
            float Wave=Swell*.5+Chop*.5-.5+Bow.x*.25, Clear=saturate(1.6-Dot*.035);
            Base=lerp(float3(.006,.026,.100),float3(.018,.098,.235),saturate(.5+Wave*2.4));

            // Reflections come straight at the eye, wherever it is: along the
            // diagonal in the street, fanned out in the opening film and up
            // the picture over the lot. Beam is the distance to the moon's road.
            float2 Eye=-V.xy/max(length(V.xy),.001), Way=float2(Eye.x<0.?-1.:1.,Eye.y<0.?-1.:1.)*max(abs(Eye),.001);
            float Beam=(W.y+1591.*Ahead.x)*Eye.x-(W.x-1591.*Ahead.y)*Eye.y;

            // Quays as south, west, north and east edges in centimetres. The
            // light of a street lies on the water between it and the viewer.
            static const float4 Quay[7]={float4(-2100.,-3500.,7200.,3500.),float4(-7100.,-7800.,-3500.,-1400.),float4(-7100.,0.,-3500.,7800.),float4(-7100.,7800.,600.,15500.),float4(-2100.,4900.,3600.,7800.),float4(7800.,1200.,9000.,4500.),float4(-1800.,-5300.,-700.,-4300.)};
            float Reach=9999., Shore=9999.;
            [unroll] for (int I=0; I<7; ++I)
            {
                float2 Low=Quay[I].xy-W.xy, High=W.xy-Quay[I].zw;
                float2 Out=max(max(Low,High),0.);
                Shore=min(Shore,length(Out));
                float2 Near1=Low/Way, Near2=-High/Way;
                float Enter=max(min(Near1.x,Near2.x),min(Near1.y,Near2.y)), Leave=min(max(Near1.x,Near2.x),max(Near1.y,Near2.y));
                if (Leave>Enter && Enter>0.) Reach=min(Reach,Enter);
            }
            // Tall wobbling columns, each one a lamp or a sign up the street.
            float Column=(Beam-2250.+Wave*95.)/74., Which=floor(Column);
            float Hue=frac(sin(Which*12.9898)*4375.85), Long=frac(Hue*57.3);
            float Band=smoothstep(.5,.12,abs(frac(Column)-.5));
            float Fall=exp(-Reach/lerp(240.,900.,Long*Long))*step(.38,frac(Hue*91.7));
            float3 Lights=(Hue<.55?float3(1.,.48,.13):(Hue<.78?float3(1.,.16,.42):float3(.12,.76,.62)));
            float3 Glint=Lights*Fall*Band*lerp(.55,saturate(.62+Wave*4.),Clear);
            // The moon's road, broken by the chop.
            // Squared by hand: Metal has no power of a negative number.
            float Off=Beam/430., Road=exp(-Off*Off);
            float Fleck=smoothstep(.10,.17,Wave-.16*(1.-Road));
            Glint+=float3(.62,.76,1.)*(Road*.10+saturate(Road*2.)*lerp(.12,Fleck,Clear)*.85);
            // Crests catch a little sky everywhere else.
            Glint+=float3(.04,.15,.27)*smoothstep(.12,.24,Wave)*Clear;
            float Shown=saturate(max(Glint.r,max(Glint.g,Glint.b)));
            Base=lerp(Base,Glint/max(Shown,.001),Shown);
            Lamp=Shown*1.25;
            Gold=0.;
            Hearth=1.;
            // Thin ice clings to the quay and one slow ripple laps at it.
            float Lip=Shore-15.-46.*saturate(Far.r*1.8-.55)-16.*Swell;
            float Ice=saturate(.5-Lip/max(Dot,3.));
            Ice=max(Ice,.35*saturate(1.-abs(Lip-24.-9.*sin(Clock*.5+Far.r*30.))/max(3.,Dot))*saturate(1.5-Dot*.2));
            Base=lerp(Base,float3(.34,.52,.74),Ice);
            Lamp*=1.-Ice;
            Lean=float2(Swell-.5,Chop-.5)*.55*Clear;
            Rough=.3;
            Spec=.4;
        }
    }
    else if (Id>12.5)
    {
        // A putting green, brushed in wide stripes.
        float Lane=abs(frac(F.x/240.)-.5)*4.-1.;
        Base*=1.+.20*saturate(Lane*240./max(Px.x,1.)*.25+.5)+Grain.y*.55*Fine+(Near.r-.5)*.25;
        Lean=float2(Grain.x,Grain.y)*.8*Fine;
        Rough=.95;
    }
    else if (N.z>.7)
    {
        // Settled snow and sand roll gently and hold a little crust.
        float3 Dune=Texture2DSampleLevel(Noise,NoiseSampler,float2(W.x,W.y)/820.,0.).rgb;
        Lean=(float2(Dune.r,Far.r)-.5)*.52+(float2(Near.r,Near.g)-.5)*.24*Fine;
        Base*=lerp(.93,1.05,Dune.r);
    }
    Tilt+=Turn?float2(Lean.y*sign(T.z),Lean.x):(Wall?float2(Lean.x,Lean.y*sign(B.z)):Lean);
"""
