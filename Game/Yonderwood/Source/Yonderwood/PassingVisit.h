#pragma once

namespace Farm
{
// A passer-by can linger without the greeting or flight starting over.
// Re-arm only after leaving the wider radius. No dependence on story time.
struct PassingVisit
{
    bool Ready=true;
    double Age=-1;

    double Advance(double Dt,double Distance,double Near,double Far,double Duration)
    {
        if(Dt<=0.)return Age;
        if(Distance>=Far)Ready=true;
        if(Age>=0.){
            Age+=Dt;
            if(Age>=Duration)Age=-1;
        }
        if(Age<0 && Distance<=Near && Ready){
            Ready=false;
            Age=0;
        }
        return Age;
    }
};
}
