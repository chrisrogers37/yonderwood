#include "../Game/Yonderwood/Source/Yonderwood/HomesteadSound.h"
#include <cassert>
#include <random>
using namespace Farm;
using Cue=HomesteadSound::Cue;

static void Steps()
{
    assert(HomesteadSound::OnBoards(true,false,-338,-2765));
    assert(HomesteadSound::OnBoards(false,true,-5344,-1016));
    assert(HomesteadSound::OnBoards(false,false,700,-1880));
    assert(HomesteadSound::OnBoards(false,false,592,-1880));
    assert(!HomesteadSound::OnBoards(false,false,152,-1210));
    HomesteadSound S;
    assert(S.Footstep(0.,0.,true,true)==-1);
    assert(S.Footstep(.4,78.,true,true)==1);
    const double End=S.StepEnd;
    assert(S.Footstep(.4,78.,true,true)==-1&&End==S.StepEnd);
    S.Timber=true;
    assert(S.Footstep(.9,176.,true,true)==2);
    assert(S.Footstep(1.4,274.,false,true)==-1); // airborne
    assert(S.Footstep(1.9,372.,true,false)==-1&&S.StepEnd==0.);
    assert(S.Footstep(2.,372.,true,true)==-1);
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
    for(Cue C:{Cue::Tip,Cue::Lower,Cue::ReturnFull}){
        const double Land=C==Cue::Tip?1.55:.40;
        // Silence the slosh to isolate the first tap. The handle's dry
        // click follows the base, while the grip is still closed.
        auto Tap=[&](double T){return Acoustics::Contact(C,T,0.,.15);};
        assert(Tap(Land-.001)==0.&&Tap(Land+.001)!=0.);
        if(C!=Cue::ReturnFull){
            auto Dry=[&](double T){return Sample(C,T)-Tap(T);};
            assert(Dry(Land+.039)==0.&&Dry(Land+.041)!=0.);
        }else assert(Tap(Land+.041)==Acoustics::Contact(Cue::Lower,Land+.041,0.,.15));
        assert(Sample(C,Land+.20)==0.);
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
        assert(Peak>.02&&Peak<.5);
        if(Cue(K)==Cue::Tip)assert(Flow>0.&&Splash>2.*Flow);
    }
}
int main()
{
    Steps();
    Actions();
    SoundTiming();
}
