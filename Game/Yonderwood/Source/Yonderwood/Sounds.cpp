#include "Evening.h"
#include "CookingAction.h"
#include "NearbyBells.h"
#include "HomesteadSound.h"
#include "BreezeResponse.h"
#include "WindowWind.h"
#include "LoftWindow.h"
#include "Camera/CameraComponent.h"
#include "VillageSound.h"
#include "PlaceEmitters.h"
#include "Glenoran.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
constexpr int Rate=24000;
constexpr int RiverLayer=6;
constexpr int MarketLayer=7,ForestLayer=8,CanopyLayer=9;
constexpr double TuneSeconds=24;
using Farm::Acoustics::Tone;
using Farm::Acoustics::Tap;
using Farm::Acoustics::Envelope;
using Farm::Acoustics::Droplet;
constexpr int StepsLayer=4;
constexpr int StepBytes=Rate/4*sizeof(int16);

double WheelClick(double T,double Mid)
{
    if(T<.2)return 0;
    // Invert ShowSpinner's constant deceleration to find the instant the
    // last of six vanes passed. The linkage knocks as the wings lift
    // each turn and settles against the stop with two degrees left.
    const double Speed=(4.-T)/3.8;
    const int Vane=FMath::Min(23,int(24*(1-Speed*Speed)));
    const double Age=T-(4.-3.8*FMath::Sqrt(1.-Vane/24.));
    constexpr double Wood[]={742,880,784,719,836,801};
    return (.4+.6*Speed)*(.059*Tap(Age,Wood[Vane%6],.007,Mid)
        +(Vane%6==0?.042*Tap(Age-.009,354,.011,Mid):0.))
        +.032*Tap(T-3.86,354,.015,Mid);
}

double YardBell(double Age,double Dry)
{
    if(Age<0)return 0;
    // The clapper dies away first. Two close pitches beat gently under
    // the brighter partials as the bronze settles.
    const double Ring=FMath::Exp(-Age*1.45);
    return .046*Tap(Age,924,.018,Dry)+Farm::Ease(0,.004,Age)*Ring*(
        .029*Tone(293,Age)+.049*Tone(587,Age)+.018*Tone(589.2,Age)
        +Ring*(.028*Tone(704,Age)+.021*Tone(1186,Age))
        +Ring*Ring*Ring*(.016*Tone(1594,Age)+.009*Tone(2361,Age)));
}

double ClayKnock(double Age,double Lip,double Neighbour,double Dry)
{
    if(Age<0||Age>1.6)return 0;
    // A pair of glazed rims touch. The smaller, brighter modes die away first.
    const double Ring=FMath::Exp(-Age*4.3);
    return .044*Tap(Age,Lip*3.13,.012,Dry)+Farm::Ease(0,.002,Age)*Ring*(
        .048*Tone(Lip,Age)+Ring*(.031*Tone(Neighbour,Age)+.018*Ring*Tone(2.37*Lip,Age)));
}

double BrassPan(double Age,double Hz,double Mid)
{
    if(Age<0||Age>1.7)return 0;
    // A dull knock under the thin brass, then the suspension ring shifts on its pin.
    const double Ring=FMath::Exp(-Age*3.9);
    return .052*Tap(Age,239,.018,Mid)+.029*Tap(Age-.021,2154,.026,Mid)
        +Farm::Ease(0,.002,Age)*Ring*(.036*Tone(Hz,Age)+.014*Tone(Hz+6.,Age)
        +.012*Ring*Tone(3.52*Hz,Age));
}

double CrankCreak(double Age,double Span,double Low,double Dry)
{
    if(Age<0||Age>Span)return 0;
    // One and a quarter turns each way. Pitch follows the changing speed
    // of the spindle, with a rough spot once per turn.
    const double Travel=Farm::Ease(0,Span,Age);
    const double Phase=142*Age+62*Travel+.057*Tone(24,Age)+.024*Tone(67,Age);
    const double Load=Envelope(Age,Span)*(.58+.42*Tone(1.25,Travel));
    return Load*(.024*Tone(1,Phase)+.015*Tone(2.23,Phase)+.099*Low+.017*Dry);
}

double WellDraw(double T,double Low,double Mid)
{
    using namespace Farm::Windlass;
    const double Crank=.064*Tap(T-Rise,362,.022,Mid)+CrankCreak(T-Rise,Top-Rise,Low,Mid-Low)
        +.046*Tap(T-Top,254,.03,Mid)+.037*Tap(T-Release,396,.016,Mid)
        +.82*CrankCreak(T-Release,Splash-Release,Low,Mid-Low);
    // Four distinct falling beads echo briefly against the stone lining.
    constexpr double Pitch[]={873.,1142.,768.,1276.};
    static const double Hit[]={Impact(0),Impact(1),Impact(2),Impact(3)};
    static_assert(UE_ARRAY_COUNT(Pitch)==Beads&&UE_ARRAY_COUNT(Hit)==Beads);
    double Drips=0.;
    for(int I=0;I<Beads;++I){
        const double Age=T-Hit[I];
        Drips+=(.074-.009*I)*(Droplet(Age,Pitch[I])+.21*Droplet(Age-.031,Pitch[I]*.97));
    }
    const double U=T-Splash;
    return Crank+Drips+.099*Droplet(U,218)+.076*Droplet(U-.042,437)
        +(.32*Low+.10*Mid)*(Envelope(U,.19)+.45*Envelope(U-.13,.29)+.16*Envelope(U-.38,.27))
        +.059*Droplet(U-.212,953)+.04*Droplet(U-.319,678)+.025*Droplet(U-.469,1387);
}

double BoatWake(double T,double Low,double Mid)
{
    // Water laps against the bow on the hull's downward strokes. The
    // thread catches on the peg at full reach, then slackens on the return.
    const double Wake=Farm::Ease(.25,.65,T)-Farm::Ease(4.6,5.6,T);
    const double Lap=.63-.37*FMath::Sin(7*T);
    return .079*Tap(T-.25,568,.019,Mid)+.043*Mid*Envelope(T-.27,.22)
        +Wake*Lap*(.134*Low+.045*Mid)
        +.065*Droplet(T-.63,517)+.043*Droplet(T-.716,912)+.049*Droplet(T-1.52,793)
        +.066*Tap(T-2.3,714,.012,Mid)+.056*Droplet(T-2.43,453)+.033*Droplet(T-2.51,1084)
        +.038*Droplet(T-3.36,642)+.048*Droplet(T-4.21,836)+.043*Droplet(T-5.12,535)
        +.049*Tap(T-5.42,423,.019,Mid);
}

double SoupStir(double T,int Mask,double Low,double Mid)
{
    // Three staggered landings from ShowCooking. A deeper plop is
    // followed by a small rising bubble as each cut sinks.
    double Y=.024*(Mid-Low)*Envelope(T-.19,.24);
    for(int I=0;I<3;++I){
        if(!(Mask&(1<<I)))continue;
        const double U=T-.67-I*.043;
        Y+=.098*Droplet(U,336-52*I)+.055*Droplet(U-.037,788+59*I)
            +(.16*Low+.057*Mid)*Envelope(U,.14);
    }
    const double Swirl=Farm::Ease(.97,1.24,T)*(1.-Farm::Ease(1.84,2.11,T));
    return Y+.062*Tap(T-1.02,492,.024,Mid)+.042*Droplet(T-1.08,577)
        +Swirl*(.77+.23*Tone(1.82,T))*(.19*Low+.028*Mid)
        +.032*Droplet(T-1.53,367)+.046*Tap(T-2.08,435,.022,Mid)
        +.035*Droplet(T-2.23,813);
}

double ObjectDuration(Farm::Aim Item)
{
    using Farm::Aim;
    switch(Item){
    case Aim::Pot:return Farm::CookingAction::Duration;
    case Aim::Spinner:return 4.;
    case Aim::Bell:return 2.8;
    case Aim::Stone:return 1.66;
    case Aim::Rustle:case Aim::Scales:return 3.2;
    case Aim::Chimes:return 3.7;
    case Aim::Well:return 4.3;
    case Aim::Boat:return 5.6;
    default:return .85;
    }
}

TArray<int16> ObjectSamples(Farm::Aim Item,const Farm::CottageObjects& Home,const Farm::FarmObjects& Yard,int CookMask)
{
    using Farm::Aim;
    const double Duration=ObjectDuration(Item);
    FRandomStream GrainNoise(Farm::ObjectNoiseSeed(Item));
    TArray<int16> Audio;
    Audio.SetNumUninitialized(int(Rate*Duration));
    double Low=0,Mid=0,Crackle=0;
    for(int I=0;I<Audio.Num();++I){
        const double T=double(I)/Rate,N=GrainNoise.FRandRange(-1,1);
        Low+=.053*(N-Low); Mid+=.54*(N-Mid);
        const double Dry=Mid-Low;
        double Y=0;
        // The hand reaches the fixtures at .20 s. The hood stops at .68 and the lid at .74.
        switch(Item){
        case Aim::Pot:
            Y=SoupStir(Farm::CookingAction::StrokeTime(T),CookMask,Low,Mid);
            break;
        case Aim::Lantern:
            Y=.05*Tap(T-.19,1670,.019,Dry)
                +.046*Dry*Envelope(T-.22,.42)*(.8+.25*Tone(37,T)+.14*Tone(81,T))
                +.068*Tap(T-.66,Home.Lit?1910:1280,.027,Dry)
                +.024*Tap(T-.69,2440,.013,Dry);
            break;
        case Aim::Workbox:
            Y=.068*Tap(T-.19,Home.TinOpen?1150:525,.03,Mid)
                +.025*Dry*Envelope(T-.21,.47)
                +.038*Tap(T-.27,846,.012,Mid)+.031*Tap(T-.314,1230,.009,Mid)
                +.023*Tap(T-.377,695,.012,Mid)
                +.085*Tap(T-.71,Home.TinOpen?680:392,.029,Mid)
                +.037*Tap(T-.724,1350,.018,Dry);
            break;
        case Aim::Lavender:
            // A flexing stem, then individual dry florets catching on the fingers.
            Crackle=GrainNoise.FRand()<.004f?GrainNoise.FRandRange(.05f,.18f):Crackle*.989;
            Y=.022*Tap(T-.21,485,.017,Mid)
                +Dry*(.033+Crackle)*(Envelope(T-.18,.21)+.72*Envelope(T-.35,.24)+.36*Envelope(T-.59,.18));
            break;
        case Aim::Bench:{
            // Two short slips as the boards take weight, followed by a muted knock.
            const double U=T-.38;
            const double Strain=Envelope(U,.19)+.74*Envelope(U-.21,.17);
            const double Bend=U*(243-148*U)+.055*Tone(24,U)+.018*Tone(53,U);
            Y=Strain*(.035*Tone(1,Bend)+.018*Tone(2.08,Bend)+.105*Low)
                +.06*Tap(T-.72,132,.026,Low);
            break;
        }
        case Aim::Spinner:
            Y=WheelClick(T,Mid);
            break;
        case Aim::Bell:
            Y=YardBell(T-.39,Dry);
            break;
        case Aim::Badge:
            // The peg rubs unevenly until the board hits its stop.
            Y=.058*Tap(T-.2,472,.017,Mid)
                +Envelope(T-.224,.56)*(.15*Low+.031*Dry)*(.77+.23*Tone(16+12*T,T))
                +.081*Tap(T-.775,Yard.Night?307:348,.021,Mid)+.036*Tap(T-.792,657,.012,Mid);
            break;
        case Aim::Stone:{
            // Brief scrape on the cap, then the splash and its falling crown.
            const double U=T-.98;
            Y=.058*Tap(T-.2,615,.013,Mid)+.079*Dry*Envelope(T-.2,.085)
                +.114*Droplet(U,327)+.071*Droplet(U-.023,629)
                +(.37*Low+.16*Mid)*(Envelope(U,.085)+.54*Envelope(U-.056,.156)+.32*Envelope(U-.269,.24))
                +.049*Droplet(U-.241,1144)+.038*Droplet(U-.316,1672)
                +.043*Droplet(U-.409,879)+.025*Droplet(U-.456,1323);
            break;
        }
        case Aim::Hollow:{
            // The hinge sticks partway through. Reverse the bend on closing.
            const double U=T-.2;
            const double Bend=U*(Yard.Open?314+172*U:519-172*U)+.073*Tone(33,U)+.021*Tone(87,U);
            const double Creak=Envelope(U-.034,.23)+.66*Envelope(U-.305,.197);
            Y=.049*Tap(U,778,.013,Dry)
                +Creak*(.028*Tone(1,Bend)+.011*Tone(2.19,Bend)+.093*Low+.019*Dry)
                +(Yard.Open?.041:.085)*Tap(U-.578,Yard.Open?603:382,.018,Mid);
            break;
        }
        case Aim::Rustle:{
            // Paws stir dry leaves on the climb and retreat. Two pairs of
            // tiny sniffs follow the nose while the mouse looks both ways.
            Crackle=GrainNoise.FRand()<.002f?GrainNoise.FRandRange(.037f,.12f):Crackle*.986;
            const double Leaves=Envelope(T-.43,.23)+.69*Envelope(T-.73,.3)
                +.63*Envelope(T-2.57,.28)+Envelope(T-2.92,.28);
            const double Sniff=Envelope(T-1.1,.11)+.74*Envelope(T-1.38,.14)
                +.78*Envelope(T-1.95,.12)+.56*Envelope(T-2.23,.09);
            Y=.084*Tap(T-.28,193,.033,Mid)+.033*Tap(T-.283,537,.015,Dry)
                +Leaves*Dry*(.029+Crackle)+Sniff*(.054*Mid+.037*Low);
            break;
        }
        case Aim::Chimes:
            // Follow the contacts in ShowChimes out along the bough and back.
            Y=ClayKnock(T-.29,887,741,Dry)+.86*ClayKnock(T-.44,741,592,Dry)
                +.83*ClayKnock(T-.63,592,672,Dry)+.72*ClayKnock(T-.96,985,672,Dry)
                +.52*ClayKnock(T-1.44,672,592,Dry)+.35*ClayKnock(T-2.05,741,592,Dry);
            break;
        case Aim::Scales:
            Y=BrassPan(T-.28,471,Mid)+.78*BrassPan(T-.56,539,Mid)
                +.51*BrassPan(T-.95,471,Mid)+.29*BrassPan(T-1.49,539,Mid);
            break;
        case Aim::Well:
            Y=WellDraw(T,Low,Mid);
            break;
        case Aim::Boat:
            Y=BoatWake(T,Low,Mid);
            break;
        default:return {};
        }
        Audio[I]=int16(32767*FMath::Clamp(Y,-.98,.98)*(1-Farm::Ease(Duration-.05,Duration,T)));
    }
    return Audio;
}

double RiverGain(Farm::Point P)
{
    // Fade out where the wooded slopes cover the ends of the reach.
    const double Reach=Farm::Ease(-16500,-15900,P.X)*(1-Farm::Ease(-11700,-11100,P.X));
    if(!Reach)return 0.;
    const double Shore=FMath::Max(Farm::Glenoran::Bank(P.X)-P.Y,P.Y-Farm::Glenoran::FarBank(P.X));
    return Reach*(1-Farm::Ease(180,3420,Shore));
}

// Each new layer has its own loop length and quiet stretches. Leave the
// unplayed spans empty instead of evaluating every sound at every sample.
TArray<uint8> RoadSamples(int Layer)
{
    const int Seconds=Layer==MarketLayer?41:Layer==ForestLayer?23:31;
    TArray<uint8> Audio;
    Audio.SetNumZeroed(Seconds*Rate*2);
    FRandomStream G(12835+Layer);
    auto Phrase=[&](double Start,double Length,auto Sample){
        int First=int(Start*Rate),Count=int(Length*Rate);
        check(2*(First+Count)<=Audio.Num());
        for(int I=0;I<Count;++I){
            int J=2*(First+I);
            int16 Value=32767*FMath::Clamp(Sample(double(I)/Rate),-.98,.98);
            Audio[J]=Value&255;Audio[J+1]=(Value>>8)&255;
        }
    };
    if(Layer==MarketLayer){
        // Wood struck by hand in short, uneven groups. A quieter reflection
        // comes back from the opposite shopfront.
        struct Knock {double At,Hz,Strength;};
        constexpr Knock Work[]={{1.71,258,.8},{2.27,249,.98},{2.69,241,.52},
            {7.1,387,.63},{7.53,393,.71},{8.45,371,.42},{14.98,256,.81},{15.62,249,.63},
            {22.04,329,.51},{22.61,307,.76},{23.12,321,.72},{23.94,327,.41},
            {31.2,247,.9},{31.86,259,.82},{36.73,382,.69},{37.27,396,.47}};
        for(auto K:Work)
            Phrase(K.At,.34,[&](double T){
                double N=G.FRandRange(-1,1);
                return K.Strength*(.026*Tap(T,K.Hz,.038,N*.22)+.012*Tap(T,1.67*K.Hz,.023,N*.35)
                    +.007*Tap(T-.054,K.Hz,.046,N*.07));
            });
        for(double Start:{4.67,17.34,29.1}){
            double Pitch=G.FRandRange(180,278),Low=0;
            Phrase(Start,.84,[&](double T){
                Low+=.076*(G.FRandRange(-1,1)-Low);
                double Bend=T*(Pitch-53*T)+.048*Tone(26,T)+.017*Tone(61,T);
                double Strain=Envelope(T,.32)+.57*Envelope(T-.36,.27);
                return Strain*(.013*Tone(1,Bend)+.006*Tone(2.13,Bend)+.05*Low)
                    +.013*Tap(T-.65,321,.026,Low);
            });
        }
    }else if(Layer==ForestLayer){
        // Gusts pass through the crowns, stirring individual dry leaves.
        double Mid=0,Low=0,Flicker=0;
        Phrase(0,Seconds,[&](double T){
            Mid+=.43*(G.FRandRange(-1,1)-Mid);
            Low+=.076*(Mid-Low);
            Flicker=G.FRand()<.0018?G.FRandRange(.027f,.068f):Flicker*.987;
            double Gust=.49+.24*Tone(.18,T)+.16*Tone(.31,T)+.09*Tone(.78,T);
            return Farm::Ease(0,1.3,T)*Farm::Ease(Seconds,Seconds-1.7,T)*Gust
                *(.057*Low+(.044+Flicker)*(Mid-Low));
        });
    }else{
        // Paired rising whistles and a softer answer from deeper in the trees.
        struct Note {double At,Span,Hz,Slide,Level;};
        constexpr Note Song[]={{1.41,.18,1590,540,.021},{1.72,.23,1790,650,.024},
            {2.06,.13,2350,-370,.016},{4.39,.32,1470,-240,.013},{4.86,.16,1320,280,.011},
            {10.63,.22,2190,-570,.018},{10.98,.11,1740,310,.015},{11.17,.12,1690,240,.012},
            {18.7,.16,1510,490,.023},{19.04,.25,1790,610,.021},{19.47,.23,1830,570,.015},
            {25.29,.38,1380,-340,.013},{26.02,.19,1520,240,.01}};
        for(auto N:Song)
            Phrase(N.At,N.Span,[&](double T){
                double Phase=T*(N.Hz+.5*N.Slide*T/N.Span)+.16*Tone(15,T);
                return N.Level*Envelope(T,N.Span)*(Tone(1,Phase)+.087*Tone(2,Phase));
            });
    }
    return Audio;
}

// Four quarter-second samples share the existing footstep channel. Only
// queue a sample at contact so crossing a threshold cannot split a step.
TArray<uint8> StepSamples()
{
    TArray<uint8> Bank;
    Bank.SetNumUninitialized(Farm::Footfall::BankSize*StepBytes);
    FRandomStream G(8164);
    double Low=0.,Mid=0.;
    for(int I=0;I<Bank.Num();I+=2){
        const double T=double(I%StepBytes)/(2*Rate),N=G.FRandRange(-1,1);
        Low+=.053*(N-Low); Mid+=.54*(N-Mid);
        const int Index=I/StepBytes;
        const double Y=Farm::Acoustics::Step(Farm::Footfall::Variant(Index),T,Low,Mid)
                      *Farm::Footfall::Gain(Index);
        const int16 Value=int16(32767*FMath::Clamp(Y,-.98,.98));
        Bank[I]=Value&255;Bank[I+1]=(Value>>8)&255;
    }
    return Bank;
}

TArray<int16> ContactSamples(const Farm::HomesteadSound& Foley)
{
    TArray<int16> Audio;
    const double Span=Foley.Landing?FMath::Min(Foley.Left,Farm::HomesteadSound::Tail):Foley.Left;
    Audio.SetNumUninitialized(int(Rate*Span));
    FRandomStream G(2815+int(Foley.Playing));
    double Low=0.,Mid=0.;
    for(int I=0;I<Audio.Num();++I){
        const double T=double(I)/Rate,N=G.FRandRange(-1,1);
        Low+=.053*(N-Low); Mid+=.54*(N-Mid);
        const double Y=Foley.Landing?Farm::Acoustics::SetDown(Foley.Playing,T,Low,Mid):
            Farm::Acoustics::Contact(Foley.Playing,T,Low,Mid);
        Audio[I]=int16(32767*FMath::Clamp(Y,-.98,.98)*(1-Farm::Ease(Foley.Left-.03,Foley.Left,T)));
    }
    return Audio;
}

void PlaySamples(UAudioComponent* Voice,const TArray<int16>& Audio,float Volume)
{
    Voice->Stop();
    auto* Wave=NewObject<USoundWaveProcedural>(Voice);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels=1;
    Wave->Duration=float(Audio.Num())/Rate;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Audio.GetData()),Audio.Num()*sizeof(int16));
    Voice->SetSound(Wave);
    Voice->SetVolumeMultiplier(Volume);
    Voice->SetPaused(false);
    Voice->Play();
}

// Original mono buffers for wind, birds, creek, hearth, footsteps, tune and river.
TArray<uint8> Synthesize(int Layer)
{
    if(Layer==StepsLayer)return StepSamples();
    if(Layer>=MarketLayer)return RoadSamples(Layer);
    FRandomStream G(8160+Layer);
    const int Count=(Layer==5?TuneSeconds:12)*Rate;
    TArray<uint8> Audio;
    Audio.SetNumUninitialized(Count*2);
    double Slow=0,Mid=0,Click=0;
    constexpr double Notes[]={293.66,440.,493.88,0,369.99,329.63,293.66,0,220.,293.66,369.99,440.,493.88,0,587.33,0,
        554.37,493.88,440.,0,369.99,440.,329.63,0,293.66,246.94,220.,0,293.66,0,0,0};
    // Crossfade the current over its first eighth of a second at the loop seam.
    const int Overlap=Layer==RiverLayer?Rate/8:0;
    double Riffle=0,Bubble=0,Pitch=0,Age=0;
    for(int I=0;I<Count+Overlap;++I)
    {
        double T=double(I)/Rate,N=G.FRandRange(-1,1),Y=0;
        Slow+=.013*(N-Slow); Mid+=.2*(N-Mid);
        if(Layer==0)Y=(Slow*.34+Mid*.065)*.8*Farm::WindowWind::Draft; // The outing supplies the gust envelope.
        if(Layer==1){
            double U=FMath::Fmod(T,4.);
            if(U<.72){
                double S=FMath::Fmod(U,.24);
                Y=.037*Tone(1850+400*U+260*Tone(1.8,U),S)*Envelope(S,.16);
            }
            if(T>6.1&&T<6.9)Y+=.033*Tone(1160+430*(T-6.1),T-6.1)*Envelope(T-6.1,.8);
        }
        if(Layer==2)Y=(Mid*.22+Slow*.5+N*.027)*(.8+.2*Tone(5./12,T));
        if(Layer==3){Click=G.FRand()<.0007?.43:Click*.966;Y=N*Click+Slow*.52+Mid*.051;}
        if(Layer==5){
            for(int J=0;J<4;++J){
                int K=int(T/.75)-J;
                if(K<0||K>=32||Notes[K]==0)continue;
                double U=T-K*.75,F=Notes[K];
                double Ring=.27*Tone(F,U)+.09*Tone(F*2.001,U)+.036*Tone(F*3.002,U);
                if(K%4==0)Ring+=.14*Tone(F*.5,U);
                Y+=Ring*Envelope(U,3)*FMath::Exp(-U*2.4);
            }
        }
        if(Layer==RiverLayer){
            // Low wash, brighter eddies and short rising bubbles over stones.
            Riffle+=.58*(N-Riffle);
            if(G.FRand()<.0015){Bubble=G.FRandRange(.02f,.065f);Pitch=G.FRandRange(480.f,1850.f);Age=0;}
            Y=(.75*Slow+.21*Mid)*(.88+.11*Tone(3./12,T)+.09*Tone(7./12,T))
                +.07*(Riffle-Mid)*(.85+.22*Tone(17./12,T))
                +Bubble*Farm::Ease(0,.002,Age)*Tone(Pitch*(1+2*Age),Age);
            Age+=1./Rate; Bubble*=.996;
            if(I>=Count){
                const int J=2*(I-Count);
                const double Start=int16(Audio[J]|(Audio[J+1]<<8))/32767.;
                const double Phase=(I-Count)*(.5*UE_PI/Overlap);
                Y=Y*FMath::Cos(Phase)+Start*FMath::Sin(Phase);
            }
        }
        const int J=2*(I%Count);
        int16 Value=FMath::Clamp(Y,-.98,.98)*32767;
        Audio[J]=Value&255;Audio[J+1]=(Value>>8)&255;
    }
    return Audio;
}
}
void AWalker::SetupAudio()
{
    if(FParse::Param(FCommandLine::Get(),TEXT("nosound")))return;
    auto MakeVoice=[this](){
        auto* Voice=NewObject<UAudioComponent>(this);
        Voice->bAutoActivate=false;
        Voice->bAllowSpatialization=false;
        Voice->RegisterComponent();
        return Voice;
    };
    CottageVoice=MakeVoice();
    HomesteadVoice=MakeVoice();
    RainVoice=MakeVoice();
    RainVoice->ComponentTags.Add(TEXT("RainBed"));
    PreparePlaceAudio();
    for(std::size_t i=0;i<Farm::PlaceAudio::MaxVoices;++i)
        PlaceComponents.Add(MakeVoice());
    for(int I=0;I<=CanopyLayer;++I){
        if(I==RiverLayer){
            // Keep the existing sample bank and layer indices. Local playback
            // owns both the river component and its queue from here on.
            Sounds.Add(PlaceComponents[0]); Waves.Add(nullptr);
            Samples.Add(Synthesize(I)); Cursors.Add(0);
            continue;
        }
        auto* Wave=NewObject<USoundWaveProcedural>(this);
        Wave->SetSampleRate(Rate);Wave->NumChannels=1;Wave->Duration=INDEFINITELY_LOOPING_DURATION;
        auto* A=NewObject<UAudioComponent>(this); A->bAutoActivate=false; A->bAllowSpatialization=false;
        if(I==0||I>=RiverLayer)Wave->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
        A->SetSound(Wave); A->SetVolumeMultiplier(I>=RiverLayer?0.f:.001f); A->RegisterComponent();
        Waves.Add(Wave); Sounds.Add(A);Samples.Add(Synthesize(I));Cursors.Add(0);
        if(I==StepsLayer){
            Wave->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
            A->Play();
            A->SetPaused(true);
            continue;
        }
        Wave->QueueAudio(Samples[I].GetData(),12288);Cursors[I]=12288;A->Play();
        if(I>=MarketLayer)A->SetPaused(true);
    }
}
void AWalker::CookingSound()
{
    CottageSound(Farm::Aim::Pot);
}
void AWalker::CottageSound(Farm::Aim Item)
{
    if(!CottageVoice||Prefs.Volume<=0||Sketch||Menu>=0)return;
    const auto Audio=ObjectSamples(Item,Day.Home,Day.Yard,Day.Cooking.Mask());
    if(Audio.IsEmpty())return;
    // Keep a single voice outside the looping layers. A fresh queue isolates rapid retriggers.
    CookingVoice=Item==Farm::Aim::Pot;
    PlaySamples(CottageVoice,Audio,Prefs.Volume);
    CottageVoiceLeft=float(Audio.Num())/Rate;
}
bool AWalker::PlayNearStrike(UAudioComponent* Voice)
{
    if(Prefs.Volume<=0 || Sketch || Menu>=0)return false;
    auto Audio=ObjectSamples(Farm::Aim::Bell,Day.Home,Day.Yard,Day.Cooking.Mask());
    // The original waveform begins with the pull. The contact has already happened.
    Audio.RemoveAt(0,int(Rate*Farm::Nearby::Bells::Contact),EAllowShrinking::No);
    PlaySamples(Voice,Audio,Prefs.Volume);
    return Voice->IsPlaying();
}
Farm::WindowWind::Mix AWalker::UpdateWeatherSound(bool Paused)
{
    // Reuse the one wind bed. Listen at this opening even after using another pair.
    const auto& Loft=LoftWindow::Windows[0];
    const auto* Panel=Parts.FindChecked(LoftWindow::Leaf(0,-1)).Get();
    const double Aperture=FRotator::NormalizeAxis(Loft.Yaw-Panel->GetRelativeRotation().Yaw)/90.;
    const double EarDistance=FVector::Distance(Eye->GetComponentLocation(),Loft.Center);
    UpdateRainSound(Paused,Aperture,EarDistance);
    return Farm::WindowWind::Levels(Storm.Breeze.Gust,
        Aperture,EarDistance,Day.Inside,Position.Z>=340.);
}

void AWalker::UpdateAudio(float Dt)
{
    if(NearScene)UpdateNearVoices(Dt);
    auto& Foley=Day.Foley;
    if(HomesteadVoice){
        const bool Start=Foley.Advance({Day.Time,Day.Loft,Day.Bucket,Day.ShutterStart,
            Day.ClosedShutters.Contains(Day.ShutterIndex),Day.Ewe.Holding==Farm::Supply::Blanket,
            Day.Tuck,Day.Withdrawing?0.:Day.StrokeLeft,Day.WoolReturnedAt},Prefs.Volume>0);
        if(Start){
            if(Foley.Playing==Farm::HomesteadSound::Cue::Lower&&!Foley.Landing)HomesteadVoice->Stop();
            else PlaySamples(HomesteadVoice,ContactSamples(Foley),Prefs.Volume);
            using Cue=Farm::HomesteadSound::Cue;
            if(Foley.Playing==Cue::Open||Foley.Playing==Cue::Close)++Day.ShutterStarts;
        }
        if(Foley.Left>0.){
            HomesteadVoice->SetVolumeMultiplier(Prefs.Volume);
            HomesteadVoice->SetPaused(Dt==0);
        }else if(HomesteadVoice->GetPlayState()!=EAudioComponentPlayState::Stopped)HomesteadVoice->Stop();
    }
    // Procedural waves produce silence after the queue empties until explicitly stopped.
    if(CottageVoice&&(CottageVoiceLeft>0||CottageVoice->IsPlaying())){
        const bool Cancelled=CookingVoice&&!Day.Cooking.Active();
        CottageVoiceLeft=Prefs.Volume>0&&!Cancelled?FMath::Max(0.f,CottageVoiceLeft-Dt):0.f;
        if(CottageVoiceLeft<=0){CookingVoice=false;CottageVoice->Stop();}
        else{
            CottageVoice->SetVolumeMultiplier(Prefs.Volume);
            CottageVoice->SetPaused(Dt==0);
        }
    }
    if(Prefs.Interval<=0){Day.SongTime=0;Day.SongIn=0;}
    else if(Day.SongTime>0)
    {
        Day.SongTime=FMath::Max(0.,Day.SongTime-Dt);
        if(Day.SongTime<=0)Day.SongIn=Prefs.Interval*60;
    }
    else
    {
        Day.SongIn-=Dt;
        if(Day.SongIn<=0)
        {
            Day.SongTime=TuneSeconds;++Day.Songs;
            if(Cursors.Num()>5){Cursors[5]=0;Waves[5]->ResetAudio();}
        }
    }
    double Dist=FMath::Min(Farm::Valley::Lake(Farm::XY(Position)),Farm::Valley::CreekSide(Farm::XY(Position)));
    double H=Prefs.Preview>=0?Prefs.Preview:FMath::Fmod(Day.Hour,24.);
    double Outside=Day.Inside?.19:1.;
    // The forest follows the wooded bends beyond the bridge. Market work
    // carries a little way down the lane, dying away before the river.
    const bool OnRoad=!Day.Inside&&Position.X<-5900;
    double Market=0,Forest=0,Birds=0;
    if(OnRoad){
        double Daylight=Farm::Ease(5.3,7,H)*Farm::Ease(20.6,18.9,H);
        double Square=(Farm::XY(Position)-Farm::Point(-13425,-390)).Size();
        Market=Farm::Ease(2180,600,Square)*Daylight;
        Forest=Farm::Ease(-5900,-7430,Position.X)*Farm::Ease(-12100,-10550,Position.X)
            *Farm::Ease(1940,690,FMath::Abs(Position.Y+346));
        Birds=Forest*Daylight;
    }
    const auto Opening=UpdateWeatherSound(Dt<=0);
    if(LocalSound)UpdatePlaceAudio(Dt,Day.Inside?0.:RiverGain(Farm::XY(Position)),Samples[RiverLayer]);
    double Levels[]={Opening.Wind,H>5&&H<20?Opening.DayBirds:0.,
                     Outside*FMath::Max(1-Farm::Ease(60,980,Dist),Farm::Ease(0,.32,Day.Pour)*Farm::Ease(0,.33,1.2-Day.Pour)),
                     Day.Inside?.7:0.,Day.Crouched?.31:.58,Day.SongTime>0?Prefs.Music:0.,
                     0.,Market,Forest,Birds};
    Levels[1]*=1-.78*Birds;
    // Pause once on leaving the road. At home no additional waves need feeding.
    const int Count=OnRoad||MarketGain>0||ForestGain>0?Sounds.Num():FMath::Min(Sounds.Num(),MarketLayer);
    MarketGain=ForestGain=0;
    for(int I=0;I<Count;++I)
    {
        if(I==RiverLayer)continue;
        auto* A=Sounds[I].Get();
        const float Gain=Levels[I]*Prefs.Volume;
        if(I==StepsLayer){
            auto* W=Waves[I].Get();
            // The contact carries the material, even after an edge crossing.
            const int Step=Dt>0||Gain<=0?Foley.Footstep(Day.Time,Day.StepsTaken,Gain>0):-1;
            if(Step>=0){
                W->ResetAudio();
                W->QueueAudio(Samples[I].GetData()+Step*StepBytes,StepBytes);
            }
            A->SetVolumeMultiplier(Gain);
            A->SetPaused(!Dt||Day.Time>=Foley.StepEnd);
            continue;
        }
        if(!Dt||(I>=MarketLayer&&Gain<=0)){
            A->SetPaused(true);
            continue;
        }
        A->SetVolumeMultiplier(Gain);
        A->SetPaused(false);
        if(I==MarketLayer)MarketGain=Gain;
        if(I==ForestLayer)ForestGain=Gain;
        auto* W=Waves[I].Get();
        auto& Buf=Samples[I];
        auto& Cursor=Cursors[I];
        if(W->GetAvailableAudioByteCount()<8192){
            int N=FMath::Min(Buf.Num()-Cursor,12288);
            W->QueueAudio(Buf.GetData()+Cursor,N);
            Cursor=(Cursor+N)%Buf.Num();
        }
    }
}
