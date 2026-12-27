#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

namespace Farm
{
using V = FVector;
using Color = FLinearColor;
inline Color Dye(uint32 Hex, float Gain=1)
{
    Color C = Color::FromSRGBColor(FColor(Hex>>16,(Hex>>8)&255,Hex&255));
    C.R *= Gain; C.G *= Gain; C.B *= Gain;
    return C;
}

// M_Craft uses vertex alpha for the material family. Animated foliage
// instead uses alpha as a displacement weight and never opts into joinery.
inline Color Surface(Color C,float Family){C.A=Family;return C;}
inline Color Lumber(Color C,V Axis){
    V D=Axis.GetAbs();
    return Surface(C,D.Z>=D.Y&&D.Z>=D.X?.3f:D.Y>D.X?.2f:.1f);
}

// A batch of original scenery. Dimensions in cm, centered at the component origin.
struct Clay
{
    bool Joinery=false;
    TArray<V> Points, Normals;
    TArray<int32> Indices;
    TArray<Color> Colors;
    int32 Add(V P, V N, Color C)
    {
        Points.Add(P); Normals.Add(N); return Colors.Add(C);
    }
    void Face(int32 A,int32 B,int32 C) { Indices.Add(A); Indices.Add(C); Indices.Add(B); }
    void Tri(V A,V B,V C,Color Tint)
    {
        V N=((B-A)^(C-A)).GetSafeNormal();
        int I=Add(A,N,Tint); Add(B,N,Tint); Add(C,N,Tint); Face(I,I+1,I+2);
    }
    void Quad(V A,V B,V C,V D,Color Tint)
    {
        V N=((B-A)^(D-A)).GetSafeNormal();
        int I=Add(A,N,Tint); Add(B,N,Tint); Add(C,N,Tint); Add(D,N,Tint);
        Face(I,I+1,I+2); Face(I,I+2,I+3);
    }
    void Box(V P,V Size,Color C,FRotator R=FRotator::ZeroRotator)
    {
        if(Joinery&&C.A>.99f)C=Lumber(C,Size);
        V X=R.RotateVector(V(Size.X/2,0,0)),Y=R.RotateVector(V(0,Size.Y/2,0)),Z=R.RotateVector(V(0,0,Size.Z/2));
        auto Side=[&](V A,V B,V N){
            Quad(P+N-A-B,P+N+A-B,P+N+A+B,P+N-A+B,C);
            Quad(P-N-A-B,P-N-A+B,P-N+A+B,P-N+A-B,C);
        };
        Side(X,Y,Z); Side(Y,Z,X); Side(Z,X,Y);
    }
    void Rod(V A,V B,double R,double End,Color C,int Sides=8)
    {
        if(Joinery&&C.A>.99f)C=Lumber(C,B-A);
        V Axis=(B-A).GetSafeNormal(), U, W;
        if(Axis.IsNearlyZero())return;
        Axis.FindBestAxisVectors(U,W); W=Axis^U;
        auto Around=[&](double T){return U*FMath::Cos(T)+W*FMath::Sin(T);};
        V D=U;
        for(int I=1;I<=Sides;++I)
        {
            V E=Around(2*UE_PI*I/Sides);
            Quad(A+D*R,A+E*R,B+E*End,B+D*End,C);
            if(End>0) Tri(B,B+D*End,B+E*End,C);
            Tri(A,A+E*R,A+D*R,C);
            D=E;
        }
    }
    void Egg(V P,V Radius,Color C,int Sides=10,int Rows=6,FRotator R=FRotator::ZeroRotator)
    {
        int Base=Points.Num();
        for(int I=0;I<=Rows;++I)
        {
            double T=UE_PI*(double(I)/Rows-0.5);
            for(int J=0;J<Sides;++J)
            {
                double A=2*UE_PI*J/Sides;
                V D(FMath::Cos(T)*FMath::Cos(A),FMath::Cos(T)*FMath::Sin(A),FMath::Sin(T));
                Add(P+R.RotateVector(D*Radius),R.RotateVector((D/Radius).GetSafeNormal()),C);
                if(I==0)continue;
                int B=Base+(I-1)*Sides+J, E=Base+(I-1)*Sides+(J+1)%Sides;
                Face(B,E,E+Sides); Face(B,E+Sides,B+Sides);
            }
        }
    }
    // M_Detail samples a local projection in centimetres so it follows the
    // hands. Vertex alpha separates woven linen, food and skin.
    void Finish(float Family,int First=0)
    {
        for(int I=First;I<Colors.Num();++I)Colors[I].A=Family;
    }
    UProceduralMeshComponent* Mount(AActor* Owner,UMaterialInterface* Material,USceneComponent* Parent=nullptr,bool Shadow=true,bool LocalUV=false)
    {
        auto* M=NewObject<UProceduralMeshComponent>(Owner);
        M->SetupAttachment(Parent?Parent:Owner->GetRootComponent());
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCanEverAffectNavigation(false);
        M->SetCastShadow(Shadow);
        M->SetMaterial(0,Material);
        TArray<FVector2D> UV;
        if(LocalUV){
            UV.Reserve(Points.Num());
            for(V P:Points)UV.Emplace(P.X-.75*P.Z,P.Y+.66*P.Z+.18*P.X);
        }
        M->CreateMeshSection_LinearColor(0,Points,Indices,Normals,UV,Colors,{},false,false);
        M->RegisterComponent();
        return M;
    }
};

void Raspberry(Clay& Mesh,V Center,double Radius,uint32 Tint,FRotator Rotation);
}
