#pragma once
#include "Garden.h"
#include "HandAction.h"

namespace Farm
{
// One per walker. New root meshes start fully visible. Restore the old
// binding before replacing it, even when the same pull will continue.
class GardenSelection
{
    int Row=-1, Section=-1;

public:
    template<class SetVisible>
    void Restore(SetVisible&& Show)
    {
        if(Row<0)return;
        Show(Row,Section,true);
        Row=Section=-1;
    }

    template<class SetVisible>
    void Update(const Garden& Plot,const HandAction& Gesture,SetVisible&& Show)
    {
        const int R=Gesture.Index, S=Gesture.Destination;
        const bool Pull=Gesture.Kind==Handling::Harvest &&
            R>=0 && R<Garden::Rows && S>=0 && S<2*Garden::Columns &&
            Plot.Beds[R]==Crop::Ripe;
        if(Pull && Row==R && Section==S)return;
        Restore(Show);
        if(Pull){
            Show(R,S,false);
            Row=R;
            Section=S;
        }
    }
};
}
