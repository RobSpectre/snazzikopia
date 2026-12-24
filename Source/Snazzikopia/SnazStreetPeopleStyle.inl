// A small cast of bundled-up New Yorkers. Local centimetres, +X forward.
// Each section below is built once when its walker first comes into view.
namespace SnazStreetPeople
{
    struct FLivery
    {
        uint32 Coat, Hem, Knit, Stripe, Hair;
    };

    constexpr FLivery Wardrobe[] =
    {
        {0xBD354A,0x792F46,0xF4C353,0xFFE8AE,0x38202B}, // bobble hat and takeaway
        {0x246A78,0x16374E,0xEE824E,0xF8C86A,0x482723}, // courier
        {0x8460A0,0x54385F,0xE995A5,0xFFDFB8,0x532D25}, // earmuffs and gift bag
        {0xBC743F,0x75402D,0x146758,0x7BDBC2,0xD8CEC6}, // reader with glasses
        {0x4768B6,0x223661,0xD95664,0xFFE6CC,0x241A26}, // headphones and backpack
        {0xDB932C,0x9F5032,0x527294,0xF2E5CB,0x68392A}, // trapper hat
        {0x225842,0x173643,0xE46143,0xF5B055,0x2C1E28}, // curls, crossbody and specs
        {0xB64D7B,0x632D57,0x5DBFBA,0xFFEDCE,0x992F1C}  // braid and beret
    };

    struct FTailor
    {
        const int Style;
        const FLivery Cloth;
        const uint32 Skin;
        static constexpr uint32 Ink=0x211D30, Boot=0x3F303A, Ivory=0xFFF1D5, Brass=0xEBB656;
        static constexpr uint8 Round=1, Soft=3;
        TArray<FSnazPart> Parts;

        FTailor(int InStyle, int Index) : Style(InStyle), Cloth(Wardrobe[InStyle]),
            Skin(Complexion(InStyle,Index)) { Parts.Reserve(48); }

        static uint32 Complexion(int Look, int Index)
        {
            constexpr uint32 Faces[]={0xAD6041,0xF2AB79,0x754333,0xF3BF95,0xCB8153,0x935038};
            return Faces[(Look+Index/4)%6];
        }

        void Add(uint32 RGB,double X,double Y,double Z,double L,double W,double H,
                 uint8 Form=0,double Roll=0.)
        {
            auto& Part=Parts.Emplace_GetRef(FVector(X,Y,Z),FVector(L,W,H),
                FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
            Part.Shape=Form;
            if (Roll!=0.) Part.Rotation=FQuat(FVector::ForwardVector,Roll);
        }

        void Coat()
        {
            Parts.Reset();
            const auto& C=Cloth;
            const bool Puffer=Style==0 || Style==4 || Style==5;
            const bool Long=Style==2 || Style==3 || Style==7;
            Add(C.Hem,0,0,58,34,44,22,Soft);
            if (Puffer)
            {
                for(int I=0;I<4;++I) Add(C.Coat,0,0,58+I*14,38,48,17,Soft);
                Add(C.Hem,19.1,0,80,1.6,2.2,56);
                Add(Brass,20.1,0,95,2,3,6);
            }
            else
            {
                Add(C.Coat,0,0,81,35,46,58,Soft);
                if (Long)
                {
                    Add(C.Hem,0,0,46,39,50,15,Soft);
                    Add(C.Coat,0,0,56,38,49,24,Soft);
                }
                for(int Side : {-1,1})
                {
                    Add(C.Hem,17,Side*8,97,3,9,21,0,Side*-.48);
                    for(int Row=0;Row<3;++Row) Add(Brass,18,Side*5,65+Row*10,3,3.5,3.5,Round);
                }
            }
            if (Style==1 || Style==4)
            {
                Add(Ink,-22,0,77,18,38,44,Soft);
                Add(C.Hem,-31,0,72,8,33,21,Soft);
                Add(C.Stripe,-35,0,78,2,29,3);
                for(int S : {-1,1}) Add(Ink,15,S*17,95,6,6,25,Soft);
            }
            if (Style==3 || Style==6)
            {
                Add(Boot,19,0,79,3,6,62,0,-.59);
                Add(Boot,21,14,59,12,27,23,Soft);
                Add(0x95604B,27,14,63,2,26,12);
                Add(Brass,29,14,58,2,5,5);
            }
            // Ribbed wool collar, tucked end at the shoulder. Keep the face clear.
            Add(C.Knit,0,0,108,43,51,14,Soft);
            Add(C.Stripe,0,0,112,44,52,3,Soft);
            Add(C.Knit,20,-9,99,7,13,28,Soft,-.18);
            Add(C.Stripe,21,-11,90,7,13,4,0,-.18);
        }

        void Head()
        {
            Parts.Reset();
            const auto& C=Cloth;
            Add(Skin,1,0,20,43,47,43,Soft);
            Add(C.Hair,-12,0,24,25,51,43,Soft);
            Add(C.Hair,0,0,38,47,53,23,Soft);
            for(int S : {-1,1})
            {
                Add(Skin,1,23*S,18,11,9,13,Round);
                Add(C.Hair,-1,22*S,29,19,9,18,Soft);
                // Glossy eyes and a short arch above them.
                Add(Ink,21.5,10*S,20,5,6,8,Round);
                Add(Ivory,23.6,10*S-1,22,1.5,2,2,Round);
                Add(C.Hair,22,10*S,27,2,9,2,0,-S*.11);
                if (Style==3 || Style==6)
                {
                    for(int Edge : {-1,1})
                    {
                        Add(Ink,24,10*S,20+Edge*6,2,17,1.7);
                        Add(Ink,24,10*S+Edge*8,20,2,1.6,12);
                    }
                    Add(Ink,13,21*S,21,22,2,2);
                }
            }
            if (Style==3 || Style==6) Add(Ink,24,0,21,2,5,2);
            Add(Skin,23,0,15,5,5,5,Round);
            Add(0x7A3B38,22.5,0,10,2,7,2,Round);

            if (Style==0 || Style==1)
            {
                Add(C.Knit,0,0,41,52,57,28,Soft);
                Add(C.Stripe,0,0,34,54,58,8,Soft);
                if (Style==0)
                {
                    Add(C.Coat,0,0,39,53,58,3,Soft);
                    Add(Ivory,-3,0,57,14,14,14,Round);
                }
                else Add(C.Hem,24,0,33,21,41,4,Soft);
            }
            if (Style==2 || Style==4)
            {
                // Headphones or fluffy earmuffs and a high knot.
                Add(C.Knit,-1,0,29,9,57,46,Soft);
                for(int S : {-1,1})
                {
                    Add(C.Knit,0,26*S,18,20,11,21,Round);
                    Add(C.Stripe,0,31*S,18,12,4,13,Round);
                }
                if (Style==2) Add(C.Hair,-18,0,46,22,24,24,Round);
            }
            if (Style==3 || Style==7)
            {
                Add(C.Knit,-2,-3,43,54,62,17,Round,.14);
                Add(C.Knit,-2,-4,52,7,7,6,Round);
                if (Style==3) Add(C.Hem,21,0,35,22,44,4,Soft);
                else
                {
                    for (int J=0;J<4;++J)
                        Add(C.Hair,-23,10+3*(J%2),12-J*10,16,14,16,Round);
                    Add(C.Stripe,-23,11,-20,16,15,5,Soft);
                }
            }
            if (Style==5)
            {
                Add(C.Knit,-2,0,39,53,55,30,Soft);
                Add(Ivory,23,0,40,11,47,14,Soft);
                for(int S : {-1,1}) Add(C.Knit,-1,S*25,18,29,11,30,Soft);
            }
            if (Style==6)
            {
                for(int J=0;J<9;++J)
                {
                    const double A=J*2.*UE_DOUBLE_PI/9.;
                    Add(C.Hair,17*FMath::Cos(A),21*FMath::Sin(A),40+(J%2)*3,21,21,23,Round);
                }
            }
        }

        void Arm(int S)
        {
            Parts.Reset();
            const auto& C=Cloth;
            Add(C.Coat,0,0,-14,17,16,38,Soft);
            Add(C.Hem,0,0,-31,17,16,7,Soft);
            Add(C.Stripe,0,0,-29,17.5,16.5,3);
            Add(C.Knit,2,0,-39,15,14,16,Round);
            if (S<0 && (Style==2 || Style==7))
            {
                // Two paper handles go through the mitten.
                for(int J : {-1,1}) Add(Brass,2+J*6,-5,-48,2,2,18);
                Add(Brass,2,-5,-40,14,2,2);
                Add(C.Stripe,2,-5,-66,27,13,25);
                Add(C.Knit,2,-5,-54,28,14,4);
                Add(C.Coat,2,-12,-66,4,1.5,25);
            }
            if (S>0 && (Style==0 || Style==3))
            {
                Add(Ivory,12,0,-35,12,12,21,Soft);
                Add(C.Hem,12,0,-36,13,13,9,Soft);
                Add(Ink,12,0,-24,15,15,4,Soft);
            }
        }

        void Leg()
        {
            Parts.Reset();
            Add(Ink,0,0,-19,17,18,42,Soft);
            Add(Boot,0,0,-36,19,19,17,Soft);
            Add(Cloth.Hem,0,0,-30,20,20,6);
            Add(Boot,4,0,-43,28,20,11,Soft);
            Add(Ink,4,0,-48,28,20,4);
        }
    };
}
