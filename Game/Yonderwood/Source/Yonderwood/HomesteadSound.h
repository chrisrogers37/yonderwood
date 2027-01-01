#pragma once
#include "BucketMotion.h"
#include "LoftMotion.h"
#include "SheepStroke.h"
#include <cmath>

namespace Farm
{
// The animation clock also owns the voice. Muting consumes the contact,
// and a new outing discards the previous voice even if the menu was open.
struct HomesteadSound
{
    enum class Cue { Quiet, Up, Down, Open, Close, Lift, Draw, Tip, Lower, ReturnFull, Fold, Tuck, Stroke, Shelf };
    Cue Playing=Cue::Quiet;
    double Left=0.;
    // Starts counts audible actions. Contacts counts only the actual
    // landing buffers, including those whose lead-in began muted.
    int Starts=0,Contacts=0;
    Cue LastContact=Cue::Quiet;
    double ContactAt=-1.;
    bool Landing=false;
    static constexpr double Tail=.18;
    bool Timber=false;
    double StepEnd=0.;

    struct Frame
    {
        double Now;
        const LoftMotion& Loft;
        const BucketMotion& Bucket;
        double ShutterStart;
        bool Closed, Blanket;
        double Tuck, Stroke;
        double WoolReturnedAt=-1.;
    };
    bool Advance(const Frame& F,bool Audible)
    {
        using Action=BucketMotion::Action;
        // Only a newly scheduled future plant can arm the shelf. Retaking
        // the wool or clearing the stamp cancels it even if the old stamp
        // lingers. Consume the crossing once, including when muted.
        if(F.WoolReturnedAt>LastShelf){
            LastShelf=F.WoolReturnedAt;
            ShelfArmed=LastShelf>F.Now;
        }
        if(F.Blanket||F.WoolReturnedAt!=LastShelf)ShelfArmed=false;
        const bool Plant=ShelfArmed&&F.Now>=LastShelf;
        if(Plant)ShelfArmed=false;
        Cue Next=Cue::Quiet;
        double Span=0.;
        if(F.Loft.Active()&&F.Loft.Start==F.Now){
            Next=F.Loft.Up?Cue::Up:Cue::Down;
            Span=LoftMotion::Duration;
        }else if(F.ShutterStart==F.Now){
            Next=F.Closed?Cue::Close:Cue::Open;
            Span=.85;
        }else if(F.Bucket.Active(F.Now)&&F.Bucket.Start==F.Now){
            switch(F.Bucket.Kind){
            case Action::Lift:Next=Cue::Lift;break;
            case Action::Draw:Next=Cue::Draw;break;
            case Action::Tip:Next=Cue::Tip;break;
            case Action::Lower:Next=F.Bucket.Loaded?Cue::ReturnFull:Cue::Lower;break;
            default:break;
            }
            Span=F.Bucket.Duration();
        }else if(F.Tuck>0.&&!Tucking){
            Next=Cue::Tuck; Span=F.Tuck;
        }else if(Plant){
            Next=Cue::Shelf; Span=Tail;
        }else if(F.Blanket&&!Holding){
            Next=Cue::Fold; Span=.81;
        }else if(F.Stroke==SheepStroke::Duration){
            Next=Cue::Stroke; Span=SheepStroke::Duration;
        }
        Tucking=F.Tuck>0.;
        Holding=F.Blanket;
        const bool Start=Next!=Cue::Quiet&&F.Now!=Started;
        if(Start){
            Started=F.Now;
            End=ActionEnd=F.Now+Span;
            Playing=Next;
            Pending=Cue::Quiet;
            Landing=false;
            if(Audible)++Starts;
            if(Next==Cue::Tip||Next==Cue::Lower||Next==Cue::ReturnFull||Next==Cue::Shelf){
                Pending=Next;
                Due=Started+(Next==Cue::Tip?BucketMotion::TipLanding:
                    Next==Cue::Shelf?0.:BucketMotion::ReturnLanding);
            }
        }
        // A completion frame may have cleared Bucket already. An early
        // clear or replacement instead cancels the outstanding landing.
        const bool Cancelled=F.Now<ActionEnd&&
            (!F.Bucket.Active(F.Now)||F.Bucket.Start!=Started);
        if(Pending!=Cue::Shelf&&Cancelled)Pending=Cue::Quiet;
        const bool Strike=Pending!=Cue::Quiet&&F.Now>=Due;
        if(Strike){
            Playing=Pending;
            Pending=Cue::Quiet;
            Landing=true;
            End=std::max(End,F.Now+Tail);
            if(Audible){
                ++Contacts;
                LastContact=Playing;
                ContactAt=F.Now;
            }
        }
        if(!Audible || F.Now>=End ||
           ((Playing==Cue::Up||Playing==Cue::Down)&&!F.Loft.Active()) ||
           (Playing>=Cue::Lift&&Playing<=Cue::ReturnFull&&Cancelled) ||
           (Playing==Cue::Stroke&&F.Stroke<=0.) || (Playing==Cue::Shelf&&Holding) ||
           (Playing==Cue::Fold&&!Holding) || (Playing==Cue::Tuck&&!Tucking))
            Playing=Cue::Quiet;
        Left=Playing==Cue::Quiet?0.:End-F.Now;
        return (Start||Strike)&&Left>0.;
    }

    static bool OnBoards(bool Inside,bool Bridge,double X,double Y)
    {
        // Valley::Height also raises the plank-floored outbuilding and its sill.
        return Inside||Bridge||(X>=616&&X<=1052&&Y>=-2180&&Y<=-1570)
            ||(X>=568&&X<616&&std::abs(Y+1880)<106);
    }

    // One contact per camera bob. Travel already accounts for pace.
    int Footstep(double Now,double Travel,bool Grounded,bool Audible)
    {
        const int Beat=int(Travel*.065/6.283185307179586+.25);
        const bool Strike=Grounded&&Audible&&Beat>LastBeat;
        if(Strike)StepEnd=Now+.25;
        if(!Audible)StepEnd=0.;
        LastBeat=Beat;
        return Strike?2*int(Timber)+(Beat&1):-1;
    }
private:
    Cue Pending=Cue::Quiet;
    double Started=-1.,End=0.,ActionEnd=0.,Due=0.;
    int LastBeat=0;
    double LastShelf=-1.;
    bool Holding=false,Tucking=false,ShelfArmed=false;
};

namespace Acoustics
{
inline double Smooth(double From,double To,double T)
{
    const double U=std::clamp((T-From)/(To-From),0.,1.);
    return U*U*(3.-2.*U);
}
inline double Tone(double Hz,double T){return std::sin(6.283185307179586*T*Hz);}
inline double Envelope(double T,double End)
{
    return Smooth(0,.025,T)*(1.-Smooth(End*.78,End,T));
}
// Each impact excites two inharmonic modes and a shorter contact noise.
inline double Tap(double Age,double Hz,double Decay,double Noise)
{
    if(Age<0||Age>6*Decay)return 0;
    const double Ring=std::exp(-Age/Decay);
    return Smooth(0,.001,Age)*Ring*(Tone(Hz,Age)+.4*Ring*Tone(2.37*Hz,Age)
        +1.8*Noise*std::exp(-Age*310));
}
inline double Droplet(double Age,double Hz)
{
    if(Age<0||Age>.09)return 0;
    return Smooth(0,.002,Age)*std::exp(-Age*74)*Tone(Hz*(1+5*Age),Age);
}

inline double Step(int Variant,double T,double Low,double Mid)
{
    const double Heel=Variant%2?103.:94.;
    const double Weight=.075*Tap(T,Heel,.035,Low);
    if(Variant>=2)
        return Weight+.071*Tap(T,Heel*2.25,.037,Mid)
            +.036*Tap(T-.063,Heel*3.6,.019,Mid)+.075*Low*Envelope(T,.16);
    return Weight+(.33*Low+.062*Mid)*(Envelope(T,.096)+.63*Envelope(T-.061,.114));
}

// One simultaneous excitation. Water damps the pail's higher modes.
// The folded blanket has no pitched ring and a slower attack.
inline double SetDown(HomesteadSound::Cue Sound,double T,double Low,double Mid)
{
    using Cue=HomesteadSound::Cue;
    if(T<=0.||T>=HomesteadSound::Tail)return 0.;
    const double Rub=Low+.32*Mid;
    double Y;
    if(Sound==Cue::Shelf){
        Y=.145*Rub*Smooth(0.,.011,T)*std::exp(-T/.054);
    }else{
        const bool Full=Sound==Cue::ReturnFull;
        const double Hz=Full?119.:195.;
        const double Ring=Tone(Hz,T)+.28*Tone(2.37*Hz,T);
        Y=((Full?.097:.064)*Ring+(Full?.044:.026)*Rub)
            *Smooth(0.,.001,T)*std::exp(-T/(Full?.024:.031));
    }
    return Y*(1.-Smooth(HomesteadSound::Tail-.03,HomesteadSound::Tail,T));
}

inline double Contact(HomesteadSound::Cue Sound,double T,double Low,double Mid)
{
    using Cue=HomesteadSound::Cue;
    const double Dry=Mid-Low;
    switch(Sound){
    case Cue::Up:case Cue::Down:{
        constexpr double Wood[]={259,311,287,348};
        double Y=0.;
        for(int I=0;I<4;++I){
            const double Beat=LoftMotion::Beats[I];
            const double Age=T-LoftMotion::Duration*(Sound==Cue::Up?Beat:1.-Beat);
            if(Age<0.||Age>.264)continue;
            Y+=.058*Tap(Age,Wood[I],.027,Mid)+.034*Tap(Age-.011,136,.042,Low)
                +.032*Dry*Envelope(Age,.088);
        }
        return Y;
    }
    case Cue::Open:case Cue::Close:{
        const bool Shut=Sound==Cue::Close;
        const double U=T-.13;
        const double Turn=U*(Shut?291.-97.*U:182.+91.*U)+.04*Tone(31,U);
        return .054*Tap(U,1034,.019,Dry)+.034*Tap(U-.028,591,.015,Mid)
            +(Envelope(U-.035,.19)+.71*Envelope(U-.265,.25))*(.019*Tone(1,Turn)+.084*Low)
            +(Shut?.074:.042)*Tap(T-.719,Shut?183:295,.026,Mid);
    }
    case Cue::Lift:
        return .055*Tap(T-.136,392,.022,Mid)+.03*Tap(T-.163,1540,.043,Dry)
            +.028*Tap(T-.436,821,.03,Mid);
    case Cue::Draw:
        return .057*Droplet(T-.27,253)+(.21*Low+.071*Mid)*Envelope(T-.27,.37)
            +.034*Droplet(T-.38,747)+.045*Droplet(T-.487,463)
            +.041*Tap(T-.73,758,.031,Mid)+.027*Droplet(T-.781,878);
    case Cue::Tip:{
        // The leading edge falls for .12 s. The brighter splash belongs
        // to the trough, then the last bead. Landing is queued separately.
        constexpr double Start=BucketMotion::FlowStart,End=BucketMotion::FlowEnd;
        constexpr double Hit=Start+BucketMotion::Flight;
        const double Flow=Smooth(Start,Start+.10,T)*(1.-Smooth(End-.09,End,T));
        const double Splash=Smooth(Hit,Hit+.06,T)*(1.-Smooth(End,End+BucketMotion::Flight,T));
        return .037*Tap(T-.17,463,.024,Mid)+Flow*(.19*Low+.028*Mid)
            +Splash*(.22*Low+.089*Mid)*(.83+.17*Tone(13,T))
            +.062*Droplet(T-Hit,317)+.04*Droplet(T-.521,605)+.043*Droplet(T-.617,421)
            +.031*Droplet(T-.76,839)+.036*Droplet(T-.864,683);
    }
    case Cue::ReturnFull:
        return .19*Low*Envelope(T-.09,BucketMotion::ReturnLanding-.09);
    case Cue::Fold:case Cue::Tuck:case Cue::Stroke:{
        const double Rub=Sound==Cue::Fold?Envelope(T-.32,.23)+.58*Envelope(T-.55,.19):
            Sound==Cue::Tuck?Envelope(T,.21)+.7*Envelope(T-.19,.21):
            SheepStroke::At(T).Press*(Envelope(T-.42,.72)+.78*Envelope(T-1.15,.53));
        return Rub*(.117*Low+.039*Mid)*(.8+.14*Tone(11,T)+.06*Tone(37,T));
    }
    default:return 0.;
    }
}
}
}
