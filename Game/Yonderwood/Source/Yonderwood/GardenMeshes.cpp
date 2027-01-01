#include "GardenMeshes.h"
#include "Garden.h"
#include "ProceduralMeshComponent.h"

void FGardenMeshes::Prepare()
{
    Rows.Reset();
    Rows.SetNum(Farm::Garden::Rows);
    for(auto& Crop:Crops)Crop=FGardenCropMeshes{};
    for(auto& Crumb:Crumbs)Crumb=nullptr;
    Basket=nullptr;
}

bool FGardenMeshes::IsComplete() const
{
    if(Rows.Num()!=Farm::Garden::Rows)return false;

    // Construction only. A skipped CreateMeshSection can leave an empty slot
    // even when the final section count is right.
    TSet<UProceduralMeshComponent*> Seen;
    auto Accept=[&Seen](UProceduralMeshComponent* Mesh,int Sections=1){
        if(!IsValid(Mesh)||!Mesh->IsRegistered()||Mesh->GetNumSections()!=Sections)return false;
        bool Duplicate=false;
        Seen.Add(Mesh,&Duplicate);
        if(Duplicate)return false;
        for(int I=0;I<Sections;++I){
            const auto* Section=Mesh->GetProcMeshSection(I);
            if(!Section||Section->ProcIndexBuffer.IsEmpty())return false;
        }
        return true;
    };

    for(const auto& Row:Rows){
        constexpr int Paired=2*Farm::Garden::Columns;
        if(!Accept(Row.Soil.Get(),Paired)||!Accept(Row.Sprouts.Get())||!Accept(Row.Roots.Get(),Paired))return false;
    }
    for(const auto& Crop:Crops){
        if(!Accept(Crop.Bulb.Get())||!Accept(Crop.Stem.Get())||!Accept(Crop.Picked.Get()))return false;
    }
    for(const auto& Crumb:Crumbs)if(!Accept(Crumb.Get()))return false;
    return Accept(Basket.Get());
}
