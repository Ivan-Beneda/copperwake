#include "Score.h"

namespace Wake
{
namespace
{
constexpr int Eighth=6000; // 6/8 in double time, 80 dotted quarters per minute
constexpr int Harmony[8][5] {
    {38,45,54,57,64}, {33,45,52,59,61}, {35,42,50,54,61}, {31,43,50,54,59},
    {38,45,52,57,62}, {30,42,49,57,61}, {31,43,50,59,62}, {33,40,52,57,61}
};
constexpr int Song[8][6] {
    {74,0,81,78,0,76}, {73,0,71,69,0,0}, {66,0,69,74,0,78}, {76,74,0,71,0,0},
    {69,0,74,76,0,81}, {78,0,76,73,0,0}, {71,69,0,67,0,71}, {69,0,0,73,0,0}
};

double wave(double phase)
{
    return std::sin(phase);
}

int16_t sample(double x)
{
    const double v=x/(1+std::abs(x)*.68);
    return int16_t(31000*limit(v,-1.,1.));
}
}

double Score::noise()
{
    random^=random<<13;
    random^=random>>17;
    random^=random<<5;
    return double(random&0xffffu)/32768.-1.;
}

void Score::tone(Sound sound,int note,double volume,double seconds,double pan,
                 double delay,bool backing,double bend)
{
    unsigned slot=recycle;
    for (unsigned j=0;j<Max;++j)
    {
        const unsigned id=(recycle+j)%Max;
        if (voices[id].duration==0) { slot=id; break; }
    }
    recycle=(slot+1)%Max;
    auto& v=voices[slot];
    v=Voice{};
    v.sound=sound;
    v.duration=int(seconds*Rate);
    v.age=-int(delay*Rate);
    v.peak=volume;
    v.left=std::sqrt(.5-pan*.5);
    v.right=std::sqrt(.5+pan*.5);
    v.backing=backing;
    if (backing && minor && (note%12==1 || note%12==6 || note%12==11)) --note;
    v.increment=Circle*440*std::exp2((note-69)/12.)/Rate;
    v.curve=bend*v.increment/v.duration;
}

void Score::measure(int beat,int passage)
{
    const int j=beat%6;
    const int bar=(beat/6)%16;
    const int part=bar%8;
    const int* chord=Harmony[part];
    if (!j)
    {
        tone(Sound::Reed,chord[0],.169,2.52,-.126,0,true);
        tone(Sound::Reed,chord[2],.067,2.81,.383,.017,true);
        tone(Sound::Reed,chord[3],.056,2.607,-.47,.081,true);
    }
    if (j==3 || (!j && passage>=1))
        tone(Sound::Pluck,chord[1],.104,.731,.08,0,true);
    if (j%3!=0)
    {
        const int degree=j==1?2:j==2?4:j==4?3:2;
        tone(Sound::Pluck,chord[degree],j%3==1?.077:.053,
             .782,j%2==0?-.427:.47,.009,true);
    }
    int note=Song[part][j];
    if (bar>=8 && note && j!=0) note=j==3?chord[4]+12:0;
    if (note)
        tone(Sound::Bell,note,.092,.969+(j==3?.811:.0),.216*std::sin(bar+.2),.034,true);
    if (passage>1 && j==4)
        tone(Sound::Bell,chord[4]+12,.036,1.08,-.541,.121,true);
    if (passage==3 && (j==0 || j==3))
        tone(Sound::Thump,chord[0],.131,.49,-.148,0,true,-.56);
}

void Score::click(bool accept)
{
    tone(Sound::Pluck,accept?78:69,accept?.174:.084,accept?.267:.137,.03,0);
    if (accept) tone(Sound::Chime,81,.088,.318,-.21,.061);
}

void Score::play(const Journey& run,uint32_t events)
{
    if (events&StepSound)
    {
        const int phase=++stepNumber%4;
        tone(Sound::Thump,phase==1?61:56,.071,.061,phase%2?.17:-.17,0,false,-.42);
        tone(Sound::Pluck,phase==1?84:83,.026,.057,-.09,.008);
    }
    if (events&Jump)
    {
        tone(Sound::Chime,59,.168,.192,.03,0,false,.89);
        tone(Sound::Whoosh,65,.045,.147,.122,.008);
    }
    if ((events&Lift) && run.onTrail() && run.spent)
    {
        tone(Sound::Thump,44,.12,.19,.076,0,false,-.32);
        tone(Sound::Whoosh,55,.169,.531,-.113,.016);
    }
    else if (events&Lift)
    {
        for (int i=0;i<5;++i) tone(Sound::Pluck,54+5*i,.154,.401,i*.183-.491,.038*i);
        tone(Sound::Whoosh,57,.136,.819,.082);
    }
    if (events&Unfold) tone(Sound::Whoosh,66,.121,.381,-.142);
    if (events&Land)
    {
        tone(Sound::Thump,52,.094+.146*run.squash,.132,.066,0,false,-.49);
        tone(Sound::Pluck,72,.067,.117,-.185,.018);
    }
    if (events&Pickup)
    {
        const int phrase[6] {74,76,78,81,83,81};
        const int note=phrase[count(run.onTrail()?run.lanterns:run.save.shards)%6];
        tone(Sound::Bell,note,.169,.462,.157);
        tone(Sound::Bell,note+7,.096,.571,-.277,.079);
    }
    if (events&Stamp)
    {
        // The soft thump is the seal closing. Each stop adds the next note.
        constexpr int routeNotes[7] {66,69,71,74,78,81,86};
        const int pitch=routeNotes[(run.stamped+6)%7];
        tone(Sound::Thump,51,.188,.107,-.13,0,false,-.59);
        tone(Sound::Pluck,pitch,.234,.36,.19,.034);
        if (run.posted())
            for (int j=0;j<4;++j)
                tone(Sound::Bell,routeNotes[j+2],.151,.77,.13*j-.21,.116+j*.084);
    }
    if (events&Ring)
    {
        for (int i=0;i<4;++i)
            tone(Sound::Chime,66+i*5,.106,.65,-.48+i*.272,.048*i);
    }
    if (events&Chime)
    {
        const int played=run.save.notes?run.save.notes-1:2;
        const int score[3] {66,71,74};
        tone(Sound::Bell,run.arranging?76:score[played],run.arranging?.113:.241,.859,.077);
    }
    if (events&Miss)
    {
        tone(Sound::Pluck,63,.164,.381,.0);
        tone(Sound::Pluck,58,.177,.418,.0,.137);
    }
    if (events&(Engage|Hint)) click(true);
    if (events&Rotate)
    {
        tone(Sound::Thump,61,.19,.148,.11);
        tone(Sound::Pluck,78,.15,.197,-.148,.09);
    }
    if (run.onTrail() && (events&Finish))
    {
        tone(Sound::Whale,46,.251,2.597,.393,.07,false,-.273);
        if (run.reunited) tone(Sound::Whale,56,.167,1.617,-.497,.927,false,.171);
    }
    else if (events&Activate)
    {
        const int chord[7] {62,66,69,74,78,81,86};
        for (int j=0;j<((events&Finish)?7:4);++j)
            tone(Sound::Bell,chord[j],.177,1.43+j*.082,-.47+j*.156,.089*j);
    }
    if (events&Recover) tone(Sound::Whoosh,58,.094,.761,-.08);
    if (events&Reappear) tone(Sound::Reed,74,.122,.764,.141);
}

void Score::mix(int16_t* output,int frames,double music,double effects,int passage,
                double flight,bool rested,bool moonlight)
{
    minor=moonlight;
    for (int i=0;i<frames;++i,++cursor)
    {
        if (cursor%Eighth==0) measure(int((cursor/Eighth)%96),passage);
        const double randomSample=noise();
        wind+=(flight-wind)*.0011;
        level+=(music*(rested?.609:1.)-level)*.002;
        effectLevel+=(effects-effectLevel)*.002;
        wash+=(randomSample-wash)*.177;
        soft+=(wash-soft)*.042;
        const double breeze=effectLevel*(wash-soft)*(.017+wind*.104);
        double left=breeze*.786,right=breeze;
        for (auto& v:voices)
        {
            if (!v.duration) continue;
            const int age=v.age++;
            if (age<0) continue;
            if (age>=v.duration) { v.duration=0; continue; }
            const double t=double(age)/v.duration;
            const double time=double(age)/Rate;
            const double beat=v.phase;
            const double tail=1.-t;
            double levelNow=tail*tail;
            double amount=0;
            switch (v.sound)
            {
                case Sound::Bell:
                    amount=wave(beat)+.279*tail*wave(beat*2.013)+.069*tail*wave(beat*4.039);
                    levelNow*=limit(time*277);
                    break;
                case Sound::Chime:
                    amount=wave(beat)+.28*tail*wave(beat*2);
                    levelNow*=limit(time*121);
                    break;
                case Sound::Pluck:
                    amount=wave(beat)+.281*tail*wave(beat*2.035)+.18*tail*wave(beat*3);
                    levelNow*=tail*limit(time*471);
                    break;
                case Sound::Reed:
                    amount=wave(beat)+.329*wave(beat*1.0037)+.148*wave(beat*2.007);
                    levelNow=tail*smooth(t*6.);
                    break;
                case Sound::Thump:
                    amount=wave(beat)+.244*randomSample;
                    levelNow*=tail*limit(time*474);
                    break;
                case Sound::Whale:
                {
                    const double throat=beat+17.9*wave(t*Circle)+.127*wave(time*26.53);
                    amount=.806*wave(throat)+.327*wave(1.997*throat)+.085*wave(3.018*throat)+.16*soft;
                    levelNow=smooth(t*5.11)*smooth(tail*2.983);
                    break;
                }
                case Sound::Whoosh:
                    amount=soft*2.24+wash*.718;
                    levelNow=tail*limit(time*13.8);
                    break;
            }
            const double value=amount*v.peak*levelNow*(v.backing?level:effectLevel);
            left+=value*v.left;
            right+=value*v.right;
            v.phase+=v.increment;
            v.increment+=v.curve;
        }
        const int at=int(cursor%echoFrames);
        const double returnA=echoLeft[at],returnB=echoRight[at];
        echoLeft[at]=float(left+returnB*.363);
        echoRight[at]=float(right+returnA*.378);
        output[2*i]=sample((left+returnB*.206)*1.471);
        output[2*i+1]=sample((right+returnA*.206)*1.471);
    }
}
}
