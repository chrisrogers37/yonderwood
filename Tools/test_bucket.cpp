#include "../Game/Yonderwood/Source/Yonderwood/BucketMotion.h"
#include <cassert>

using Farm::BucketMotion;

static void LiftAndDraw()
{
    assert(BucketMotion::Reach(95.,48.)==1.);
    assert(BucketMotion::Reach(95.,-1.)==0.);
    assert(BucketMotion::Reach(205.,60.)==0.);
    assert(BucketMotion::Reach(177.5,6.)==.25);
    BucketMotion Bucket;
    assert(!Bucket.Active(0.)&&!Bucket.Busy(0.));
    Bucket.Pickup(10.);
    assert(!Bucket.Active(9.)&&Bucket.Active(10.)&&!Bucket.Busy(10.));
    auto Begin=Bucket.At(10.,false);
    auto Grip=Bucket.At(10.2,false);
    assert(Begin.Curl==0.&&Begin.Lower==1.);
    assert(Grip.Curl==1.&&Grip.Lower>0.&&Grip.Lower<1.);
    assert(Bucket.At(10.45,false).Settle>.9);
    assert(!Bucket.Active(10.62)&&Bucket.At(10.62,false).Settle==0.);

    // Contents change instantly in the outing. On screen the water
    // appears during the dip and stays full as the bucket comes back.
    Bucket.Draw(12.);
    assert(Bucket.At(12.,true).Water==0.);
    const auto Dip=Bucket.At(12.4,true);
    assert(Dip.Dip==1.&&Dip.Water>0.&&Dip.Water<1.&&Dip.Stream==0.);
    assert(Bucket.At(12.4,true).Water==Dip.Water);
    assert(Bucket.At(12.7,true).Water==1.&&Bucket.At(12.7,true).Dip<1.);
    assert(!Bucket.Active(13.)&&Bucket.At(13.,true).Water==1.);
}

static void PourAcrossYards()
{
    BucketMotion Bucket;
    Bucket.Pour(5.,1,0);
    assert(Bucket.Home==0&&Bucket.Trough==1&&Bucket.Busy(5.));
    double Remaining=1.;
    for(int I=0;I<126;++I){
        const auto F=Bucket.At(5.+I*.01,false);
        assert(F.Water>=0.&&F.Water<=Remaining);
        Remaining=F.Water;
        if(F.Stream>0.)assert(F.Tip>0.&&F.Lift==1.&&F.Curl==1.);
        if(F.Curl<1.)assert(F.Water==0.&&F.Stream==0.&&F.Lower>0.);
    }
    assert(Bucket.At(5.4,false).Stream>.5&&Bucket.At(5.7,false).Tip==1.);
    assert(Bucket.At(6.25,false).Lower>.99&&Remaining==0.);
    assert(!Bucket.Busy(6.26)&&!Bucket.Active(6.26));
    Bucket.Pickup(7.);
    assert(Bucket.Home<0&&Bucket.Trough<0&&!Bucket.Busy(7.));
}

int main()
{
    LiftAndDraw();
    PourAcrossYards();
    for(bool Full:{false,true}){
        BucketMotion Bucket;
        Bucket.Return(2.,Full,1);
        assert(Bucket.Busy(2.)&&Bucket.Home==1&&Bucket.Trough<0);
        const auto Release=Bucket.At(2.5,false);
        assert(Release.Lower==1.&&Release.Curl<1.&&Release.Stream==0.);
        assert(Release.Water==(Full?1.:0.));
        assert(!Bucket.Busy(2.56)&&Bucket.At(2.56,false).Water==0.);
        Bucket.Pour(3.,0,1);
        Bucket={};
        assert(!Bucket.Busy(3.5)&&Bucket.At(3.5,false).Stream==0.);
    }
}
