#include "Evening.h"
#include "Woodwork.h"
#include "VillageSound.h"
#include "ValleyAir.h"
#include "MedievalExterior.h"
#include "Components/PointLightComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace VillageStreet
{
// Local coordinates on the level ground at the pottery turn.
const V Green(-14000,0,-560);
const V X(1,0,0),Y(0,1,0),Z(0,0,1);
const Color Iron=Surface(Dye(0x352e2a),.8f);
const Color Dark=Surface(Dye(0x251d18),.8f);
const Color Ashlar=Surface(Dye(0xb3a288),.5f);
const Color Brass=Surface(Dye(0xca964c),.8f);
const Color Hemp=Surface(Dye(0xc3975c),.8f);
const Color Worn=Surface(Dye(0x827567),.8f);
const V Curb(120,-74,0);
constexpr double DrumHeight=159, CoilRadius=Farm::Windlass::Radius, BailHeight=50;
const FName Drips[]={TEXT("WellDropA"),TEXT("WellDropB"),TEXT("WellDropC"),TEXT("WellDropD")};
const FName Chimneys[]={TEXT("BreadSmoke"),TEXT("LinenSmoke")};

// Use the engine's cooked translucent pass-through with our own soft mask.
// All four edges go to zero, even where the noise curls across the plume.
UMaterialInstanceDynamic* Woodsmoke(AActor* Owner)
{
    auto* Pass=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent"),
        nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Pass||Pass->GetBlendMode()!=BLEND_Translucent)return nullptr;
    constexpr int Size=128;
    TArray64<uint8> Pixels;
    Pixels.Reserve(Size*Size*4);
    for(int J=0;J<Size;++J)for(int I=0;I<Size;++I){
        double U=2.*I/(Size-1)-1.,T=double(J)/(Size-1);
        FVector2D UV(U*1.7+3,T*5.);
        double Curl=FMath::PerlinNoise2D(UV)+.4*FMath::PerlinNoise2D(UV*3.2);
        double Distance=FMath::Abs(U+.39*Curl);
        double Density=(1.-Ease(.04,.88,Distance))*(1.-Ease(.16,.95,FMath::Abs(U)));
        Density*=Ease(0,.042,T)*(1.-Ease(.06,.985,T))*FMath::Clamp(.27+.23*Curl,0.,.43);
        Pixels.Add(255);Pixels.Add(255);Pixels.Add(255);Pixels.Add(FMath::RoundToInt(255*Density));
    }
    auto* Mask=UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8,NAME_None,Pixels);
    if(!Mask)return nullptr;
    Mask->UpdateResource();
    auto* Smoke=UMaterialInstanceDynamic::Create(Pass,Owner);
    Smoke->SetTextureParameterValue(TEXT("SlateUI"),Mask);
    Smoke->SetScalarParameterValue(TEXT("OpacityFromTexture"),1);
    Smoke->SetVectorParameterValue(TEXT("BackColor"),Color::Transparent);
    return Smoke;
}

// Keep the foot pinned to the flue. The bend and the wider curls travel
// upwards at different speeds as the breeze carries them over the roofs.
void Plume(UProceduralMeshComponent* Mesh,V Viewer,double Time,double Phase,const Storm::Motion& History)
{
    constexpr int Steps=22;
    const auto Air=History.At(Time);
    const double CurlTime=Time+Phase;
    V N=(Viewer-Mesh->GetRelativeLocation()).GetSafeNormal2D();
    V Across=Z^N;
    TArray<V> Points;
    Points.Reserve(2*(Steps+1));
    for(int I=0;I<=Steps;++I){
        double T=I/double(Steps);
        // Young smoke rises nearly straight. Older smoke remembers the
        // last few seconds of wind even after the cloth falls still.
        const double Distance=Air.Travel-History.At(Time-6.4*T).Travel;
        double Wave=FMath::Sin(11*T-1.6*CurlTime),Eddy=FMath::Cos(23*T-2.3*CurlTime);
        V Drift=V(1,.32,0)*(Distance*T)+V(-.32,1,0)*(T*(24*Wave+9*Eddy));
        V Mid=Z*(228*T-4)+Drift;
        V Half=Across*(16+T*(68+14*Eddy+16*Wave));
        Points.Add(Mid-Half);Points.Add(Mid+Half);
    }
    if(Mesh->GetNumSections()){
        Mesh->UpdateMeshSection(0,Points,{}, {}, {}, {});
        return;
    }
    TArray<FVector2D> UV;
    TArray<int32> Indices;
    for(int I=0;I<=Steps;++I){
        UV.Emplace(0,I/double(Steps));UV.Emplace(1,I/double(Steps));
        int K=I*2;
        if(I)Indices.Append({K-2,K,K-1,K-1,K,K+1});
    }
    Mesh->CreateMeshSection(0,Points,Indices,{},UV,{}, {},false);
}

void Windlass(Clay& M)
{
    M.Joinery=true;
    M.Rod(-X*113,X*113,10,10,Dye(0x774829),20);
    for(double S:{-1.,1.}){
        V End=X*S;
        // Bright lips where the collars rub, and a single oak key that
        // turns with the shaft. Leave the bearings and rope lead clear.
        M.Rod(End*65,End*69,11,11.2,Dye(0xb47e48),20);
        for(double D:{69.,79.,104.})
            M.Rod(End*D,End*(D+3),11.2,11.2,Iron,20);
        M.Rod(End*72,End*73,11.2,10.4,Worn,20);
        EasedBoard(M,End*60+Y*10.1,End*6,Z*2.4,3.4,Dye(0xc49056));
        MedievalExterior::Peg(M,End*60+Y*11.8,Y,1.6);
        for(int I=0;I<8;++I){
            V Out=FRotator(0,0,45*I).RotateVector(Z);
            M.Egg(End*70.5+Out*11,V(1),Worn,6,4);
            M.Rod(End*(S<0?33:6)+Out*9.9,End*(46+I*2)+Out*9.9,.12,.35,Dark,5);
        }
    }
    // Hemp in the worn centre channel. A darker strand follows the twist.
    for(int I=0;I<10;++I){
        V A=-X*(I*3.3);
        for(int K=0;K<18;++K){
            auto Loop=[&](int J){
                return A+FRotator(0,0,20*J).RotateVector(Y)*CoilRadius;
            };
            M.Rod(Loop(K),Loop(K+1),1.7,1.7,(K+I)%4?Hemp:Surface(Dye(0xa37846),.8f),7);
        }
    }
    V Hub=X*113,Pin=Hub-Z*37;
    M.Rod(Hub-X*5,Hub+X*5,9,8,Iron,12);
    M.Rod(Hub+X*5,Hub+X*7,4.5,4,Brass,6);
    M.Rod(Hub,Pin,4.5,3,Iron);
    M.Rod(Hub+X*4-Z*6,Pin+X*2.8+Z*4,.6,.4,Worn);
    M.Rod(Pin-X*4,Pin+X*6,5.3,5,Iron,12);
    // Turned grip, rubbed pale between the two shoulders.
    M.Rod(Pin+X*6,Pin+X*8,4.1,4,Brass,14);
    M.Rod(Pin+X*8,Pin+X*11,4,3.65,Dye(0x96532b),14);
    M.Rod(Pin+X*11,Pin+X*20,3.65,3.78,Dye(0xd29c5e),14);
    M.Rod(Pin+X*20,Pin+X*23,3.78,4.2,Dye(0x995b30),14);
    M.Rod(Pin+X*23,Pin+X*26,4.6,4,Brass,14);
    M.Rod(Pin+X*26,Pin+X*27,2,1.8,Iron,6);
}

void Bucket(Clay& M)
{
    M.Joinery=true;
    auto Side=[](int I){return FRotator(0,20*I,0).Vector();};
    for(int I=0;I<18;++I){
        V U=Side(I),W=Side(I+1);
        V A=U*16,B=W*16,C=W*21+Z*29,D=U*21+Z*29;
        Color Oak=Lumber(Dye(0xa06236,.77+.1*((I*3)%5)),Z);
        M.Quad(A,B,C,D,Oak);
        M.Quad(D,C,C-W*2,D-U*2,Lumber(Dye(0xd59858),Z));
        M.Quad(D-U*2,C-W*2,B-W*2,A-U*2,Dark);
        M.Rod(A,D,.22,.19,Dark,5);
        for(double H:{4.,22.}){
            const double R=16.8+5*H/29;
            V Bottom=Z*H,Top=Z*(H+3.3);
            M.Quad(Bottom+U*R,Bottom+W*R,Top+W*(R+.6),Top+U*(R+.6),Iron);
            M.Quad(Top+U*(R+.6),Top+W*(R+.6),Top+W*(R-.3),Top+U*(R-.3),Worn);
            if(I%2)M.Egg(Bottom+Z*1.6+(U+W)*((R+.35)*.5),V(.83),Brass,7,4);
        }
    }
    M.Rod(-Z*.1,Z*.2,16,16,Dark,18);
    V Across=FRotator(0,110,0).Vector();
    for(double S:{-1.,1.}){
        V Lug=Z*24+Across*(21*S);
        M.Rod(Lug-Across*S*2,Lug+Across*S*2,3,2.6,Iron,12);
        M.Egg(Lug+Across*S*2,V(1.5),Brass);
    }
    auto Arc=[&](int J){
        double T=J*UE_PI/16;
        return Across*(22*FMath::Cos(T))+Z*(24+26*FMath::Sin(T));
    };
    for(int J=0;J<16;++J)M.Rod(Arc(J),Arc(J+1),1.1,1.1,Iron);
    M.Egg(Z*BailHeight,{3.5,3,3.1},Hemp);
    M.Rod(Z*26,Z*27,18.8,18.75,Surface(Dye(0x5197a0),.8f),36);
    for(int I:{0,1,3,7,8,9,14,16})
        M.Egg(Side(I)*15+Z*27,{.66,3,.15},Surface(Dye(0xb6ece4),.8f),8,4,FRotator(0,I*20,0));

    // A little painted wooden duck floats up with the water.
    V Body(8,2,28.3),Head=Body+Y*3.4+Z*4;
    Color Yellow=Surface(Dye(0xf0b634),.8f);
    M.Egg(Body,{3.7,5.7,3.1},Yellow,14,8);
    M.Egg(Head,V(2.8),Yellow,14,8);
    M.Egg(Head+Y*2.8-Z*.5,{1.65,2,.66},Surface(Dye(0xe47224),.8f));
    for(double S:{-1.,1.}){
        M.Egg(Head+X*(2.46*S)+Y*1.1+Z*.55,V(.52),Dark);
        M.Egg(Body+X*(3.25*S)-Y*.6,{.75,3.8,1.9},Surface(Dye(0xffdc86),.8f));
    }
}

struct Street
{
    Valley& Map;
    // Local wear and planting should never reshuffle the stalls or paving.
    FRandomStream G,Detail;
    Clay Craft,Light;
    explicit Street(Valley& Landscape):Map(Landscape),G(Map.Seed+753),Detail(Map.Seed+757){Craft.Joinery=true;}

    void Block(V P,double Width,double Depth)
    {
        Map.Block(XY(Green+P),Width,Depth);
    }

    void Beam(V A,V B,double W=17)
    {
        Hew(Craft,G,A,B,W,W,Dye(0x64432f,G.FRandRange(.74,1.11)));
    }

    void Roof(V Peak,V Along,V Across,double Length,double Run,double Rise,Color Slate,uint32 Trim=0)
    {
        int Tiles=FMath::CeilToInt(Length/12.),Rows=FMath::CeilToInt(Run/22.);
        V A=Peak-Along*Length,B=Peak+Along*Length;
        for(double S:{-1.,1.}){
            V Slope=Across*(Run*S)-Z*Rise;
            Craft.Quad(A,B,B+Slope,A+Slope,Lumber(Dye(0x513526),Along));
            int First=Craft.Colors.Num();
            Tiling(Craft,G,A+Along*6+Z*5+Slope*(.46/Rows),Along,Slope/Rows,Tiles,Rows,2*Length/Tiles);
            for(int I=First;I<Craft.Colors.Num();++I){
                Color& Tile=Craft.Colors[I];
                Tile.R*=Slate.R;Tile.G*=Slate.G;Tile.B*=Slate.B;
            }
            Beam(A,A+Slope,22);
            Beam(B,B+Slope,22);
            Beam(A+Slope-Z*6,B+Slope-Z*6,19);
            for(double At=52;At<2*Length;At+=78){
                V Tail=A+Along*At+Slope-Z*9;
                Beam(Tail-Slope*.23,Tail+Slope*.03,12);
                if(!Trim)continue;
                // Cut back the underside of projecting rafter tails and pick
                // out their end grain with a little of the shutter paint.
                V Fall=Slope.GetSafeNormal(),Cross=Across*S;
                V Tip=Tail+Fall*Detail.FRandRange(22,31);
                EasedBoard(Craft,Tip-Fall*19,Fall*19,Along*6.6,13,Dye(0x815137,Detail.FRandRange(.8,1.13)));
                EasedBoard(Craft,Tip-Fall*2,Fall*2,Along*7,14,Dye(Trim,1.17));
                Craft.Rod(Tip-Fall,Tip+Fall,2.1,1.8,Hemp,6);
                if(int(At/78)%2==0){
                    V Seat=Tail-Cross*53+Z*17;
                    Hew(Craft,Detail,Seat-Z*11,Tail-Cross*3-Z*5,10,11,Dye(0x684731));
                }
            }
            if(Trim)EasedBoard(Craft,(A+B)*.5+Slope+Across*(10*S)-Z*4,Along*Length,Z*3.2,3,Dye(Trim,1.16));
        }
        Beam(A+Z*8,B+Z*8,24);
    }

    void Casement(V P,V U,V Out,uint32 Paint,uint32 Glass=0xffbd6d,bool BesideSketch=false)
    {
        Craft.Box(P+Out*4,U.GetAbs()*97+Out.GetAbs()*10+Z*105,Dark);
        V Centre=P+Out*10;
        for(int I=-2;I<2;++I)for(int J=-2;J<2;++J){
            V A=Centre+U*(22*I)+Z*(24*J),B=A+U*22;
            Light.Quad(A,B,B+Z*24,A+Z*24,Dye(J>0?0xf89e46:Glass,G.FRandRange(.65,1.13)));
        }
        for(double S:{-1.,1.}){
            V Edge=Centre+Z*(52*S);
            Beam(Edge-U*57,Edge+U*57,12);
            V Side=Centre+U*(45*S);
            Beam(Side-Z*52,Side+Z*52,9);
            if(!Paint)continue;
            bool Open=BesideSketch&&S>0;
            for(int I=0;I<4;++I){
                Color Stain=Dye(Paint,G.FRandRange(.76,1.17));
                if(!Open)EasedBoard(Craft,Side+U*S*(10+10*I),Z*47,U*4.9,6,Stain);
            }
            if(Open)continue;
            for(double H:{-28.,28.}){
                V Strap=Side+Out*4+Z*H;
                Craft.Rod(Strap,Strap+U*S*43,2.1,2.1,Iron,6);
                for(double At:{11.,36.})
                    Craft.Rod(Strap+U*S*At,Strap+U*S*At+Out*3,1.6,1.25,Brass,6);
            }
            V Mark=Side+U*S*25+Out*3.3;
            for(double T:{-1.,1.})
                Craft.Quad(Mark+Z*(14*T),Mark+U*8,Mark+Z*(4*T),Mark-U*8,Hemp);
        }
        Beam(Centre-Z*50,Centre+Z*50,7);
        for(int I=-1;I<=1;++I){
            V Bar=Centre+Z*(24*I)+Out*2;
            Craft.Rod(Bar-U*44,Bar+U*44,1.2,1.2,Iron,6);
            if(I)Craft.Rod(Centre+U*(22*I)-Z*48,Centre+U*(22*I)+Z*48,1.2,1.2,Iron,6);
        }
    }

    // Inset faces leave a thin chipped arris, with a dark return on the
    // underside. Keep the dressed door stones inside the old reveal.
    void DressedStone(V A,V B,V C,V D,V Out,Color Tint)
    {
        V Mid=(A+B+C+D)*.25;
        V Rim[]={A,B,C,D},Face[4];
        for(int I=0;I<4;++I)
            Face[I]=FMath::Lerp(Rim[I],Mid,Detail.FRandRange(.045,.17));
        Craft.Quad(Face[0],Face[1],Face[2],Face[3],Tint);
        for(int I=0;I<4;++I){
            int J=(I+1)%4;
            V L=Rim[I]-Out*1.2,R=Rim[J]-Out*1.2;
            Craft.Quad(L,R,Face[J],Face[I],Surface(Tint*1.08f,.5f));
            Craft.Quad(L,L-Out*30,R-Out*30,R,Surface(Tint*.68f,.5f));
        }
    }

    void Threshold(V Foot,V Out)
    {
        // Splayed keystone and voussoirs around the round-headed oak door.
        V Spring=Foot+Z*165;
        Craft.Box(Foot+Z*84+Out*9,{112,20,168},Dark);
        Craft.Rod(Spring,Spring+Out*19,56,56,Dark,32);
        for(int I=-4;I<4;++I){
            double Offset=(I+.5)*13;
            double H=159+FMath::Sqrt(Sq(53)-Sq(Offset));
            EasedBoard(Craft,Foot+X*Offset+Out*21+Z*(5+H*.5),Z*(H*.5),X*6.45,6,
                       Dye(0x956039,G.FRandRange(.71,1.13)));
        }
        for(double S:{-1.,1.})for(int J=0;J<6;++J){
            V Base=Foot+X*(S*65)+Z*(.3+J*27.5)+Out*Detail.FRandRange(30.1,31.7);
            V L=Base-X*12.5,R=Base+X*12.5;
            DressedStone(L,R,R+Z*26.9,L+Z*26.9,Out,Surface(Ashlar*Detail.FRandRange(.78,1.09),.5f));
        }
        for(int I=0;I<13;++I){
            double A=(I+.013)*UE_PI/13,B=(I+.987)*UE_PI/13;
            V L(FMath::Cos(A),0,FMath::Sin(A)),R(FMath::Cos(B),0,FMath::Sin(B));
            V FaceAt=Spring+Out*(I==6?33:31);
            double Radius=I==6?84:78;
            Color Face=Surface(Dye(I==6?0xd8c09a:0xbbab94,G.FRandRange(.78,1.07)),.5f);
            DressedStone(FaceAt+L*51,FaceAt+L*Radius,FaceAt+R*Radius,FaceAt+R*51,Out,Face);
            // The oak rebate closes the stepped ends of the vertical planks.
            V Seat=Spring+Out*24.5;
            Craft.Quad(Seat+L*46,Seat+L*54,Seat+R*54,Seat+R*46,Lumber(Dye(0x754527),R-L));
        }
        V Key=Spring+Z*67+Out*33.3;
        Craft.Quad(Key-X*5,Key-Z*10,Key+X*5,Key+Z*10,Surface(Dye(0x866a50),.5f));
        Craft.Rod(Key,Key+Out*1.3,3,2.3,Brass,6);
        for(double H:{46.,154.}){
            V Bar=Foot-X*24+Out*25+Z*H;
            Craft.Box(Bar,{58,3,6},Iron);
            Craft.Box(Bar+X*28,{8,4,8},Iron,FRotator(45,0,0));
            for(int I=-2;I<=2;++I)Craft.Egg(Bar+X*(10*I)+Out*2,V(1.5),Iron,6,4);
        }
        V Knob=Foot+X*37+Z*101+Out*25;
        Craft.Box(Knob,{11,3,23},Iron);
        Craft.Rod(Knob,Knob+Out*7,2,2,Iron);
        Craft.Egg(Knob+Out*8,V(4),Brass);
        Craft.Box(Foot+Out*34,{170,73,12},Ashlar);
        Block(Foot+Out*22,148,30);

        V Hook=Foot-X*105+Z*218,Lamp=Hook+Out*41-Z*32;
        Craft.Rod(Hook,Hook+Out*41,2,2,Iron);
        Craft.Rod(Hook+Out*41,Lamp+Z*18,1.8,1.8,Iron);
        Lantern(Lamp);
        Block(Lamp-Out*8,28,38);
    }

    void Lantern(V Lamp)
    {
        Craft.Rod(Lamp+Z*12,Lamp+Z*21,16,4,Iron,4);
        Light.Rod(Lamp-Z*13,Lamp+Z*12,10,13,Dye(0xffb84d,2.2),4);
        Craft.Rod(Lamp-Z*17,Lamp-Z*13,7,12,Iron,4);
        for(V D:{X,-X,Y,-Y})Craft.Rod(Lamp+D*10-Z*14,Lamp+D*13+Z*12,1.2,1.2,Iron,5);
    }

    // Gently bowed limewash. Keep the relief under a centimetre so that
    // posters, shutters and joinery can sit directly on a wall.
    void Plaster(V Wall,V N,double Span,double Height,uint32 Wash,bool Pointed=false)
    {
        V U=Z^N;
        int Cols=FMath::CeilToInt(Span*2/23),Rows=FMath::CeilToInt(Height/20);
        for(int J=0;J<=Rows;++J)for(int I=0;I<=Cols;++I){
            double H=Height*J/Rows;
            double Width=Pointed?Span*(1.-H/Height):Span;
            double D=Width*(2.*I/Cols-1);
            double Edge=FMath::Min(Width-FMath::Abs(D),Height-H);
            FVector2D UV(D+Wall.X+.6*Wall.Y,H+Wall.Z);
            double Patch=FMath::PerlinNoise2D(UV*.015);
            double Washout=FMath::PerlinNoise2D(UV*FVector2D(.048,.018));
            // Cool mineral stains creep up from the stone plinth. Rain
            // runs in narrow channels below the wall plate.
            double Run=FMath::PerlinNoise2D(UV*FVector2D(.031,.003));
            double Damp=Pointed?0:1.-Ease(72,148+43*Patch+28*Run,H);
            double Rain=Pointed?0:Ease(Height-112,Height,H)*FMath::Max(0.,.42+Run);
            double Tone=1.+.3*Patch+.14*Washout-.22*(1.-Ease(0,48,Edge))-.36*Rain;
            Color Lime=FMath::Lerp(Dye(Wash,Tone),Dye(0x846e50,Tone),float(.65*Damp));
            V P=Wall+U*D+Z*H+N*(.65*Patch+.24*Washout);
            int K=Craft.Add(P,N,Surface(Lime,.4f));
            if(!I||!J)continue;
            Craft.Face(K-Cols-2,K-Cols-1,K);
            if(!Pointed||J<Rows)Craft.Face(K-Cols-2,K,K-1);
        }
        if(Pointed)return;
        // Rough chips with a light lip around the old sand-coloured render.
        for(int I=0;I<13;++I){
            double D=Detail.FRandRange(-Span+27,Span-27);
            V Mid=Wall+U*D+Z*(I%3?Detail.FRandRange(78,111):Detail.FRandRange(149,Height-12))+N*1.2;
            double W=Detail.FRandRange(3,15),H=Detail.FRandRange(2,7);
            V Rim[11];
            for(int K=0;K<11;++K){
                double T=K*(2*UE_PI/11.);
                Rim[K]=(U*(W*FMath::Cos(T))+Z*(H*FMath::Sin(T)))*Detail.FRandRange(.48,1.35);
            }
            Color WornLime=Surface(Dye(Wash,Detail.FRandRange(.52,.81)),.5f);
            for(int K=0;K<11;++K){
                V L=Rim[K],R=Rim[(K+1)%11];
                Craft.Tri(Mid,Mid+L,Mid+R,WornLime);
                Craft.Quad(Mid+L,Mid+L*1.1+N*.18,Mid+R*1.1+N*.18,Mid+R,Surface(Dye(Wash,K<5?.69:1.11),.4f));
            }
        }
    }

    void Rose(V Bud,V N,uint32 Petal)
    {
        V U=(Z^N).GetSafeNormal(),Up=N^U;
        // The outer petals open flat, the smaller ones curl around the heart.
        double Size=Detail.FRandRange(.75,1.18);
        for(int I=0;I<10;++I){
            double A=I*2.4;
            V D=U*FMath::Cos(A)+Up*FMath::Sin(A),T=N^D;
            double R=(I<5?6.7:4.2)*Size;
            V Mid=Bud+D*(.65*R)+N*(I<5?1.2:2.3);
            V Tip=Bud+D*R+N*(I<5?1.:3.4);
            Color DyeLot=Dye(Petal,Detail.FRandRange(.83,1.2)*(I<5?1.1:.86));
            for(double S:{-1.,1.}){
                V Rim=Mid+T*(R*S*.52)+N;
                Craft.Tri(Bud,Rim,Mid,Surface(DyeLot*.73f,.8f));
                Craft.Quad(Mid,Rim,Tip+T*(R*S*.28),Tip,Surface(DyeLot,.8f));
            }
        }
        Craft.Egg(Bud+N*2,V(1.65),Surface(Dye(0xefa93b),.8f),6,3);
    }

    void Spray(V Root,V Tip,V N,uint32 Flower)
    {
        V D=(Tip-Root).GetSafeNormal(),Side=(N^D).GetSafeNormal();
        Craft.Rod(Root,Tip,.54,.28,Surface(Dye(0x4f5b25),.8f),4);
        for(int I=0;I<6;++I){
            V Base=FMath::Lerp(Root,Tip,.14+I*.13);
            V Reach=(Side*(I%2?-1:1)+D*.65)*Detail.FRandRange(6,11);
            V Edge=(N^Reach)*.29,Vein=Base+Reach*.46+N*Detail.FRandRange(1.,4.);
            Color Leaf=Dye(I%3?0x506428:0x788337,Detail.FRandRange(.72,1.32));
            for(double S:{-1.,1.}){
                V Fold=Vein+Edge*S-N*1.5;
                Color Greenery=Surface(Leaf*(S>0?1.18f:.76f),.8f);
                Craft.Tri(Base,Vein,Fold,Greenery);
                Craft.Tri(Fold,Vein,Base+Reach,Greenery);
            }
        }
        if(Flower)Rose(Tip,(N+D*.45).GetSafeNormal(),Flower);
    }

    void Climber(V Base,V Along,V N,double Spread,uint32 Flower)
    {
        V Last=Base+N*17;
        for(int I=1;I<=32;++I){
            double T=I/32.;
            V Next=Base+Along*(FMath::Sin(14*T)*9+Spread*Ease(.44,1.,T))
                       +Z*(237*(1.-Sq(1.-T))+13*FMath::Sin(10*T))+N*(17+3*FMath::Cos(20*T));
            Craft.Rod(Last,Next,2.5-2*T,2.44-2*T,Dye(0x64472c),6);
            for(int S:{-1,1}){
                V Root=FMath::Lerp(Last,Next,.5+S*.23);
                V Twig=Along*(S*Detail.FRandRange(6,21))+N*Detail.FRandRange(1,6);
                Twig+=Z*(T<.55?Detail.FRandRange(9,23):Detail.FRandRange(-15,13));
                Spray(Root,Root+Twig,N,Detail.FRand()<T*.75?Flower:0);
            }
            Last=Next;
        }
    }

    void LoftBox(V Sill,V Out,uint32 Paint,uint32 Bloom)
    {
        Craft.Box(Sill,{128,32,21},Dye(Paint));
        Craft.Box(Sill+Z*11,{119,26,2},Dark);
        for(double S:{-1.,1.}){
            V Brace=Sill+X*(46*S);
            Craft.Rod(Brace-Out*25-Z*27,Brace+Out*11-Z*9,4,4,Iron,6);
            Craft.Box(Brace+Out*16,{6,2,22},Iron);
            Craft.Rod(Brace+Out*16,Brace+Out*19,2,1.7,Brass,6);
        }
        for(int I=0;I<32;++I){
            V Root=Sill+X*(I*3.6-56)+Z*12;
            V Stem=X*Detail.FRandRange(-11,11)+Out*Detail.FRandRange(6,21)+Z*Detail.FRandRange(6,23);
            Spray(Root,Root+Stem,Out,I%3?Bloom:0);
        }
    }

    // The old frame sits in the render. Bring the pegged pieces
    // forward of it without advancing either of the street's random streams.
    void Truss(V End,V U,V N,double Run,uint32 Paint,uint32 Wash,bool Bakery,bool Shop)
    {
        const Color Oak=Dye(Bakery?0x75452a:Shop?0x563829:0x693828);
        const double Rise=Run*.76;
        const V Head=End+Z*158;
        const double Reach=Run-158/.76;
        EasedBoard(Craft,Head+N*9,U*Reach,Z*9,17,Oak);
        MedievalExterior::Peg(Craft,Head+N*17.5,N,2.8);
        EasedBoard(Craft,End+N*16+Z*90,U*5,Z*52,9,Oak);
        EasedBoard(Craft,End+N*13+Z*37,U*67,Z*4,27,Dye(0x865839));

        for(double S:{-1.,1.}){
            V Across=U*S;
            // Folding leaves, bound to the projecting oak jambs.
            V Jamb=End+Across*48+Z*90;
            EasedBoard(Craft,Jamb+N*15,Z*60,Across*5,15,Oak);
            for(int I=0;I<2;++I)
                EasedBoard(Craft,Jamb+N*10+Across*(10+9*I),Z*48,Across*4.4,8,Dye(Paint,I?.92:1.32));
            for(double H:{-31.,31.})
                MedievalExterior::Strap(Craft,Jamb+N*14+Across*6+Z*H,N,Across,16,4);
            MedievalExterior::Peg(Craft,Head+N*17.5+Across*76,N,2.8);

            // Purlins project through the gable to carry the outer pair
            // of rafters. A painted fillet follows the verge to its foot.
            V Fall=Across-Z*.76;
            V Ridge=End+Z*Rise;
            V Verge=Fall*(Run+57);
            V Down=-(Across*.76+Z).GetSafeNormal();
            // Lap the two boards at the ridge with the right half proud.
            Ridge+=N*(S*.4);
            EasedBoard(Craft,Ridge+N*61+Verge*.5+Down*6,Verge*.5,Down*8,9,Oak);
            EasedBoard(Craft,Ridge+N*66+Verge*.5+Down*11,Verge*.5,Down*2,3,Dye(Paint,1.55));
            for(double At:{Reach,Run*.79}){
                V Tenon=Ridge+Fall*At-Z*20;
                EasedBoard(Craft,Tenon+N*29,N*30,Across*10,21,Oak);
                EasedBoard(Craft,Tenon+N*64,N*6,Across*9,17,Dye(0x996642));
                MedievalExterior::Peg(Craft,Tenon+N*70,N,3);
            }

            // Keep each new stud between the old rising brace and rafter.
            const double Bay=.68*Run-76;
            int Count=Bakery?2:1;
            for(int I=1;I<=Count;++I){
                double T=double(I)/(Count+1),At=76+Bay*T;
                double Low=129*(1-T),High=Rise-.76*At;
                EasedBoard(Craft,End+Across*At+Z*((Low+High)*.5)+N*4,
                           Z*((High-Low)*.5),Across*5,12,Oak);
            }
            MedievalExterior::Lime(Craft,End+Across*118+Z*(S>0?53:36),N,47,32,
                                   Surface(Dye(Wash),.4f),int32(Run+31*S));

            // Twin raking struts over the fruit seller's loft. Shorter
            // gables have a crown of narrow upright boards instead.
            if(Shop){
                V Foot=Head+Across*115+N*(10+S*.4);
                V Span=Z*(Rise-171)-Across*115;
                EasedBoard(Craft,Foot+Span*.5,Span*.5,(N^Span).GetSafeNormal()*7,13,Oak);
                MedievalExterior::Peg(Craft,Foot+N*7.5,N,3);
            }else for(int I=0;I<3;++I){
                double At=10+20*I,H=Rise-.76*At-167;
                EasedBoard(Craft,Head+Across*At+N*4+Z*(9+H*.5),Z*(H*.5),Across*9.8,9,
                           Dye(Bakery?0x976036:Paint,I==1?.82:1.12));
            }
        }
    }

    void Eave(V Wall,V U,V N,double Span,double Eaves,uint32 Paint,bool ClothCounter)
    {
        V Plate=Wall+Z*Eaves;
        // The red sailcloth is fixed high on the wall and crosses the
        // rafter line. Stop the lower fascia either side of its bindings.
        auto Fascia=[&](double A,double B){
            V Mid=Plate+U*((A+B)*.5)+N*54-Z*56;
            EasedBoard(Craft,Mid,U*((B-A)*.5),Z*10,11,Dye(0x70442f));
            EasedBoard(Craft,Mid+N*6-Z*6,U*((B-A)*.5),Z*2,3,Dye(Paint,1.42));
        };
        if(ClothCounter){
            Fascia(-Span-50,-355);
            Fascia(97,Span+50);
        }else Fascia(-Span-50,Span+50);
        for(double S:{-1.,1.}){
            V Post=Plate+U*(S*(Span-9));
            V Foot=Post+N*6-Z*92;
            V Brace=N*46+Z*32;
            EasedBoard(Craft,Foot+Brace*.5,Brace*.5,U*8,15,Dye(0x825137));
            EasedBoard(Craft,Post+N*9-Z*85,Z*26,U*10,15,Dye(0x613d2b));
            MedievalExterior::Peg(Craft,Post+N*16.5-Z*102,N,3);
            MedievalExterior::Peg(Craft,Post+N*59.5-Z*53,N,3.2);
        }
    }

    V House(V P,V Out,double W,double D,double Eaves,uint32 Wash,uint32 Paint,bool Gable,bool Shop)
    {
        const V Along=Gable?Y:X,Across=Gable?X:Y;
        const double Length=Gable?D:W,Run=Gable?W:D;
        Block(P,W*2+30,D*2+30);
        for(double S:{-1.,1.}){
            V End=P+Along*(S*Length)+Z*Eaves;
            V Ridge=End+Z*(Run*.76);
            Plaster(End,Along*S,Run,Run*.76,Wash,true);
            for(double T:{-1.,1.}){
                Beam(End+Across*(Run*T),Ridge,20);
                Beam(End+Across*(T*76),Ridge+Across*(T*76)-Z*58,13);
                Beam(End+Across*(Run*T*.68),End+Across*(T*76)+Z*129,13);
            }
            Casement(End+Z*90,Across,Along*S,0);
            Beam(End+Z*146,Ridge,15);
            Truss(End,Across,Along*S,Run,Paint,Wash,!Gable,Shop);
            for(bool Side:{false,true}){
                V U=Side?Y:X,N=(Side?X:Y)*S;
                V Wall=P+N*(Side?W:D);
                double Span=Side?D:W;
                Plaster(Wall,N,Span,Eaves,Wash);
                Rubble(Craft,G,Wall-U*Span-Z*17,U,Z,N,Span*2,88,4);
                Beam(Wall-U*Span+Z*69,Wall+U*Span+Z*69,19);
                Beam(Wall-U*(Span+15)+Z*Eaves,Wall+U*(Span+15)+Z*Eaves,23);
                for(double T:{-1.,1.}){
                    V Post=Wall+U*(T*(Span-9));
                    Beam(Post+Z*64,Post+Z*Eaves,21);
                    Beam(Post+Z*(Eaves-88),Post-U*(T*79)+Z*Eaves,13);
                    if(!Side&&N==Out)continue;
                    bool FacesMarket=Side && Out==-Y && P.X*S<0;
                    uint32 Glass=FacesMarket?(S>0?0xff9c64:0xffdc98):0xffbd6d;
                    Casement(Wall+U*(Span*T*.53)+Z*154,U,N,Paint,Glass,FacesMarket&&S<0&&T>0);
                }
                if(Side==Gable)Eave(Wall,U,N,Span,Eaves,Paint,Gable&&!Shop&&N==X);
                if(Side||N!=Out)Beam(Wall+Z*68,Wall+Z*Eaves);
            }
        }
        V Front=P+Out*D;
        if(Gable)LoftBox(Front+Z*(Eaves+22)+Out*24,Out,Paint,Shop?0xe95336:0xfdd68b);
        if(Shop)Climber(Front-X*W-Y*29,-Y,-X,200,0xeb965c);
        else if(Gable)Climber(Front+X*(W-30),-X,Out,220,0xc73d54);
        else Climber(Front-X*(W-30),X,Out,226,0xed8290);
        Threshold(Front+X*(Shop?183:0),Out);
        if(Shop){
            Casement(Front-X*160+Z*159,X,Out,Paint);
            Beam(Front+X*40+Z*65,Front+X*40+Z*Eaves);
        }else for(double S:{-1.,1.}){
            Casement(Front+X*(S*W*.62)+Z*153,X,Out,Paint);
            Beam(Front+X*(S*120)+Z*67,Front+X*(S*120)+Z*Eaves);
        }
        // The broad bays beside the fruit and flour carts show repairs
        // low in the wall. Leave the arched stone door surrounds exposed.
        if(Shop||!Gable)for(double S:{-1.,1.}){
            double At=Shop?(S<0?-316:-5):152*S;
            V Bay=Front+X*At;
            MedievalExterior::Lime(Craft,Bay+Z*(S<0?121:163),Out,Shop?62:40,63,
                                   Surface(Dye(Wash),.4f),int32(W+At));
            double Post=Shop?(S<0?-270:-52):181*S;
            V Stud=Front+X*Post+Out*3;
            EasedBoard(Craft,Stud+Z*((Eaves+69)*.5),Z*((Eaves-69)*.5),X*7,14,Dye(0x613c26));
            MedievalExterior::Peg(Craft,Stud+Out*7+Z*83,Out,2.7);
        }
        V Peak=P+Z*(Eaves+Run*.76);
        Roof(Peak,Along,Across,Length+50,Run+57,(Run+57)*.76,
             Shop?Color(.74,1.54,1.75):Gable?Color(.34,1.29,3.13):Color(.4,1.61,3.46),Paint);
        // Leave a clear skyline behind the well sign.
        V Stack=Gable?Peak+Along*(Length*(Shop?-.56:.5))+Across*67:Peak-X*(Length*.70)-Y*96-Z*33;
        Craft.Box(Stack-Z*39,{78,72,240},Ashlar);
        for(double H:{23.,65.,81.})Craft.Box(Stack+Z*H,{88,82,10},Surface(Dye(0x897868),.5f));
        for(V N:{X,-X,Y,-Y}){
            double Span=N.X?35:38;
            Rubble(Craft,Detail,Stack+N*(N.X?30:27)-(Z^N)*Span-Z*129,Z^N,Z,N,2*Span,208,11);
        }
        V Pot=Stack+Z*86;
        Craft.Rod(Pot,Pot+Z*25,24,18,Surface(Dye(0x975437),.6f),12);
        Craft.Rod(Pot+Z*22,Pot+Z*30,22,22,Surface(Dye(0x694130),.6f),12);
        Craft.Rod(Pot+Z*30,Pot+Z*31,17,17,Dark,12);
        return Pot+Z*31;
    }

    void FruitStall(V Back)
    {
        // A striped sunshade sags between the wall hooks and the crossbar.
        V Rail=Back+Y*181+Z*223;
        Beam(Rail-X*177,Rail+X*177,10);
        for(double S:{-1.,1.}){
            V Foot=Back+X*(153*S)+Y*181;
            Beam(Foot,Foot+Z*230,12);
            Beam(Foot+Z*163,Foot-X*(S*60)+Z*223,9);
            Beam(Foot+Z*223,Back+X*(153*S)+Z*280,9);
            Block(Foot,14,14);
        }
        for(int I=-5;I<5;++I){
            Color Canvas=Surface(Dye(I%2?0xc18a40:0xf5dfab),.8f);
            auto Fold=[&](double T){
                return Back+X*(I*34)+Y*(T*186)+Z*(287-54*T-12*FMath::Sin(T*UE_PI));
            };
            for(int J=0;J<6;++J){
                V A=Fold(J/6.),B=Fold((J+1)/6.);
                Craft.Quad(A,A+X*34,B+X*34,B,Canvas);
            }
            // The canvas ends at the rail. The free hem moves in MarketBreeze.
        }
        V Table=Back+Y*121+Z*83;
        for(double S:{-1.,1.})for(double T:{-1.,1.}){
            V Foot=Table+X*(124*S)+Y*(34*T)-Z*83;
            Beam(Foot,Foot+Z*83,10);
        }
        for(int I=-2;I<=2;++I)
            EasedBoard(Craft,Table+Y*(I*19),X*145,Y*9.4,6,Dye(0x9f6740,G.FRandRange(.7,1.2)));
        Block(Table,290,95);
        // Open willow trays of orchard fruit. The top ring hides the ends of the uprights.
        for(int I=-1;I<=1;++I){
            V Tray=Table+X*(I*91)+Z*4;
            Craft.Rod(Tray,Tray+Z*13,29,35,Dark,18);
            for(int J=0;J<22;++J){
                V A=FRotator(0,J*360./22,0).Vector(),B=FRotator(0,(J+1)*360./22,0).Vector();
                Craft.Rod(Tray+A*30,Tray+A*37+Z*18,1,1,Dye(0x986339),5);
                for(int K=0;K<5;++K){
                    V Band=Tray+Z*(K*3.7+2);
                    Craft.Rod(Band+A*(31+K*1.6),Band+B*(31+K*1.6),2,2,
                              Dye(0xbf874c,G.FRandRange(.7,1.02)),5);
                }
            }
            for(int J=0;J<31;++J){
                double R=30*FMath::Sqrt(J/31.);
                V Fruit=Tray+FRotator(0,J*137.5,0).Vector()*R+Z*(30-.43*R);
                Color Skin=Surface(Dye(I<0?0xab3520:I?0x99a239:0xe2ad39,G.FRandRange(.7,1.21)),.8f);
                Craft.Egg(Fruit,{5.4,5.4,5.2},Skin,8,5);
                Craft.Rod(Fruit+Z*4,Fruit+Z*7+X,.55,.35,Dark,4);
            }
        }
    }

    // The two inward-facing windows open onto deep wooden counters.
    // Each counter fills the recess between the wall and the canopy posts.
    void Counter(V Wall,V Out,double Span,uint32 Paint)
    {
        V Front=Wall+Out*174;
        for(double S:{-1.,1.}){
            V Foot=Front+Y*(S*Span);
            Beam(Foot,Foot+Z*238,13);
            Beam(Foot+Z*172,Foot-Y*(S*60)+Z*229,9);
            Beam(Foot+Z*229,Wall+Y*(S*Span)+Z*287,12);
            Craft.Box(Foot-Out*86+Z*43,{170,9,82},Dye(Paint));
        }
        // A continuous green drip board on the baker's lean-to. Keep
        // the linen hem free to hang in front of its shorter oak rail.
        bool Baker=Out.X<0;
        V Rail=Front+Out*(Baker?26:8)+Z*(Baker?222:226);
        EasedBoard(Craft,Rail,Y*(Span+15),Z*(Baker?9:6),10,Dye(Baker?Paint:0x79432a));
        if(Baker)EasedBoard(Craft,Rail+Out*5-Z*5,Y*(Span+15),Z*1.8,3,Dye(0xd0a259));
        for(double S:{-1.,1.}){
            V Post=Front+Y*(S*Span);
            EasedBoard(Craft,Post+Out*4+Z*197,Z*31,Y*8.5,11,Dye(0x694127));
            double End=Baker?35:21;
            EasedBoard(Craft,Post+Out*((End-8)*.5)+Z*224,Out*((End+8)*.5),Y*9,13,Dye(0x895737));
            MedievalExterior::Peg(Craft,Post+Out*9.5+Z*177,Out,3.1);
            MedievalExterior::Strap(Craft,Post+Out*9.5+Z*210,Out,-Z,24,8);
            V Bracket=Post+Out*5+Z*176;
            V Brace=Z*50-Y*(S*55);
            EasedBoard(Craft,Bracket+Brace*.5,Brace*.5,(Out^Brace).GetSafeNormal()*6,7,Dye(Paint,1.36));
            MedievalExterior::Peg(Craft,Post+Out*End+Z*224,Out,3.4);
        }
        if(!Baker){
            for(double S:{-1.,1.}){
                V Panel=Wall+Y*(129+S*67);
                MedievalExterior::Lime(Craft,Panel+Z*(S>0?166:124),Out,76,58,
                                       Surface(Dye(0xead1a9),.4f),int32(601+S));
            }
        }
        for(double H:{13.,78.,229.})Beam(Front-Y*(Span+13)+Z*H,Front+Y*(Span+13)+Z*H,12);
        // Feet have rubbed through the paint at the centre of each stall.
        // A replacement board still shows bare wood.
        for(int I=-10;I<=10;++I){
            V Mid=Front+Y*(Span*I/11.)+Z*46;
            double Rub=1.-Ease(0,7,FMath::Abs(I));
            Color Stain=Dye(Paint,G.FRandRange(.74,1.16));
            if(I==(Baker?-6:7))Stain=Dye(0x976333);
            int First=Craft.Colors.Num();
            EasedBoard(Craft,Mid,Z*33,Y*(Span/22.-.16),5,Stain);
            for(int K=First;K<Craft.Colors.Num();++K){
                Color& C=Craft.Colors[K];
                if(Craft.Points[K].Z<Mid.Z)C=Surface(FMath::Lerp(C,Dye(0x85593b),float(.82*Rub)),C.A);
            }
        }
        V Lip=Front+Out*11+Z*84.7;
        EasedBoard(Craft,Lip,Y*(Span-7),Z*4,5,Dye(0x8d5936));
        EasedBoard(Craft,Lip+Out*2+Z*2,Y*(Span*.58),Z*1.3,2,Dye(0xc19157));
        for(double S:{-1.,1.})MedievalExterior::Peg(Craft,Lip+Y*((Span-13)*S)+Out*2.5,Out,2);
        for(int I=0;I<7;++I){
            const Color Board=Dye(0xa17446,G.FRandRange(.8,1.15));
            // The baker stands behind a shallower top. Keep the same random
            // draws for the rest of the street and the original front rail.
            if(Out.X<0 && I<3)continue;
            EasedBoard(Craft,Wall+Out*(22+25*I)+Z*86,Y*(Span-7),X*12.4,6,Board);
        }
        Block(Wall+Out*93,186,Span*2+14);
    }

    void Linens(V Wall)
    {
        Counter(Wall,X,195,0x784531);
        // Rose madder sailcloth, bound with a narrow ochre scalloped hem.
        for(int I=-6;I<6;++I){
            auto Fold=[&](double T){
                return Wall+X*(203*T)+Y*(I*36)+Z*(295-56*T-11*FMath::Sin(T*UE_PI));
            };
            Color Canvas=Surface(Dye(I%2?0xa24538:0xbe5243,G.FRandRange(.91,1.07)),.8f);
            for(int J=0;J<6;++J){
                V A=Fold(J/6.),B=Fold((J+1)/6.);
                Craft.Quad(A,B,B+Y*36,A+Y*36,Canvas);
            }
            V A=Fold(1);
            for(int J=0;J<6;++J){
                auto Hem=[&](int K){return A+Y*(K*6)-Z*(12+8*FMath::Sin(K*UE_PI/6));};
                V B=Hem(J),C=Hem(J+1);
                Craft.Quad(A+Y*(J*6),B,C,A+Y*(J*6+6),Canvas);
                Craft.Quad(B,B-Z*4,C-Z*4,C,Surface(Dye(0xf5bd61),.8f));
            }
        }
        // Rolled bolts, with the free ends hanging in soft pleats over the sill.
        const uint32 Tints[]={0x306976,0xdfa94d,0x954155,0x6d8560,0x3b5067};
        for(int I=0;I<5;++I){
            V Bolt=Wall+X*131+Y*((I-2)*66)+Z*103;
            Color Linen=Surface(Dye(Tints[I]),.8f),Band=Surface(Dye(0xffe3ac),.8f);
            Craft.Rod(Bolt-Y*30,Bolt+Y*30,14,14,Linen,14);
            Craft.Rod(Bolt-Y*32,Bolt+Y*32,4,4,Dye(0x865b36));
            double Length=G.FRandRange(38,65);
            for(int J=-5;J<5;++J){
                auto Pleat=[&](int K,double H){
                    return Bolt+Y*(6*K)+X*(59+3*FMath::Cos(K*1.5))-Z*(12+H);
                };
                V Top=Bolt+Y*(6*J)+Z*11+X*8;
                Craft.Quad(Top,Pleat(J,0),Pleat(J+1,0),Top+Y*6,Linen);
                const double Drops[]={0,Length-10,Length-6,Length};
                for(int K=0;K<3;++K)
                    Craft.Quad(Pleat(J,Drops[K]),Pleat(J,Drops[K+1]),Pleat(J+1,Drops[K+1]),
                               Pleat(J+1,Drops[K]),K==1?Band:Linen);
            }
        }
    }

    void Bread(V Wall)
    {
        Counter(Wall,-X,179,0x365b54);
        // Weathered lean-to above the bread boards.
        for(int I=-8;I<=8;++I)
            EasedBoard(Craft,Wall-X*100+Z*262+Y*(23*I),V(105,0,34),Y*11.4,7,
                       Dye(0x406e65,G.FRandRange(.68,1.18)));
        for(int I=-1;I<=1;++I){
            if(!I){
                for(int J=0;J<3;++J)G.FRand();
                continue; // Baker.cpp owns the central bread board.
            }
            V Tray=Wall-X*136+Y*(I*95)+Z*92;
            Craft.Box(Tray,{74,85,6},Dye(0xd69c5f));
            for(int J=-1;J<=1;++J){
                V Loaf=Tray+Y*(J*26)+Z*7;
                Color Crust=Surface(Dye(I?0xbb6125:0xdb8c3b,G.FRandRange(.8,1.14)),.8f);
                Craft.Egg(Loaf,{27,12,10},Crust,14,8);
                for(int K=-1;K<=1;++K)
                    Craft.Egg(Loaf+X*(K*13)+Z*(9-1.4*K*K),{2,8,1.7},Surface(Dye(0xf4c983),.8f),
                              8,4,FRotator(-K*11,24,0));
            }
        }
        // A carved ear of wheat hangs across the approach, gilded on both sides.
        V Sign=Wall-X*139-Y*200+Z*179;
        for(double S:{-1.,1.})Craft.Rod(Sign+X*(S*19)+Z*30,Sign+X*(S*19)+Y*21+Z*(64+S*6),1.6,1.6,Iron);
        Block(Sign,78,15);
        Craft.Rod(Sign-Y*4,Sign+Y*4,39,39,Brass,24);
        Craft.Rod(Sign-Y*5,Sign+Y*5,35,35,Dye(0x24504c),24);
        for(double S:{-1.,1.}){
            V Stem=Sign+Y*(S*6);
            Craft.Rod(Stem-Z*26,Stem+Z*23,1.6,1.6,Brass);
            for(int I=-1;I<=1;++I)for(double T:{-1.,1.})
                Craft.Egg(Stem+X*(7*T)+Z*(I*11),{9,2,4},Brass,8,4,FRotator(T*38,0,0));
            Craft.Egg(Stem+Z*21,{4,2,8},Brass,8,4);
        }
    }

    void Well(V Base)
    {
        // Recessed mortar fills the gaps between the radial blocks without
        // capping the open shaft. The inner wall stays dark below the coping.
        Craft.Rod(Base,Base+Z*7,78,78,Surface(Dye(0x223438),.8f),32);
        const Color Mortar=Surface(Dye(0x51493c),.5f);
        for(int I=0;I<16;++I){
            const V U=FRotator(0,22.5*I,0).Vector(),W=FRotator(0,22.5*(I+1),0).Vector();
            V L=Base+U*94,R=Base+W*94,Top=Z*87;
            Craft.Quad(L,R,R+Top,L+Top,Mortar);
            Craft.Quad(L+Top,R+Top,Base+W*75+Top,Base+U*75+Top,Mortar);
        }
        for(int J=0;J<5;++J)for(int I=0;I<16;++I){
            double A=(I+.5*(J%2))*UE_PI/8;
            V U(FMath::Cos(A-.191),FMath::Sin(A-.191),0);
            V W(FMath::Cos(A+.191),FMath::Sin(A+.191),0);
            double R=J==4?107:G.FRandRange(97,102);
            V P=Base+Z*(19*J-3);
            V L=P+U*R,B=P+W*R,C=P+W*71,D=P+U*71;
            // Lower, rounder edges on the two faces used to rest a pail.
            double Wear=J==4?Ease(.59,1.,FMath::Abs(FMath::Sin(A))):0;
            double Bevel=1.1+.42*FMath::Sin(I*17+J*3.)+2.4*Wear;
            V Rise=Z*(18.7-1.3*Wear);
            Color Stone=Surface(Dye(J==4?0xbca88c:J<2?0x786f5c:0x958976,G.FRandRange(.66,1.22)),.5f);
            const V Rim[]={L,B,C,D};
            V Face[4];
            for(int K=0;K<4;++K){
                V Along=(Rim[(K+1)%4]-Rim[K]).GetSafeNormal();
                V Back=(Rim[(K+3)%4]-Rim[K]).GetSafeNormal();
                Face[K]=Rim[K]+Rise+(Along+Back)*Bevel;
            }
            for(int K=0;K<4;++K){
                int Next=(K+1)%4;
                V Low=Rim[K],High=Rim[Next],Wall=Rise-Z*Bevel;
                float Shade=K==0?1.f:K==2?.47f:.72f;
                Craft.Quad(Low,High,High+Wall,Low+Wall,Surface(Stone*Shade,.5f));
                Craft.Quad(Low+Wall,High+Wall,Face[Next],Face[K],Surface(Stone*(Shade+.14f),.5f));
            }
            Craft.Quad(Face[0],Face[1],Face[2],Face[3],Surface(Stone*float(1.+.22*Wear),.5f));
        }
        for(int I=-3;I<=3;++I)
            Block(Base+Y*(I*30),2*FMath::Sqrt(Sq(106)-Sq(30.*I)),30);

        // Bolted iron bearings on the old timber uprights.
        for(double S:{-1.,1.}){
            V Post=Base+X*(S*92);
            Beam(Post+Z*86,Post+Z*316,17);
            Beam(Post+Z*263,Post-X*(S*50)+Z*315,11);
            // Forged shoes keep the wet stone off the end grain.
            Craft.Box(Post+Z*93,{23,23,5},Iron);
            Craft.Box(Post+Z*110,{20,20,32},Surface(Dye(0x504137),.8f));
            for(double T:{-1.,1.}){
                V Foot=Post+Y*(T*10)+Z*98;
                MedievalExterior::Strap(Craft,Foot,Y*T,Z,28,11);
                MedievalExterior::Peg(Craft,Post+Y*(T*9)+Z*268,Y*T,3);
            }
            V Hub=Post+Z*DrumHeight;
            Craft.Box(Hub,{21,23,47},Iron);
            Craft.Rod(Hub-X*11,Hub+X*11,13.7,13.7,Iron,20);
            for(double T:{-1.,1.}){
                V Plate=Hub+Z*(T*18);
                Craft.Box(Plate,{22,24,2},Worn);
                for(double J:{-1.,1.})
                    Craft.Egg(Plate+X*(10.5*S)+Y*(J*7),V(1.75),Brass,8,4);
            }
        }
        Roof(Base+Z*322,X,Y,142,110,82,Color(.38,1.58,3.41));
    }

    void CourtWall(V End)
    {
        // The low wall runs beside the turn, below eye height all the way
        // to the kiln. A pair of dressed piers keeps the ends from crumbling.
        double Length=1070;
        Craft.Box(End-Y*(Length*.5)+Z*26,{28,Length,60},Dark);
        for(double S:{-1.,1.}){
            Rubble(Craft,G,End+X*(S*12)-Z*6,-Y,Z,X*S,Length,63,3);
            V Pier=End-Y*((1-S)*Length*.5);
            for(int I=0;I<4;++I)
                Craft.Box(Pier+Z*(11+I*22),{59,58,21},Surface(Dye(0xa7957f,G.FRandRange(.7,1.09)),.5f));
            Craft.Box(Pier+Z*94,{69,68,13},Ashlar);
            Block(Pier,64,64);
        }
        for(int I=0;I<22;++I)
            Craft.Box(End-Y*(52+I*46)+Z*61,{53,45,11},Surface(Dye(0xa39176,G.FRandRange(.68,1.19)),.5f));
        Block(End-Y*(Length*.5),50,Length);
    }

    void WindowBox(V Sill)
    {
        Craft.Box(Sill,{132,31,22},Dye(0x83512d));
        Craft.Box(Sill+Z*11,{123,26,3},Dark);
        for(double S:{-1.,1.}){
            Beam(Sill+Y*21+X*(S*47)-Z*32,Sill+X*(S*47)-Z*8,9);
            V Strap=Sill+X*(47*S)-Y*16;
            Craft.Box(Strap,{6,2,23},Iron);
            for(double H:{-7.,7.})Craft.Rod(Strap+Z*H,Strap+Z*H-Y*2,1.5,1.25,Brass,6);
            EasedBoard(Craft,Sill-Y*16+Z*(S*9),X*67,Z*1.7,2.5,Dye(0xb37140));
        }
        for(int I=0;I<24;++I){
            V Root=Sill+X*(I*5.-57)+Z*11;
            V Stem(G.FRandRange(-8,8),G.FRandRange(-23,7),G.FRandRange(15,41));
            Color Leaf=Surface(Dye(0x60803a,G.FRandRange(.7,1.3)),.8f);
            Craft.Rod(Root,Root+Stem,.7,.3,Leaf,4);
            Craft.Egg(Root+Stem*.42,{10,4,2},Leaf,6,3,FRotator(35,I*137.,0));
            for(int K=0;K<5;++K){
                V Bloom=Root+Stem+FRotator(0,K*144.,0).Vector()*2.3-Z*(K*2.5);
                Craft.Egg(Bloom,V(2.9),Surface(Dye(K<2?0xd494bd:0x925999),.8f),5,3);
            }
        }
        Block(Sill,132,31);
    }

    void Flag(V A,V B,V C,V D,uint32 Tint)
    {
        V Centre=(A+B+C+D)*.25;
        // Pale, flattened crowns follow the foot traffic around the well.
        // The stones nearest the curb are darker where buckets spill.
        V Offset=Centre-Curb;
        double Distance=Offset.Size2D();
        double Spill=(1.-Ease(124,188,Distance))*Ease(30,108,FMath::Abs(Offset.Y));
        double Tread=1.-Ease(25,106,FMath::Abs(Distance-207));
        Color Face=Surface(Dye(Tint,G.FRandRange(.8,1.14)),.5f);
        Face=Surface(FMath::Lerp(Face,Dye(0x625849),float(.76*Spill)),.5f);
        Color Edge=Surface(Face*.69f,.5f);
        V Lift=Z*(G.FRandRange(1.9,3.1)-.52*Tread);
        V Corners[]={A,B,C,D};
        V Rim[8];
        for(int K=0;K<4;++K){
            V End=FMath::Lerp(Corners[K],Centre,.054)+Lift;
            for(int S:{-1,1}){
                V Along=Corners[(K+S+4)%4]-Corners[K];
                Rim[K*2+(S>0)]=End+Along.GetSafeNormal()*G.FRandRange(1.1,3.4);
            }
        }
        Craft.Quad(A+Z*.65,B+Z*.65,C+Z*.65,D+Z*.65,Surface(Dye(0x615748),.5f));
        V Crown=Centre+Lift+Z*(.65-.5*Tread);
        Color Polish=Surface(Face*float(1.+.42*Tread),.5f);
        for(int K=0;K<8;++K){
            V L=Rim[K],R=Rim[(K+1)%8];
            int Tip=Craft.Colors.Num();
            Craft.Tri(Crown,L,R,Face);
            Craft.Colors[Tip]=Polish;
            Craft.Quad(L,L-Lift,R-Lift,R,Edge);
        }
    }

    void Square(V Base)
    {
        // Four courses flare from the circular curb into the square bond.
        for(V Along:{X,Y,-X,-Y}){
            V Across=Z^Along;
            auto Joint=[&](int I,int Row){
                V Ray=Along+Across*(I/5.);
                return Base+FMath::Lerp(Ray.GetSafeNormal()*108,Ray*216,Row/4.);
            };
            for(int I=-5;I<5;++I)for(int J=0;J<4;++J)
                Flag(Joint(I,J),Joint(I,J+1),Joint(I+1,J+1),Joint(I+1,J),
                     J==0||J==3?0x797771:0xc1aa85);
        }
        // Mixed lengths break up the joints. The last courses narrow
        // between the shopfronts and give way to bare earth at the lane.
        for(int J=-13;J<25;++J){
            for(int I=-15;I<22;){
                if(J>=-6&&J<6&&I==-6){I=6;continue;}
                int Run=(I==-7||I==21||J>=16||G.FRand()<.57)?1:2;
                V A=Base+X*(I*36)+Y*(J*36);
                I+=Run;
                if(J>=16){
                    double Offset=FMath::Abs(A.X+18-450);
                    if(Offset>175+FMath::Max(0,19-J)*148||G.FRand()<Ease(18,25,J))continue;
                }
                uint32 Tint=G.FRand()<.34?0xa49d8d:0xb3a590;
                V Width=X*(Run*36);
                Flag(A,A+Width,A+Width+Y*36,A+Y*36,Tint);
            }
        }
    }

    void Paving()
    {
        // Worn flagstones thin out at both ends of the village. Their crowns
        // sit just above the flat terrain, with earth left in the joints.
        for(int I=-38;I<=47;++I){
            double At=I*36.;
            double Centre=At<20?-725+(20-At)*125/1555:
                          At<1390?-725-(At-20)*55/1370:-780+(At-1390)*610/1290;
            for(int J=-4;J<=4;++J){
                double Fade=Ease(32,39,-I)+Ease(39,48,I)+Ease(2,5,FMath::Abs(J));
                if(G.FRand()<Fade)continue;
                V P(At+17*(J%2),Centre+J*30,G.FRandRange(1.4,2.9));
                Color Rock=Surface(Dye(J%3?0x998a75:0x81796c,G.FRandRange(.69,1.22)),.5f);
                const V Corners[]={{-17,-8,0},{-12,-14,0},{12,-14,0},{17,-8,0},
                                   {17,8,0},{12,14,0},{-12,14,0},{-17,8,0}};
                V Rim[8];
                for(int K=0;K<8;++K)Rim[K]=P+Corners[K]*G.FRandRange(.85,1.03);
                for(int K=0;K<8;++K){
                    int Next=(K+1)%8;
                    Craft.Tri(P+Z,Rim[K],Rim[Next],Rock);
                    Craft.Quad(Rim[K],Rim[K]+Corners[K]*.23-Z*5,
                               Rim[Next]+Corners[Next]*.23-Z*5,Rim[Next],Rock);
                }
            }
        }
    }
};
}

void AWalker::Village()
{
    using namespace VillageStreet;
    Street Lane(Map);
    const V BakeryFlue=Lane.House({1390,283,0},-Y,455,330,298,0xdcbf99,0x496556,false,false);
    const V LinenFlue=Lane.House({-780,280,0},-Y,335,425,318,0xead1a9,0x7d3f31,true,false);
    Lane.House({1115,-1830,0},Y,405,398,302,0xe0ae78,0x405964,true,true);
    Lane.WindowBox({1672,-70,82});
    Lane.WindowBox({-988,-168,82});
    Lane.FruitStall({955,-1432,0});
    Lane.CourtWall({515,-1300,0});
    Lane.Well(Curb);
    Lane.Paving();
    Lane.Square(Curb);
    const V Cloth(-445,151,0),Baker(935,300,0);
    Lane.Linens(Cloth);
    Lane.Bread(Baker);
    auto* Root=Land->GetOwner();
    for(V Hook:{Cloth+X*174-Y*195,Baker-X*174+Y*179}){
        V Out=Hook.X<0?X:-X;
        V Lamp=Hook+Out*30+Z*184;
        Lane.Beam(Hook+Z*210,Lamp+Z*26,6);
        Lane.Craft.Rod(Lamp+Z*26,Lamp+Z*17,1.6,1.6,Iron);
        Lane.Lantern(Lamp);
        Lane.Block(Lamp,32,32);
        auto* GlowLight=NewObject<UPointLightComponent>(Root);
        GlowLight->SetupAttachment(Land);
        GlowLight->SetRelativeLocation(Green+Lamp);
        GlowLight->SetLightColor(Dye(0xffad63));
        GlowLight->SetIntensity(370);
        GlowLight->SetAttenuationRadius(243);
        GlowLight->SetCastShadows(false);
        GlowLight->RegisterComponent();
    }
    Lane.Craft.Mount(Root,Grain,Land)->SetRelativeLocation(Green);
    Lane.Light.Mount(Root,Glow,Land,false)->SetRelativeLocation(Green);
    if(auto* Smoke=Woodsmoke(Root)){
        const V Pots[]={BakeryFlue,LinenFlue};
        for(int I=0;I<UE_ARRAY_COUNT(Chimneys);++I){
            auto* Mesh=NewObject<UProceduralMeshComponent>(Root);
            Mesh->SetupAttachment(Land);
            Mesh->SetRelativeLocation(Green+Pots[I]);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(false);
            Mesh->SetMaterial(0,Smoke);
            Plume(Mesh,Position,Day.Time,3.7*I,Storm.History);
            Mesh->RegisterComponent();
            Parts.Add(Chimneys[I],Mesh);
        }
    }

    Clay Crank,Pail,Line,Drop,Splash;
    VillageStreet::Windlass(Crank);
    Bucket(Pail);
    Line.Rod(V::ZeroVector,-Z,1.63,1.63,Hemp,10);
    const V Axis=Green+Curb+Z*DrumHeight;
    Parts.Add(TEXT("TownCrank"),Crank.Mount(Root,Grain,Land))->SetRelativeLocation(Axis);
    Parts.Add(TEXT("TownPail"),Pail.Mount(Root,Grain,Land));
    Parts.Add(TEXT("TownLine"),Line.Mount(Root,Grain,Land))->SetRelativeLocation(Axis+Y*CoilRadius);
    Drop.Egg(V::ZeroVector,{.86,.86,1.6},Dye(0xa3e1e8),7,4);
    Drop.Egg(Z*2.9,V(.52),Dye(0xe5fcfc),6,4);
    for(FName Key:Drips)Parts.Add(Key,Drop.Mount(Root,Lit,Land,false));
    for(int I=0;I<24;++I){
        V Out=FRotator(0,15*I,0).Vector();
        V Tip=Out*(21+I%5)+Z*(14+(I*7)%26);
        Splash.Rod(Out*17,Tip*.64+Out*6,1.8,.5,Dye(0x6ea1af),5);
        Splash.Egg(Tip,{1,1,1.6},Dye(0xb7ebea),6,4);
    }
    Parts.Add(TEXT("WellSplash"),Splash.Mount(Root,Lit,Land,false));
    ShowWell();
}

void AWalker::ShowChimneys()
{
    using namespace VillageStreet;
    for(int I=0;I<UE_ARRAY_COUNT(Chimneys);++I){
        auto* Mesh=Cast<UProceduralMeshComponent>(Parts.FindRef(Chimneys[I]));
        if(!Mesh)continue;
        if(!I){
            // Both flues share one material. Let the smoke dim at sunset.
            double H=Prefs.Preview<0?FMath::Fmod(Day.Hour,24.):Prefs.Preview;
            float Light=Ease(4.4,7.5,H)*(1-Ease(17.,20.3,H));
            auto* Smoke=CastChecked<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
            Smoke->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FMath::Lerp(Dye(0x505669),Dye(0xafada6),Light));
        }
        Plume(Mesh,Position,Day.Time,3.7*I,Storm.History);
    }
}

void AWalker::ShowWell()
{
    using namespace VillageStreet;
    const double Age=Day.Road.WellAge;
    const double Lift=Farm::Windlass::Lift(Age);
    // The lead falls off the near tangent. Each turn takes up one circumference.
    constexpr double TravelPerDraw=Farm::Windlass::Travel;
    const V PoolPoint=Green+Curb+Y*CoilRadius+Z*7;
    const V Bottom=PoolPoint+Z*(TravelPerDraw*Lift);
    Parts.FindChecked(TEXT("TownCrank"))->SetRelativeRotation(FRotator(0,0,-450*Lift));
    Parts.FindChecked(TEXT("TownLine"))->SetRelativeScale3D({1,1,DrumHeight-7-BailHeight-TravelPerDraw*Lift});
    const double Twist=Lift*(7*FMath::Sin(5*Age)+3*FMath::Sin(10*Age));
    Parts.FindChecked(TEXT("TownPail"))->SetRelativeLocationAndRotation(Bottom,FRotator(0,Twist,0));

    // A few beads break away from the wet lip and fall independently of the pail.
    static_assert(UE_ARRAY_COUNT(Drips)==Farm::Windlass::Beads);
    for(int I=0;I<UE_ARRAY_COUNT(Drips);++I){
        auto Drop=Parts.FindChecked(Drips[I]);
        const double T=Age-Farm::Windlass::DropStart(I);
        const double Height=Farm::Windlass::DropHeight(I,Age);
        bool Falling=T>=0&&Height>0;
        Drop->SetVisibility(Falling);
        if(Falling){
            V Out=FRotator(0,((I*53)%110)-28,0).Vector();
            Drop->SetRelativeLocation(PoolPoint+Out*(21.6+11*T)+Z*Height);
        }
    }
    const double Since=Age-Farm::Windlass::Splash;
    auto Splash=Parts.FindChecked(TEXT("WellSplash"));
    const bool Visible=Since>=0.&&Age<4.3;
    Splash->SetVisibility(Visible);
    if(Visible){
        double Width=1+Since*1.5;
        Splash->SetRelativeLocation(PoolPoint);
        Splash->SetRelativeScale3D({Width,Width,.03+Ease(0,.15,Since)*(1-Ease(.15,.65,Since))});
    }
}
