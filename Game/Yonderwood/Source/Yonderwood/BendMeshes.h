#pragma once

#if defined(WITH_ENGINE) && WITH_ENGINE
#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"
#include "Clay.h"
#endif

namespace Farm::Bend
{
struct MeshReading
{
    const void* Identity=nullptr;
    bool Registered=false;
    int Vertices=0;
    bool Invalid=false;
};

struct MeshAudit
{
    int Live[2]{}, Vertices[2]{}, Pool[2]{};
    int Stale=0, Duplicates=0;
};

// One component per bound detail slot, never a pool of game objects.
// Read actual registrations separately from the expected active geometry.
template<class Slot>
class MeshPool
{
    struct Entry
    {
        Slot Mesh;
        int Expected=0;
    };
    Entry Entries[2][4]{};

    static bool Valid(int owner,int part)
    {
        return owner>=0 && owner<2 && part>=0 && part<4;
    }

public:
    MeshPool()=default;
    MeshPool(const MeshPool&)=delete;
    MeshPool& operator=(const MeshPool&)=delete;

    template<class... Args>
    bool Put(int owner,int part,Args&&... args)
    {
        if(!Slot::Allowed() || !Valid(owner,part))return false;
        auto& entry=Entries[owner][part];
        const auto before=entry.Mesh.Read();
        if(entry.Expected || before.Registered || before.Vertices || before.Invalid)return false;
        entry.Mesh.Show(args...);
        const auto after=entry.Mesh.Read();
        if(!after.Identity || !after.Registered || after.Vertices<=0 || after.Invalid)
        {
            entry.Mesh.Retire();
            return false;
        }
        entry.Expected=after.Vertices;
        return true;
    }

    bool Drop(int owner,int part)
    {
        if(!Slot::Allowed() || !Valid(owner,part))return false;
        auto& entry=Entries[owner][part];
        if(!entry.Expected)return false;
        entry.Mesh.Retire();
        const auto after=entry.Mesh.Read();
        if(!after.Identity || after.Registered || after.Vertices || after.Invalid)return false;
        entry.Expected=0;
        return true;
    }

    MeshAudit Audit()const
    {
        MeshAudit audit;
        if(!Slot::Allowed()){++audit.Stale;return audit;}
        const void* seen[8]{};
        int count=0;
        for(int owner=0;owner<2;++owner)
            for(const auto& entry:Entries[owner])
            {
                const auto r=entry.Mesh.Read();
                if(r.Invalid || r.Registered!=(entry.Expected>0) || r.Vertices!=entry.Expected ||
                   (!r.Identity && entry.Expected))++audit.Stale;
                if(!r.Identity)continue;
                ++audit.Pool[owner];
                for(int i=0;i<count;++i)
                    if(seen[i]==r.Identity){++audit.Duplicates;break;}
                seen[count++]=r.Identity;
                if(!r.Registered)continue;
                ++audit.Live[owner];
                audit.Vertices[owner]+=r.Vertices;
            }
        return audit;
    }

    // EndPlay also releases attached components owned by the landscape actor.
    void Clear()
    {
        if(!Slot::Allowed())return;
        for(auto& group:Entries)
            for(auto& entry:group)
            {
                entry.Mesh.Release();
                entry.Expected=0;
            }
    }
};

#if defined(WITH_ENGINE) && WITH_ENGINE
struct DetailMesh
{
    TStrongObjectPtr<UProceduralMeshComponent> Component;
    static bool Allowed(){return IsInGameThread();}
    static FName Tag(){static const FName Name(TEXT("BendDetail"));return Name;}

    MeshReading Read()const
    {
        auto* m=Component.Get();
        if(!m)return {};
        if(!IsValid(m))return {m,false,0,true};
        const bool registered=m->IsRegistered();
        auto* section=m->GetProcMeshSection(0);
        const int vertices=section?section->ProcVertexBuffer.Num():0;
        const bool invalid=!m->ComponentHasTag(Tag()) || !IsValid(m->GetOwner()) ||
            !IsValid(m->GetAttachParent()) || m->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
            (registered ? m->GetNumSections()!=1 || !section || !section->bSectionVisible ||
                section->bEnableCollision || vertices<3 || section->ProcIndexBuffer.Num()<3 ||
                section->ProcIndexBuffer.Num()%3!=0 || !m->IsVisible() ||
                m->GetOwner()->IsHidden() || !IsValid(m->GetMaterial(0))
                : m->GetNumSections()!=0);
        return {m,registered,vertices,invalid};
    }

    void Show(AActor* actor,USceneComponent* land,UMaterialInterface* material,Clay& art)
    {
        if(!IsValid(actor) || !IsValid(land) || land->GetOwner()!=actor || !land->IsRegistered() ||
           !IsValid(material) || art.Points.Num()<3 || art.Indices.Num()<3 || art.Indices.Num()%3)return;
        if(!Component.Get())
        {
            auto* m=art.Mount(actor,material,land);
            m->ComponentTags.AddUnique(Tag());
            Component.Reset(m);
            return;
        }
        auto* m=Component.Get();
        if(m->GetOwner()!=actor || m->GetAttachParent()!=land)return;
        m->SetMaterial(0,material);
        m->CreateMeshSection_LinearColor(0,art.Points,art.Indices,art.Normals,{},art.Colors,{},false,false);
        m->RegisterComponent();
    }

    void Retire()
    {
        auto* m=Component.Get();
        if(!IsValid(m))return;
        if(m->IsRegistered())m->UnregisterComponent();
        m->ClearAllMeshSections();
    }

    void Release()
    {
        auto* m=Component.Get();
        if(IsValid(m))m->DestroyComponent();
        Component.Reset();
    }
};

class Meshes : public MeshPool<DetailMesh>
{
public:
    bool Put(int owner,int part,AActor* actor,USceneComponent* land,UMaterialInterface* material,Clay& art)
    {
        return MeshPool<DetailMesh>::Put(owner,part,actor,land,material,art);
    }
};
#endif
}
