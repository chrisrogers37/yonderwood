#include "LivingCanopy.h"
#include "Clay.h"
#include "RainShelter.h"
#include "Dom/JsonObject.h"
#include "Materials/MaterialInterface.h"

namespace Farm
{
namespace
{
V Offset(Canopy::Point3 P){return V(P.X,P.Y,P.Z);}

FTransform ToLand(const Places::Frame& Pose)
{
    return FTransform(FRotator(0,Pose.Yaw,0),V(Pose.Origin.X,Pose.Origin.Y,Pose.Origin.Z));
}

// Both layers share the existing two-sided wind material. Actual folded
// normals catch the sun differently across the ridge. Keep some bounce
// in the underside pigment. The twig holds the first vertex stationary.
void AddSpray(Clay& Mesh,const Canopy::Spray& S,double Flex,double Scale,
              const FTransform& Pose,bool BuildFaces,const FTransform& SitePose)
{
    // Sample once when building a spray. Alpha stays zero at the twig.
    const V Tip=SitePose.TransformPosition(Offset(S.Tip));
    const auto Fold=Canopy::Fold(S,Flex*RainShelter::Exposure(Tip.X,Tip.Y,Tip.Z),Scale);
    const int32 First=Mesh.Points.Num();
    const Color Tint=Dye(S.Tint);
    for(const auto& P:Fold){
        Mesh.Points.Add(Pose.TransformPosition(Offset(P.Position)));
        Mesh.Colors.Add(Surface(Tint*float(P.Light),float(P.Weight)));
    }
    if(!BuildFaces)return;
    Mesh.Normals.AddZeroed(7);
    for(const auto& Face:Canopy::Faces){
        int32 A=First+Face[0],B=First+Face[1],C=First+Face[2];
        const V Normal=((Mesh.Points[B]-Mesh.Points[A])^(Mesh.Points[C]-Mesh.Points[A])).GetSafeNormal();
        Mesh.Normals[A]+=Normal;
        Mesh.Normals[B]+=Normal;
        Mesh.Normals[C]+=Normal;
        Mesh.Face(A,B,C);
    }
    for(int32 I=First;I<Mesh.Points.Num();++I)
        Mesh.Normals[I]=Mesh.Normals[I].GetSafeNormal(UE_SMALL_NUMBER,V::UpVector);
}
}

void LivingCanopy::Plant(Clay& Wood,Clay& Leaves,const Canopy::Site& Site)
{
    check(!Site.Id.empty() && Site.Pose.Valid());
    const FTransform Pose=ToLand(Site.Pose);
    const int32 BarkStart=Wood.Points.Num(),BarkFaces=Wood.Indices.Num();
    const int32 LeafStart=Leaves.Points.Num(),LeafFaces=Leaves.Indices.Num();
    const Color Bark=Dye(Site.Shape.Kind==Canopy::Species::Willow?0x624e39:0x694b34);
    Canopy::Crown(Site.Shape,Site.Seed(),Site.Fork,[&](const Canopy::Branch& B){
        Wood.Rod(Pose.TransformPosition(Offset(B.From)),Pose.TransformPosition(Offset(B.To)),
                 B.StartRadius,B.EndRadius,Bark,5);
    },[&](const Canopy::Spray& S){
        if(!S.Fine)AddSpray(Leaves,S,Site.Shape.Flex,1.,Pose,true,Pose);
    });
    Permanent.WoodVertices+=Wood.Points.Num()-BarkStart;
    Permanent.WoodTriangles+=(Wood.Indices.Num()-BarkFaces)/3;
    Permanent.LeafVertices+=Leaves.Points.Num()-LeafStart;
    Permanent.LeafTriangles+=(Leaves.Indices.Num()-LeafFaces)/3;
    Trees.emplace_back().Site=Site;
}

void LivingCanopy::Bind(USceneComponent* Parent,UMaterialInterface* Wind)
{
    Retire();
    Ground=Parent;
    Foliage=Wind;
}

void LivingCanopy::Tree::Release()
{
    if(auto* Mesh=Tips.Get())Mesh->DestroyComponent();
    Tips.Reset();
    Sprays.Empty();
    Level=0;
}

void LivingCanopy::Tree::Show(int32 Next,USceneComponent* Parent,UMaterialInterface* Wind)
{
    if(Next==0){
        Release();
        return;
    }
    auto* Mesh=Tips.Get();
    if(!Mesh){
        Sprays.Reset();
        Canopy::Crown(Site.Shape,Site.Seed(),Site.Fork,[](const Canopy::Branch&){},
            [&](const Canopy::Spray& S){if(S.Fine)Sprays.Add(S);});
    }
    // Only the near sprays are uploaded, and only when the distance band
    // changes. Never replace trunk geometry or update a collision body.
    Clay Leaves;
    Leaves.Points.Reserve(Sprays.Num()*7);
    Leaves.Colors.Reserve(Sprays.Num()*7);
    const double Scale=Canopy::Growth(Next);
    const FTransform SitePose=ToLand(Site.Pose);
    for(const auto& S:Sprays)
        AddSpray(Leaves,S,Site.Shape.Flex,Scale,FTransform::Identity,!Mesh,SitePose);
    if(Mesh)
        Mesh->UpdateMeshSection_LinearColor(0,Leaves.Points,{},{},Leaves.Colors,{},false);
    else{
        Mesh=Leaves.Mount(Parent->GetOwner(),Wind,Parent,false);
        Mesh->SetRelativeTransform(ToLand(Site.Pose));
        Tips=Mesh;
    }
    Level=Next;
}

void LivingCanopy::Update(const FVector& View)
{
    auto* Parent=Ground.Get();
    auto* Wind=Foliage.Get();
    if(!Parent||!Wind){
        Retire();
        return;
    }
    const V Local=Parent->GetComponentTransform().InverseTransformPosition(View);
    for(auto& Item:Trees){
        const auto& Base=Item.Site.Pose.Origin;
        const double Distance=FVector2D(Local.X-Base.X,Local.Y-Base.Y).Size();
        const int32 Next=Canopy::DetailLevel(Distance,Item.Level);
        if(Next!=Item.Level || (Next && !Item.Tips.IsValid()))Item.Show(Next,Parent,Wind);
    }
}

void LivingCanopy::Retire()
{
    for(auto& Item:Trees)if(Item.Level)Item.Release();
}

CanopyCounts LivingCanopy::Counts() const
{
    auto Result=Permanent;
    Result.Trees=static_cast<int32>(Trees.size());
    // Actual CPU array allocations for the owner and live section buffers.
    // Shared batches, ID strings, object overhead and GPU storage are excluded.
    Result.Bytes=Trees.capacity()*sizeof(Tree);
    for(const auto& Item:Trees){
        Result.Bytes+=Item.Sprays.GetAllocatedSize();
        if(auto* Mesh=Item.Tips.Get()){
            ++Result.Components;
            if(const auto* Section=Mesh->GetProcMeshSection(0)){
                Result.Vertices+=Section->ProcVertexBuffer.Num();
                Result.Triangles+=Section->ProcIndexBuffer.Num()/3;
                Result.Bytes+=Section->ProcVertexBuffer.GetAllocatedSize()+Section->ProcIndexBuffer.GetAllocatedSize();
            }
        }
    }
    return Result;
}

void LivingCanopy::Record(FJsonObject& State) const
{
    const auto Total=Counts();
    State.SetNumberField(TEXT("canopy_tips"),Total.Components);
    State.SetNumberField(TEXT("canopy_vertices"),Total.Vertices);
    State.SetNumberField(TEXT("canopy_triangles"),Total.Triangles);
    State.SetNumberField(TEXT("canopy_owner_bytes"),Total.Bytes);
    State.SetNumberField(TEXT("canopy_wood_vertices"),Total.WoodVertices);
    State.SetNumberField(TEXT("canopy_wood_triangles"),Total.WoodTriangles);
    State.SetNumberField(TEXT("canopy_leaf_vertices"),Total.LeafVertices);
    State.SetNumberField(TEXT("canopy_leaf_triangles"),Total.LeafTriangles);
    auto Sites=MakeShared<FJsonObject>();
    for(const auto& Item:Trees){
        const auto& Site=Item.Site;
        auto Data=MakeShared<FJsonObject>();
        Data->SetNumberField(TEXT("x"),Site.Pose.Origin.X);
        Data->SetNumberField(TEXT("y"),Site.Pose.Origin.Y);
        Data->SetNumberField(TEXT("z"),Site.Pose.Origin.Z);
        Data->SetNumberField(TEXT("height"),Site.Shape.Height);
        Data->SetNumberField(TEXT("level"),Item.Level);
        auto* Mesh=Item.Tips.Get();
        const auto* Section=Mesh ? Mesh->GetProcMeshSection(0) : nullptr;
        Data->SetNumberField(TEXT("vertices"),Section ? Section->ProcVertexBuffer.Num() : 0);
        Sites->SetObjectField(UTF8_TO_TCHAR(Site.Id.c_str()),Data);
    }
    State.SetObjectField(TEXT("canopy_sites"),Sites);
}
}
