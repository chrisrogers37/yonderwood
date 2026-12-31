#include "../Game/Yonderwood/Source/Yonderwood/BucketMotion.h"
#include <cassert>
#include <cmath>

using Farm::BucketMotion;

static void ReachThenLift()
{
    BucketMotion Bucket;
    Bucket.Pickup(0.);
    auto Prev=Bucket.At(0.,false);
    for(int I=1;I<=620;++I){
        const double Now=I*.001;
        const auto F=Bucket.At(Now,false);
        assert(F.Approach>=Prev.Approach&&F.Curl>=Prev.Curl&&F.Ground<=Prev.Ground);
        if(F.Approach<1.)assert(F.Curl==0.);
        if(F.Curl<1.)assert(F.Ground==1.&&F.Settle==0.);
        if(I<=270)assert(F.Ground==1.&&F.Settle==0.);
        // Repeating a paused frame cannot advance the arm or the mesh.
        const auto Paused=Bucket.At(Now,false);
        assert(F.Approach==Paused.Approach&&F.Curl==Paused.Curl&&F.Ground==Paused.Ground);
        Prev=F;
    }
    assert(Prev.Ground==0.&&Prev.Curl==1.&&Prev.Settle==0.);

    // At 30 Hz the two yard depths and a closer approach should give the
    // same eased screen travel and apparent change in size. The grip is
    // centred on the ground and comes to rest 26 cm right at 60 cm depth.
    for(double Depth:{90.,195.,215.}){
        double Progress=0.;
        for(int I=0;I<=19;++I){
            const auto F=Bucket.At(I/30.,false);
            const double U=F.PickupBlend(Depth,60.);
            const double X=Depth*(1.-U)+60.*U;
            const double Scale=1.-.25*U;
            const double Screen=(26.*U/X)/(26./60.);
            const double Size=(Scale/X-1./Depth)/(.75/60.-1./Depth);
            assert(std::abs(Size-Screen)<1.e-10);
            assert(Screen>=Progress&&Screen-Progress<.145);
            if(I<=8)assert(U==0.&&Scale==1.);
            if(I>=9&&I<19)assert(Screen>Progress&&F.Curl==1.);
            if(I==19)assert(U==1.&&Scale==.75);
            Progress=Screen;
        }
    }
}

static void OpenWrist()
{
    BucketMotion Bucket;
    Bucket.Pickup(0.);
    // The hand is still diagonal at the last open sample of the barn and
    // pasture walks. Reach the handle on the tap, finish turning as the
    // fingers start to close, and take the full load only afterwards.
    const auto Open=Bucket.At(3./30.,false);
    assert(Open.Approach>.85&&Open.Curl==0.);
    assert(Open.Wrist>.55&&Open.Wrist<.62);
    assert(Open.Extension>20.&&Open.Extension<=22.);
    const auto Tap=Bucket.At(.13,false);
    assert(Tap.Approach==1.&&Tap.Curl==0.&&Tap.Wrist<1.);
    const auto Aligned=Bucket.At(.18,false);
    assert(Aligned.Wrist==1.&&Aligned.Extension==0.&&Aligned.Curl<.5);
    for(int Rate:{30,60,120}){
        auto Prev=Bucket.At(0.,false);
        assert(Prev.Wrist==0.&&Prev.Extension==0.);
        for(int I=1;I<=Rate;++I){
            const double Now=double(I)/Rate;
            const auto F=Bucket.At(Now,false);
            assert(F.Wrist>=Prev.Wrist&&F.Wrist<=F.Approach);
            assert((F.Wrist-Prev.Wrist)*Rate<8.34);
            assert(F.Extension>=0.&&F.Extension<=22.);
            if(F.Curl>=.5)assert(F.Wrist==1.&&F.Extension==0.);
            const auto Paused=Bucket.At(Now,false);
            assert(Paused.Wrist==F.Wrist&&Paused.Extension==F.Extension);
            Prev=F;
        }
    }
}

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
    auto Repeat=Bucket;
    assert(Repeat.QueueWhileLifting(10.09)&&Repeat.ReturnQueued);
    assert(Repeat.At(10.16,false).Ground==1.);
    assert(!Repeat.QueueWhileLifting(10.63)&&Repeat.ReturnQueued);
    Repeat.Return(10.63,false,0);
    assert(!Repeat.ReturnQueued&&Repeat.Busy(10.64));
    auto Begin=Bucket.At(10.,false);
    auto Grip=Bucket.At(10.25,false);
    assert(Begin.Approach==0.&&Begin.Curl==0.&&Begin.Ground==1.);
    assert(Bucket.At(10.1,false).Curl==0.);
    assert(Grip.Curl==1.&&Grip.Ground==1.);
    assert(Bucket.At(10.4,false).Ground>0.&&Bucket.At(10.4,false).Ground<1.);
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
    for(int I=0;I*.01<Bucket.Duration();++I){
        const auto F=Bucket.At(5.+I*.01,false);
        assert(F.Water>=0.&&F.Water<=Remaining);
        Remaining=F.Water;
        if(F.Stream>0.)assert(F.Tip>0.&&F.Lift==1.&&F.Curl==1.);
        if(F.Curl<1.)assert(F.Water==0.&&F.Stream==0.&&F.Ground==1.);
    }
    assert(Bucket.At(5.4,false).Stream>.5&&Bucket.At(5.7,false).Tip==1.);
    assert(Bucket.At(6.55,false).Ground==1.&&Remaining==0.);
    assert(!Bucket.Busy(6.90)&&!Bucket.Active(6.90));
    Bucket.Pickup(7.);
    assert(Bucket.Home<0&&Bucket.Trough<0&&!Bucket.Busy(7.));
}

static void FollowTheWater(int Home,int Trough)
{
    BucketMotion Bucket;
    Bucket.Pour(10.,Trough,Home);
    assert(Bucket.Home==Home&&Bucket.Trough==Trough);
    assert(Bucket.Fill(9.)==0.&&Bucket.Fill(10.44)==0.);
    const auto Airborne=Bucket.At(10.4,true);
    assert(Airborne.Stream>0.&&Airborne.Head>0.&&Airborne.Head<1.);
    assert(Bucket.Fill(10.46)>0.&&Bucket.Fill(10.92)==1.);
    double Level=0.;
    for(int I=0;I*.001<Bucket.Duration();++I){
        const double Now=10.+I*.001;
        const auto F=Bucket.At(Now,true);
        const double Fill=Bucket.Fill(Now);
        assert(Fill>=Level&&Fill<=1.&&Fill+F.Water<=1.000001);
        assert(Fill==Bucket.Fill(Now)&&Bucket.At(Now,true).Water==F.Water);
        if(I>120)assert(std::abs(Fill+Bucket.At(Now-.12,true).Water-1.)<1e-10);
        if(Fill>0.&&Fill<1.)assert(F.Head==1.&&F.Stream>0.);
        if(F.Stream>0.)assert(F.Tail>=0.&&F.Tail<F.Head&&F.Head<=1.&&F.Support==1.);
        if(F.Tip>.1)assert(F.Support==1.);
        if(I<1150)assert(F.Ground==0.&&F.Curl==1.&&F.Approach==1.);
        if(I>=800){
            const double Drop=Bucket.At(Now-.001,true).HandleHeight()-F.HandleHeight();
            assert(Drop>=0.&&Drop<.22); // at most 220 cm/s on the way down
        }
        Level=Fill;
    }
    const auto LastDrops=Bucket.At(10.85,true);
    assert(LastDrops.Water==0.&&LastDrops.Tail>0.&&LastDrops.Tail<1.);
    assert(Bucket.Busy(11.89)&&!Bucket.Busy(11.90)&&Bucket.Fill(11.90)==1.);
}

static void SetDown(int Home,bool Pour,bool Full)
{
    BucketMotion Bucket;
    if(Pour)Bucket.Pour(0.,1-Home,Home);
    else Bucket.Return(0.,Full,Home);
    const double Start=Pour?1.15:0.;
    assert(Bucket.Duration()==(Pour?1.90:.75)&&Bucket.Home==Home);
    if(!Pour)assert(Bucket.Trough<0);
    auto Prev=Bucket.At(Start,false);
    assert(Prev.Ground==0.&&Prev.Curl==1.&&Prev.Approach==1.);
    for(int I=1;I<750;++I){
        const double Now=Start+I*.001;
        const auto F=Bucket.At(Now,false);
        assert(Bucket.Busy(Now)&&F.Water==(Full?1.:0.)&&F.Stream==0.);
        assert(F.Tip==0.&&F.HandleHeight()>=0.);
        assert(F.Ground>=Prev.Ground&&F.Curl<=Prev.Curl&&F.Approach<=Prev.Approach);
        assert(F.Across>=Prev.Across&&F.Down>=Prev.Down);
        assert(F.Down<=.1||F.Across==1.);
        if(F.Ground==1.)assert(F.Across==1.&&F.Down==1.);
        if(I<400)assert(F.Ground>Prev.Ground&&F.Ground<1.);
        else assert(F.Ground==1.);
        if(I<=500)assert(F.Curl==1.);
        if(I>=610)assert(F.Curl==0.);
        if(F.Curl>0.)assert(F.Approach==1.);
        assert(F.Wrist==F.Approach&&F.Extension==0.);
        const auto Paused=Bucket.At(Now,false);
        assert(Paused.Ground==F.Ground&&Paused.Curl==F.Curl&&Paused.Approach==F.Approach);
        Prev=F;
    }
    assert(Prev.Approach>=0.&&Prev.Approach<.001);
    assert(!Bucket.Busy(Bucket.Duration())&&Bucket.At(Bucket.Duration(),false).Water==0.);

    // Limit projected travel to an eighth of the path per 30 Hz frame.
    // Keep the grip closed on the ground for at least three frames.
    for(int Rate:{30,60,120}){
        int Planted=0;
        double Last=0.;
        for(int I=0;double(I)/Rate<Bucket.Duration();++I){
            const auto F=Bucket.At(double(I)/Rate,false);
            assert((F.Ground-Last)*Rate<=3.75);
            if(F.Ground==1.&&F.Curl==1.)++Planted;
            if(F.Curl<1.)assert(Planted>=Rate/10);
            Last=F.Ground;
        }
        assert(Planted>=Rate/10);
    }
}

static void Interrupt(int Home)
{
    for(double Age:{.4,.6,.85,1.18,1.55,1.71,1.84}){
        BucketMotion Bucket;
        Bucket.Pour(3.,1-Home,Home);
        const double Now=3.+Age;
        Bucket.Return(Now,true,Home);
        assert(Bucket.Fill(Now)==0.&&Bucket.Trough==-1&&Bucket.Home==Home);
        assert(Bucket.At(Now,false).Water==1.&&Bucket.At(Now,false).Stream==0.);
        Bucket.Pour(4.,Home,1-Home);
        Bucket={};
        assert(!Bucket.Busy(4.+Age)&&Bucket.Fill(4.+Age)==0.&&Bucket.Home==-1);
        Bucket.Pickup(5.);
        assert(Bucket.Fill(5.4)==0.);
        Bucket.Draw(6.);
        assert(Bucket.Fill(6.7)==0.);
    }
}

int main()
{
    ReachThenLift();
    OpenWrist();
    LiftAndDraw();
    PourAcrossYards();
    for(int Home:{0,1}){
        for(int Trough:{0,1})FollowTheWater(Home,Trough);
        SetDown(Home,true,false);
        for(bool Full:{false,true})SetDown(Home,false,Full);
        Interrupt(Home);
    }
}
