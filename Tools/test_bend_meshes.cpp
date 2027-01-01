#include "../Game/Yonderwood/Source/Yonderwood/BendMeshes.h"
#include <cassert>

namespace
{
using namespace Farm::Bend;
struct Fake
{
    static inline int Allocations, Releases;
    static inline bool GameThread=true;
    static bool Allowed(){return GameThread;}
    MeshReading Reading{};
    bool Hold=false;
    MeshReading Read()const{return Reading;}
    void Show(int size, Fake*& out)
    {
        out=this;
        if(!Reading.Identity)++Allocations;
        Reading={this,size>0,size,false};
    }
    void Retire(){if(!Hold)Reading={this,false,0,false};}
    void Release(){if(Reading.Identity)++Releases; Reading={};}
};
}

int main()
{
    Fake* first=nullptr;
    Fake* slot=nullptr;
    MeshPool<Fake> pool;
    assert(!pool.Put(-1,0,12,slot) && !pool.Put(0,-1,12,slot));
    assert(!pool.Put(2,0,12,slot) && !pool.Put(1,4,12,slot));
    assert(!pool.Drop(0,4) && !pool.Drop(0,0) && !slot);
    Fake::GameThread=false;
    assert(!pool.Put(0,0,12,slot) && !slot);
    Fake::GameThread=true;
    assert(!pool.Put(0,0,0,slot) && !pool.Audit().Stale);
    assert(pool.Put(0,0,11,first) && !pool.Put(0,0,22,slot));
    assert(pool.Audit().Vertices[0]==11);
    Fake::GameThread=false;
    assert(!pool.Drop(0,0));
    Fake::GameThread=true;
    assert(pool.Put(1,0,22,slot));
    slot->Reading.Identity=first;
    assert(pool.Audit().Duplicates==1);
    slot->Reading.Identity=slot;
    first->Reading.Invalid=true;
    assert(pool.Audit().Stale==1);
    first->Reading.Invalid=false;
    first->Hold=true;
    assert(!pool.Drop(0,0) && pool.Audit().Live[0]==1);
    first->Hold=false;
    first->Reading.Registered=false;
    assert(pool.Audit().Stale==1 && pool.Audit().Live[0]==0);
    first->Reading.Registered=true;
    assert(pool.Drop(0,0) && !first->Read().Registered && first->Read().Vertices==0);
    assert(!pool.Drop(0,0));
    first->Reading.Vertices=1;
    assert(pool.Audit().Stale==1 && !pool.Put(0,0,12,slot));
    first->Reading.Vertices=0;
    assert(pool.Drop(1,0));

    for(int leg=0;leg<40;++leg)
    {
        int owner=leg%2;
        for(int part=0;part<4;++part)assert(pool.Put(owner,part,100+leg,slot));
        auto audit=pool.Audit();
        assert(audit.Live[owner]==4 && audit.Live[1-owner]==0);
        assert(audit.Vertices[owner]==4*(100+leg) && audit.Vertices[1-owner]==0);
        assert(audit.Pool[owner]==4 && !audit.Stale && !audit.Duplicates);
        for(int part=0;part<4;++part)assert(pool.Drop(owner,part));
    }
    assert(Fake::Allocations==8);
    assert(pool.Put(0,0,17,slot) && slot==first);
    pool.Clear();
    pool.Clear();
    assert(Fake::Releases==8 && !pool.Audit().Pool[0] && !pool.Audit().Pool[1]);
}
