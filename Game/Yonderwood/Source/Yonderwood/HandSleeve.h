#pragma once
#include "HandForm.h"

namespace Farm::Hands
{
inline void Sleeve(Clay& M,const Anatomy& Shape)
{
    // Centimetres from the palm. Leave the upper sleeve long enough to
    // run out of frame, then gather the excess cloth above the turn.
    struct Fold { double X,Radius; uint32 Tint; };
    constexpr Fold Shirt[]={
        {-104,8.55,0x3e5041},{-61,7.91,0x485d47},{-49,7.54,0x506344},
        {-43,7.32,0x596b49},{-39,6.87,0x4a5b40},{-37.6,6.76,0x495b3f},
        {-35.4,7.11,0x647551},{-34.2,6.94,0x5b6c48},{-33.25,6.48,0x45563c},
        {-32.6,6.36,0x405139},{-31,6.79,0x596b49},{-30,6.83,0x627450},
        {-28.75,6.47,0x516443},{-27.1,6.07,0x405338},{-26.65,5.98,0x354633},
        // Return over the green fabric, then fold the striped linen back
        // over the first layer. Shade the recess between the two layers.
        {-26.77,6.21,0xa88964},{-26.59,6.39,0xdac197},{-26.18,6.42,0xe1c9a1},
        {-25.66,6.39,0xd7bc94},{-25.16,6.37,0xdcc59d},{-24.83,6.29,0xb79b78},
        {-24.68,6.19,0x80674e},{-24.76,6.43,0xbb9f7b},{-24.53,6.55,0xe3cba4},
        {-23.88,6.51,0xe3cca7},{-23.72,6.49,0x506970},{-23.40,6.47,0x425e61},
        {-23.25,6.46,0xdbc19c},{-23.02,6.44,0xe2cca8},{-22.87,6.43,0x476166},
        {-22.71,6.41,0x476367},{-22.56,6.39,0xdec7a2},{-21.90,6.36,0xe9d6b1},
        {-21.62,6.31,0xdcc39a},{-21.52,6.14,0xb99d76},{-21.70,6.09,0x917452},
        {-22.15,6.06,0x795e46},{-22.42,4.36,0x583f31}};
    constexpr int Sides=44; // Match the resolution of the underlying forearm.
    const int Start=M.Points.Num();
    Loft(M,UE_ARRAY_COUNT(Shirt)-1,Sides,[&](int I,double A){
        auto R=Shirt[I];
        // The loose folds run on the bias and die away on opposite sides
        // of the arm. Let only shallow puckers carry into the tighter roll.
        double Loose=1.-Ease(-36.,-27.,R.X);
        double Bias=1.48*FMath::Sin(A-.58)+.71*FMath::Sin(2*A+.32);
        // Ease the stitched end into the roll. A short diagonal pull
        // disturbs the stripes where the two layers meet.
        double Turn=Ease(-26.8,-21.5,R.X);
        double Pull=Sq(FMath::Max(0.,FMath::Cos(A+1.2)));
        double X=R.X+Loose*Bias+.41*FMath::Sin(A+.8)+.23*FMath::Sin(3*A)
            +Turn*(.31*Pull-.14*FMath::Sin(4*A+.65));
        double Pucker=.16*FMath::Cos(4*A+.18*R.X)+.09*FMath::Sin(7*A-.09*R.X);
        double Gather=.42*FMath::Cos(3*A-.22*R.X)+.21*FMath::Sin(5*A+.3*R.X);
        double Relief=.56*Pucker+Loose*(.44*Pucker+Gather)
            +.09*Turn*Pull*FMath::Cos(6*A+.54*R.X);
        double Size=R.Radius+Relief;
        double Width=Shape.Serving?.96*Size:Size;
        V P=Shape.Around(X,Width*FMath::Cos(A),.91*Size*FMath::Sin(A));
        // Lighten rubbed ridges at the lip, keeping the return in shadow.
        double Wear=Ease(-22.75,-21.62,R.X)*(.5+.5*FMath::Sin(5*A-.7));
        return Sample{P,Surface(Dye(R.Tint,float(1.+.22*Relief+.065*Wear)),.1f)};
    });

    // Running stitch along the exposed turn. Each short thread spans a
    // single cloth edge, with both ends and flanks tucked into that face.
    constexpr int Seam=18;
    static_assert(Shirt[Seam].X==-25.66);
    for(int J=0;J<Sides;++J){
        int A=Start+Seam*Sides+J,B=Start+Seam*Sides+(J+1)%Sides;
        V Edge=M.Points[B]-M.Points[A];
        V Mid=M.Points[A]+.5*Edge;
        V N=(M.Normals[A]+M.Normals[B]).GetSafeNormal();
        V Across=(N^Edge).GetSafeNormal();
        double Tension=FMath::Sin(J*2.3);
        V Tip=Edge*(.35+.045*Tension)+Across*(.026*FMath::Sin(J*1.71));
        V Base=Mid-N*.02,Top=Mid+N*.046;
        Color Thread=Surface(Dye(0x96704c,float(1.+.08*Tension)),.1f);
        int K=M.Add(Base-Tip,N,Thread);
        M.Add(Base-Across*.085,N,Thread);
        M.Add(Base+Tip,N,Thread);
        M.Add(Base+Across*.085,N,Thread);
        M.Add(Top-Tip*.51,N,Thread);
        M.Add(Top+Tip*.51,N,Thread);
        M.Face(K,K+1,K+4); M.Face(K+1,K+5,K+4); M.Face(K+1,K+2,K+5);
        M.Face(K+2,K+3,K+5); M.Face(K+3,K+4,K+5); M.Face(K+3,K,K+4);
    }
}
}
