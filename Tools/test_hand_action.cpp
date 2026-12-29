#include "../Game/Yonderwood/Source/Yonderwood/HandAction.h"
#include <cassert>
#include <initializer_list>

int main()
{
    using namespace Farm;
    for(auto kind:{Handling::Take,Handling::Return,Handling::Set,Handling::Latch,Handling::Harvest}){
        for(double dt:{1./120,1./60,1./30,.08}){
            HandAction hand;
            assert(hand.Start(kind,1,2));
            assert(!hand.Start(Handling::Take,0));
            assert(!hand.Advance(hand.Contact()-.001,false));
            assert(!hand.Advance(0,false));
            assert(!hand.Advance(dt,true)&&!hand.Busy());
            assert(hand.Start(kind,0,3));
            int changes=0;
            for(int i=0;i<300;++i){
                if(hand.Advance(dt,false)){
                    assert(hand.Age>=hand.Contact()&&hand.Age<hand.Contact()+dt+.00001);
                    assert(hand.Index==0&&hand.Destination==3&&hand.Committed);
                    assert(!hand.Start(kind,1));
                    ++changes;
                }
            }
            assert(changes==1&&!hand.Busy());
            assert(hand.Start(kind,1)&&hand.Advance(hand.Contact(),false));
            const bool settling=hand.Bowl();
            assert(!hand.Advance(dt,true)&&hand.Busy()==settling);
            for(int i=0;i<150;++i)assert(!hand.Advance(dt,true));
            assert(!hand.Busy());
        }
    }
}
