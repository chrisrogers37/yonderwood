#include "../Game/Yonderwood/Source/Yonderwood/CottageObjects.h"
#include <cassert>

int main()
{
    using namespace Farm;
    CottageObjects h;
    assert(h.Lamp==1 && !h.Lid && !h.Sitting && !h.Seat && h.BrushAge>=5);
    assert(h.Slide() && !h.Slide());
    h.Advance(.24);
    assert(h.Lamp>0 && h.Lamp<1 && !h.Lid);
    double lamp=h.Lamp;
    h.Advance(0);
    assert(h.Lamp==lamp);
    h.Advance(1);
    assert(!h.Lamp && h.OpenTin() && !h.OpenTin());
    h.Advance(.35);
    assert(h.Lid>0 && h.Lid<1);
    h.Advance(.8);
    assert(h.Lid==1 && !h.Lamp && h.Brush() && !h.Brush());
    h.Advance(.22);
    assert(h.BrushAge==.22 && !h.Brush());
    h.Advance(2);
    assert(!h.Brush());
    h.Advance(12);
    assert(h.BrushAge==10 && h.Brush());
    h.Advance(10);
    assert(h.Sit() && !h.Sit());
    h.Advance(.4);
    assert(h.Seat>0 && h.Seat<1 && h.Sitting);
    h.Leave();
    assert(!h.Sitting && !h.Sit());
    h.Advance(1);
    assert(!h.Seat && h.Lid==1 && !h.Lamp);
    assert(h.Sit());
    h.Advance(1);
    assert(h.Seat==1 && !h.Slide() && !h.OpenTin() && !h.Brush());
    h.Leave();
    h.Advance(.6);
    assert(h.Slide());
    h.Advance(1);
    assert(h.OpenTin());
    h.Advance(1);
    assert(!h.Lid && h.Lamp==1);
    h=CottageObjects{};
    assert(!h.TinOpen && h.Lit && !h.Sitting);
}
