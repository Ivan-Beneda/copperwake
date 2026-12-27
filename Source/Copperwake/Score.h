#pragma once

#include "Journey.h"

namespace Wake
{
// Stereo PCM from an original little music box. Both the real-time audio
// component and the deterministic capture use these same voices.
class Score
{
public:
    static constexpr int Rate=24000;
    void play(const Journey& run,uint32_t events);
    void click(bool accept);
    void mix(int16_t* output,int frames,double music,double effects,int passage,
             double flight,bool rested,bool moonlight=false);
private:
    enum class Sound { Bell, Reed, Thump, Pluck, Whoosh, Chime, Whale };
    struct Voice
    {
        Sound sound=Sound::Bell;
        int age=0,duration=0;
        double phase=0,increment=0,curve=0;
        double peak=0,left=0,right=0;
        bool backing=false;
    };
    static constexpr int Max=32;
    std::array<Voice,Max> voices;
    unsigned recycle=0,stepNumber=0;
    bool minor=false;
    uint32_t random=936181;
    int64_t cursor=0;
    double wind=0,wash=0,soft=0;
    double level=.6,effectLevel=.8;
    static constexpr int echoFrames=9253;
    std::array<float,echoFrames> echoLeft {},echoRight {};
    double noise();
    void tone(Sound sound,int note,double volume,double seconds,double pan=0,
              double delay=0,bool backing=false,double bend=0);
    void measure(int beat,int passage);
};
}
