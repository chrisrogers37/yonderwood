#include "../Game/Yonderwood/Source/Yonderwood/HomesteadSound.h"
#include "../Game/Yonderwood/Source/Yonderwood/GroundSurface.h"
#include <cassert>
#include <random>
using namespace Farm;
using Cue=HomesteadSound::Cue;

static void Steps()
{
    auto Ground=[](Footing::XY P){
        return GroundSurface::Sample(P,[](Footing::XY){return 0.;});
    };
    assert(Ground({-338,-2765}).Material==GroundSurface::Timber);
    assert(Ground({-5344,-1016}).Material==GroundSurface::Timber);
    assert(Ground({700,-1880}).Material==GroundSurface::Timber);
    assert(Ground({592,-1880}).Material==GroundSurface::Timber);
    assert(Ground({152,-1210}).Material==GroundSurface::Earth);
    HomesteadSound S;
    Footfall Steps;
    auto Step=[&](Footing::XY P,double Time,int Id,bool Audible){
        Steps.Receive({Footing::Kind::Step,P,Ground(P),Time,0.,std::uint64_t(Id)},Audible);
        return S.Footstep(Time,Steps,Audible);
    };
    assert(S.Footstep(0.,Steps,true)==-1);
    assert(Step({152,-1210},.4,1,true)==1);
    const double End=S.StepEnd;
    assert(Step({152,-1210},.4,1,true)==-1&&End==S.StepEnd);
    assert(Step({592,-1880},.9,2,true)==2);
    Steps.Receive({Footing::Kind::Takeoff,{592,-1880},Ground({592,-1880}),1.4,306.,3},true);
    assert(S.Footstep(1.4,Steps,true)==-1);
    assert(Step({700,-1880},1.9,4,false)==-1&&S.StepEnd==0.);
    assert(S.Footstep(2.,Steps,true)==-1);
    Steps.Receive({Footing::Kind::Landing,{592,-1880},Ground({592,-1880}),2.2,-306.,5},true);
    assert(S.Footstep(2.2,Steps,true)==7&&S.StepEnd==2.45);
    assert(S.Footstep(2.3,Steps,true)==-1);
    assert(Acoustics::Step(0,.012,.1,.15)!=Acoustics::Step(2,.012,.1,.15));
    for(int I=0;I<4;++I)assert(Acoustics::Step(I,.249,.1,.15)==0.);
}

static void Actions()
{
    LoftMotion Ladder;
    BucketMotion Bucket;
    HomesteadSound S;
    HomesteadSound::Frame F={0.,Ladder,Bucket,-10.,false,false,0.,0.};
    assert(!S.Advance(F,true)&&S.Left==0.);
    Ladder.Begin(F.Now,true);
    assert(S.Advance(F,true)&&S.Playing==Cue::Up);
    F.Now=.79;
    assert(!S.Advance(F,true));
    const double Left=S.Left;
    assert(Left>0.&&!S.Advance(F,true)&&S.Left==Left);
    F.Now=LoftMotion::Duration;
    Ladder={};
    assert(!S.Advance(F,true)&&S.Left==0.);
    F.Now=F.ShutterStart=4.;
    assert(S.Advance(F,true)&&S.Playing==Cue::Open);
    assert(!S.Advance(F,false)&&S.Left==0.);
    assert(!S.Advance(F,true)&&S.Left==0.);
    F.Closed=true;
    F.Now=F.ShutterStart=5.;
    assert(S.Advance(F,true)&&S.Playing==Cue::Close);
    Ladder.Begin(F.Now=6.,false);
    assert(S.Advance(F,true)&&S.Playing==Cue::Down);
    Ladder={};
    for(int Home:{0,1}){
        Bucket.Pickup(F.Now+=3.);
        assert(S.Advance(F,true)&&S.Playing==Cue::Lift);
        Bucket.Draw(F.Now+=.7);
        assert(S.Advance(F,true)&&S.Playing==Cue::Draw);
        Bucket.Pour(F.Now+=1.,1-Home,Home);
        assert(S.Advance(F,true)&&S.Playing==Cue::Tip);
        F.Now+=.7;
        assert(!S.Advance(F,true)&&std::abs(S.Left-1.20)<1.e-8);
        Bucket={}; // dawn or cancellation
        assert(!S.Advance(F,true)&&S.Left==0.);
        Bucket.Return(F.Now+=1.,true,Home);
        assert(S.Advance(F,true)&&S.Playing==Cue::ReturnFull);
        F.Now+=.39;
        assert(!S.Advance(F,true)&&std::abs(S.Left-.36)<1.e-8);
        Bucket={};
        assert(!S.Advance(F,true)&&S.Left==0.);
        Bucket.Return(F.Now+=1.,false,Home);
        assert(S.Advance(F,true)&&S.Playing==Cue::Lower);
    }
    F.Now+=1.;
    F.Blanket=true;
    assert(S.Advance(F,true)&&S.Playing==Cue::Fold);
    F.Now+=.9;
    assert(!S.Advance(F,true)&&S.Left==0.);
    F.Blanket=false;
    F.Tuck=.43;
    F.Now+=.1;
    assert(S.Advance(F,true)&&S.Playing==Cue::Tuck);
    F.Tuck=0.;
    F.Stroke=SheepStroke::Duration;
    F.Now+=1.;
    assert(S.Advance(F,true)&&S.Playing==Cue::Stroke);
    F.Stroke=0.;
    assert(!S.Advance(F,true)&&S.Left==0.);
    F.Now+=1.;
    Bucket.Pickup(F.Now);
    assert(!S.Advance(F,false)&&!S.Advance(F,true)&&S.Left==0.);
    S={};
    assert(S.Playing==Cue::Quiet&&S.Left==0.&&S.StepEnd==0.);
}

static void SoundTiming()
{
    auto Sample=[](Cue C,double T){return Acoustics::Contact(C,T,.11,.15);};
    for(Cue C:{Cue::Up,Cue::Down}){
        for(double Beat:LoftMotion::Beats){
            const double T=(C==Cue::Up?Beat:1.-Beat)*LoftMotion::Duration;
            assert(std::abs(Sample(C,T-.012))<.0004&&std::abs(Sample(C,T+.003))>.001);
        }
    }
    assert(Sample(Cue::Close,.129)==0.&&Sample(Cue::Close,.133)!=0.);
    assert(Sample(Cue::Lift,.1)==0.&&Sample(Cue::Lift,.15)!=0.);
    assert(Sample(Cue::Fold,.29)==0.&&Sample(Cue::Fold,.4)!=0.);
    assert(Sample(Cue::Stroke,.38)==0.&&Sample(Cue::Stroke,.78)!=0.);
    assert(Sample(Cue::Tip,.32)==0.&&Sample(Cue::Tip,.41)!=0.);
    assert(Sample(Cue::Tip,.96)==0.&&Sample(Cue::Tip,1.128)==0.);
    assert(Sample(Cue::Lower,.23)==0.&&Sample(Cue::ReturnFull,.23)!=0.);
    // No landing transient hidden in the action buffer.
    for(Cue C:{Cue::Tip,Cue::Lower,Cue::ReturnFull}){
        const double Land=C==Cue::Tip?BucketMotion::TipLanding:BucketMotion::ReturnLanding;
        for(int I=0;I<8400;++I)assert(Sample(C,Land+I/24000.)==0.);
    }
    // Check margin for ambience and a stronger splash at the trough.
    for(int K=int(Cue::Up);K<=int(Cue::Stroke);++K){
        std::mt19937 G(2815+K);
        double Low=0.,Mid=0.,Peak=0.,Flow=0.,Splash=0.;
        for(int I=0;I<24000*3;++I){
            const double T=I/24000.,N=2.*G()/G.max()-1.;
            Low+=.053*(N-Low); Mid+=.54*(N-Mid);
            const double Y=Acoustics::Contact(Cue(K),T,Low,Mid);
            assert(std::isfinite(Y));
            Peak=std::max(Peak,std::abs(Y));
            if(T>.36&&T<.44)Flow+=Y*Y;
            if(T>.49&&T<.57)Splash+=Y*Y;
        }
        if(Cue(K)==Cue::Lower)assert(Peak==0.);
        else assert(Peak>.02&&Peak<.5);
        if(Cue(K)==Cue::Tip)assert(Flow>0.&&Splash>2.*Flow);
    }
}
static void Landings()
{
    LoftMotion Loft;
    BucketMotion B;
    HomesteadSound::Frame F={0.,Loft,B,-1.,false,false,0.,0.};
    for(int Rate:{15,24,30,60,90,120,144})for(int Home:{0,1})
        for(Cue C:{Cue::Lower,Cue::ReturnFull,Cue::Tip}){
            HomesteadSound S;
            F.Now=2.;
            if(C==Cue::Tip)B.Pour(F.Now,1-Home,Home);
            else B.Return(F.Now,C==Cue::ReturnFull,Home);
            const double Due=B.Start+(C==Cue::Tip?BucketMotion::TipLanding:BucketMotion::ReturnLanding);
            assert(S.Advance(F,true)&&S.Playing==C&&!S.Landing);
            for(int I=0;I<=2*Rate;++I){
                F.Now=2.+double(I)/Rate;
                const bool First=F.Now>=Due&&!S.Contacts;
                assert(S.Advance(F,true)==First);
                if(First)assert(S.Landing&&S.Playing==C&&S.LastContact==C);
                const double Left=S.Left;
                assert(!S.Advance(F,true)&&S.Left==Left);
                assert(S.Contacts==(F.Now>=Due));
            }
            assert(S.Starts==1&&S.ContactAt>=Due&&S.ContactAt-Due<=1./Rate+1.e-9);
            assert(S.Left==0.);
        }

    HomesteadSound S;
    B.Return(F.Now=5.,true,0);
    assert(S.Advance(F,true));
    F.Now=5.38;
    for(int I=0;I<100;++I)assert(!S.Advance(F,true)&&!S.Contacts);
    F.Now=5.475;
    assert(!S.Advance(F,false)&&!S.Advance(F,true)&&!S.Contacts);
    B.Return(F.Now=6.,true,0);
    assert(!S.Advance(F,false));
    F.Now=6.40;
    assert(S.Advance(F,true)&&S.Contacts==1); // unmute before contact
    assert(!S.Advance(F,false)&&!S.Advance(F,true)&&!S.Left);
    B.Return(F.Now=7.,false,0);
    assert(S.Advance(F,true));
    B={};
    F.Now=7.45;
    assert(!S.Advance(F,true)&&S.Contacts==1); // cancelled
    B.Return(F.Now=8.,false,0);
    assert(S.Advance(F,true));
    B={};
    F.Now=8.8;
    assert(S.Advance(F,true)&&S.Contacts==2); // hitch across completion
    F.Now=8.84;
    assert(!S.Advance(F,true)&&S.Left>0.);
    B.Pickup(F.Now=8.85);
    assert(S.Advance(F,true)&&S.Playing==Cue::Lift&&!S.Landing);
    assert(B.QueueWhileLifting(F.Now));
    B.Return(F.Now=9.5,false,0);
    assert(S.Advance(F,true));
    S={};
    B={};
    F.Now=10.;
    assert(!S.Advance(F,true)&&!S.Contacts&&S.ContactAt<0.);
    F.Blanket=true;
    assert(S.Advance(F,true));
    F.Now=10.1;
    F.Blanket=false;
    assert(!S.Advance(F,true)&&!S.Contacts); // leave, no shelf action
}

static void ShelfReturns()
{
    LoftMotion Loft;
    BucketMotion B;
    for(int Rate:{15,24,30,60,90,120,144}){
        HomesteadSound S;
        HomesteadSound::Frame F={1.,Loft,B,-1.,false,true,0.,0.};
        assert(S.Advance(F,true)&&S.Playing==Cue::Fold);
        F.Now=2.;
        F.Blanket=false;
        F.WoolReturnedAt=F.Now+.40;
        for(int I=0;I<=Rate;++I){
            F.Now=2.+double(I)/Rate;
            const bool First=F.Now>=F.WoolReturnedAt&&!S.Contacts;
            assert(S.Advance(F,true)==First);
            if(First)assert(S.Playing==Cue::Shelf&&S.Landing&&S.ContactAt==F.Now);
            const double Left=S.Left;
            for(int Repeat=0;Repeat<10;++Repeat)
                assert(!S.Advance(F,true)&&S.Left==Left);
            assert(S.Contacts==(F.Now>=F.WoolReturnedAt)&&S.Starts==1+S.Contacts);
        }
        assert(S.ContactAt-F.WoolReturnedAt<=1./Rate+1.e-9&&S.Left==0.);
    }
    HomesteadSound S;
    HomesteadSound::Frame F={4.,Loft,B,-1.,false,false,0.,0.};
    assert(!S.Advance(F,true));
    F.WoolReturnedAt=3.9;
    assert(!S.Advance(F,true)); // first observed after expiry
    F.WoolReturnedAt=4.4;
    assert(!S.Advance(F,true));
    F.Now=4.41;
    assert(!S.Advance(F,false)&&!S.Advance(F,true)&&!S.Starts&&!S.Contacts);
    F.WoolReturnedAt=4.81;
    assert(!S.Advance(F,true));
    F.Now=4.5;
    F.Blanket=true;
    assert(S.Advance(F,true)&&S.Playing==Cue::Fold);
    F.Now=4.6;
    F.Blanket=false;
    assert(!S.Advance(F,true));
    F.Now=4.85;
    assert(!S.Advance(F,true)&&!S.Contacts); // retake cancelled stale stamp
    F.WoolReturnedAt=5.25;
    assert(!S.Advance(F,true));
    F.Now=5.;
    F.WoolReturnedAt=-1.;
    assert(!S.Advance(F,true));
    F.Now=5.26;
    assert(!S.Advance(F,true)&&!S.Contacts); // cleanup
    F.WoolReturnedAt=5.66;
    assert(!S.Advance(F,false));
    F.Now=5.66;
    assert(S.Advance(F,true)&&S.Contacts==1&&S.Starts==2);
    F.Now=5.68;
    F.Blanket=true;
    assert(S.Advance(F,true)&&S.Playing==Cue::Fold&&!S.Landing);
}

static void Materials()
{
    auto Energy=[](Cue C){
        std::mt19937 G(2815+int(C));
        double Low=0.,Mid=0.,Peak=0.,Total=0.,Previous=1.;
        for(int Window=0;Window<9;++Window){
            double E=0.;
            for(int I=0;I<480;++I){
                const double T=(Window*480+I)/24000.,N=2.*G()/G.max()-1.;
                Low+=.053*(N-Low); Mid+=.54*(N-Mid);
                const double Y=Acoustics::SetDown(C,T,Low,Mid);
                assert(std::isfinite(Y));
                if(C==Cue::Tip)assert(Y==Acoustics::SetDown(Cue::Lower,T,Low,Mid));
                Peak=std::max(Peak,std::abs(Y));
                E+=Y*Y;
            }
            // Any second tap at +40 ms would interrupt this decay.
            if(Window>=2)assert(E<Previous);
            Previous=E;
            Total+=E;
        }
        assert(Peak>.02&&Peak<.5);
        assert(Acoustics::SetDown(C,0.,1.,1.)==0.);
        assert(Acoustics::SetDown(C,.18,1.,1.)==0.);
        return Total;
    };
    const double Wool=Energy(Cue::Shelf),Full=Energy(Cue::ReturnFull);
    for(Cue C:{Cue::Tip,Cue::Lower}){
        const double Empty=Energy(C);
        assert(Wool<Empty&&Empty<Full);
    }
}
int main()
{
    Steps();
    Actions();
    SoundTiming();
    Landings();
    ShelfReturns();
    Materials();
}
