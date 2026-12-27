#include "Journey.h"
#include "FlightTrace.h"
#include "Wayfinder.h"
#include "Score.h"
#include "../art/hero/PoseChecks.h"
#include <cstdlib>
#include <iostream>
#include <vector>

using namespace Wake;

static void require(bool test, const char* message)
{
    if (!test)
    {
        std::cerr << "Failure: " << message << '\n';
        std::exit(1);
    }
}

static Journey leaveEdge()
{
    Journey s;
    Controls a;
    a.movement = {0, 1, 0};
    for (int i=0; i<200 && s.pad==0; ++i) s.tick(a);
    require(s.pad==-1 && s.feet.y > 4, "walked off opening platform");
    return s;
}

static void movement()
{
    Journey s;
    Controls a;
    a.movement = {1,1,0};
    for (int i=0; i<60; ++i) s.tick(a);
    require(std::abs(s.velocity.along()-speedFor(1)) < .001, "diagonal speed cap");
    for (int i=0; i<16; ++i) s.tick({});
    require(s.velocity.length() < .001, "stops on the floor");
    for (int wait : {7,21})
    {
        s = leaveEdge();
        for (int i=0; i<wait; ++i) s.tick({});
        s.tick(Controls{{},true,true});
        require(bool(s.events & Jump) == (wait==7), "jump grace ends");
    }
    s = Journey{};
    s.tick(Controls{{},true,true});
    for (int i=0; i<165 && !(s.velocity.z < 0 && s.feet.z < .39); ++i) s.tick({});
    require(s.pad==-1, "approaching floor");
    s.tick(Controls{{},true,false});
    bool queued = false;
    for (int i=0; i<12; ++i) { s.tick({}); queued |= (s.events & Jump) != 0; }
    require(queued && s.velocity.z > 0, "queued jump lands and launches");
    s = leaveEdge();
    for (int i=0; i<270; ++i) s.tick({});
    require(s.pad == 0 && s.save.rescues == 1 && s.velocity.length() < .01, "automatic recall");
    std::cout << "Movement, grace interval, buffer and rescue passed\n";
}

static void rings()
{
    int solvable = 0;
    for (int original=0; original<64; ++original)
    {
        int position = original;
        const bool reachable = !original || clueFor(original) >= 0;
        if (reachable) ++solvable;
        for (int i=0; reachable && i<10 && position; ++i)
            position = rotateBands(position, clueFor(position));
        require((position==0)==reachable, "every hint leads to alignment");
        for (int i=0; i<3; ++i)
        {
            int copy = original;
            for (int n=0; n<4; ++n) copy = rotateBands(copy, i);
            require(copy==original, "quarter-turn cycle");
        }
    }
    require(solvable == 32, "puzzle parity");
    require(!valid(Progress{3,0}), "impossible checkpoint");
    require(!valid(Progress{1, 10, 4}), "invalid note index");
    require(!valid(Progress{2, 15, 0, 1}), "impossible ring parity");
    Journey s;
    s.begin(Progress{2,15});
    s.tick(Controls{{},false,false,true});
    require(s.arranging, "alignment mode");
    Controls a;
    a.clue = true;
    s.tick(a);
    require(s.highlighted==clueFor(s.save.bands), "guided crank");
    a = {};
    a.use = true;
    s.tick(a);
    require(s.save.bands != 25, "rotate two linked bands");
    a = {};
    a.reset = true;
    s.tick(a);
    require(s.save.bands==25, "reset alignment");
    a = {};
    a.leave = true;
    s.tick(a);
    require(!s.arranging, "exit alignment");
    std::cout << "64 ring states and save validation passed\n";
}

static Journey route(Progress start, bool detours, std::vector<Progress>* stops = nullptr, bool night = false)
{
    Journey s;
    s.begin(start,night);
    Wayfinder guide(detours);
    int jumpCount=0, lifts=0, losses=0;
    int previous=-1;
    for (int i=0; i<26000 && !s.completed(); ++i)
    {
        const auto controls = guide.drive(s);
        s.tick(controls);
        require(valid(s.save), "checkpoint remains valid throughout");
        if ((s.events & Saved) && stops) stops->push_back(s.save);
        if (s.events & Jump) ++jumpCount;
        if (s.events & Lift) ++lifts;
        if (s.events & Recover)
        {
            std::cerr << "Missed from " << previous << " towards " << guide.target()
                      << " feet " << s.feet.x << " / " << s.feet.y << " / " << s.feet.z
                      << " time " << s.elapsed << '\n';
            if (++losses == 2) break;
        }
        if (s.pad >= 0) previous=s.pad;
    }
    if (losses || !s.completed())
    {
        std::cerr << "Stalled at " << s.pad << " trying " << guide.target()
                  << " stage " << s.save.passage << " camp " << s.save.camp
                  << " feet " << s.feet.x << " / " << s.feet.y << " / " << s.feet.z << '\n';
    }
    require(s.completed() && !losses, "complete uninterrupted traversal");
    if (start.ticks == 0)
    {
        std::cout << "Completed in " << s.save.ticks << " ticks with " << jumpCount << " jumps, "
                  << lifts << " lifts, " << count(s.save.shards) << " shards and "
                  << count(s.save.rings) << " halos\n";
        require(lifts==2 && jumpCount>=13 && s.wingTime>2, "traversal mechanics");
        if (detours) require(count(s.save.shards)==ShardCount, "all shards accessible");
        require(count(s.save.rings)==GateCount, "all halos accessible");
    }
    return s;
}

static void humanTiming()
{
    // A novice can follow the opening with just forward movement and three
    // short taps. Hold and release are both forgiving at ordinary frame rates.
    for (const int held : {3,12,24,39})
    {
        for (const double edge : {.3,.62,.94})
        {
            Journey s;
            int jumped=-1, jumps=0;
            for (int i=0;i<820 && s.pad!=3 && !s.rescue;++i)
            {
                Controls c;
                c.movement={1,0,0};
                if (s.pad>=0 && s.pad!=jumped)
                {
                    if (s.platform(s.pad).x+Islands[s.pad].radius-s.feet.x<=edge)
                    {
                        jumped=s.pad;
                        ++jumps;
                        c.press=true;
                    }
                }
                c.hold=c.press || (s.pad==-1 && s.air*Hertz<held);
                s.tick(c);
            }
            require(s.pad==3 && jumps==3, "three ordinary forward taps");
        }
    }
    Journey s;
    s.begin(Progress{1,7});
    s.relaxed=true;
    int caught=0;
    for (int i=0;i<555 && s.pad!=8;++i)
    {
        Controls c;
        c.movement={1,0,0};
        c.press=s.pad==7 && s.feet.x>36.2;
        c.hold=true;
        s.tick(c);
        if (s.below()==8 && s.pad<0 && !s.spread) ++caught;
    }
    require(s.pad==8 && s.save.rings==1 && caught>0, "assisted crossing folds over dry land");
    std::cout << "12 opening timings and the assisted first glide passed\n";
}

static Controls digitalInput(const Journey& s, Wayfinder& pilot)
{
    auto a=pilot.drive(s);
    const int goal=pilot.target();
    const auto glide=[](int start)
    {
        return start==7 || start==11 || start==17 || start==19;
    };
    if (s.pad>=0 && goal>=0 && goal!=s.pad && !s.arranging &&
        s.turning<=0 && !(s.pad>=3 && s.pad<7))
    {
        const Point d=(s.platform(goal,.7)-s.feet).ground();
        const double rim=Islands[s.pad].radius-(s.feet-s.platform(s.pad)).along();
        const bool ready=d.along()<4.25 || rim<(glide(s.pad)?1.26:.708);
        if (ready && d.unit().dot(s.velocity.ground().unit())>.69) a.press=true;
        if (a.press) a.hold=true;
    }
    if (s.pad<0)
        a.hold=glide(s.departed) ? (s.feet-s.platform(goal)).along()>1.277 : s.air<.224;
    auto key=[](double value){ return std::abs(value)>.359 ? (value<0 ? -1. : 1.) : 0.; };
    if (a.movement.along()>.433) a.movement={key(a.movement.x),key(a.movement.y),0};
    else a.movement={};
    return a;
}

static void swallow()
{
    int total=0;
    for (int course=0;course<RunCount;++course)
    {
        FlightTrace reference;
        for (int delay : {0,70,FlightTrace::Capacity*7})
        {
            Wayfinder pilot;
            Journey flight;
            flight.beginRun(course);
            FlightTrace trace;
            trace.begin(flight);
            std::vector<Point> truth{flight.feet};
            int marks=0;
            while (!flight.posted() && flight.save.ticks<delay+5000 && !flight.rescue)
            {
                if (flight.save.ticks<delay) flight.tick({});
                else flight.tick(pilot.drive(flight));
                trace.push(flight);
                truth.push_back(flight.feet);
                if (flight.events&Stamp)
                {
                    require(trace.splits[marks]==flight.save.ticks,"split tick includes the actual stamp");
                    ++marks;
                }
            }
            require(trace.ready() && marks==Runs[course].length && trace.splits[marks-1]==trace.duration,
                    "recorded a clean flight");
            require(trace.samples()<=FlightTrace::Capacity,"bounded replay samples");
            for (int i=0;i<=trace.duration;++i)
            {
                const double margin=(delay>6000)?.46:.224;
                require((truth[i]-trace.at(i)).length()<margin,"interpolation error stays local");
                ++total;
            }
            require((truth.back()-trace.at(trace.duration+80)).length()<.001 &&
                    (truth.front()-trace.at(-40)).length()<.001,"clamped playback");
            require(reference.offer(trace)==(delay==0),"only a faster route replaces the recording");
        }
        Journey retry;
        retry.beginRun(course);
        FlightTrace broken;
        broken.begin(retry);
        Controls back;
        back.recall=true;
        retry.tick(back);
        broken.push(retry);
        Wayfinder pilot;
        while (!retry.posted() && retry.save.ticks<5000)
        {
            retry.tick(pilot.drive(retry));
            broken.push(retry);
        }
        require(retry.posted() && !broken.ready() && !reference.offer(broken),
                "a recall never records a teleport or replaces the clean run");
    }
    std::cout << total << " paper swallow positions compared, including slow attempts and recalls\n";
}

static void stampRuns()
{
    Journey s;
    require(!s.beginRun(-1) && !s.beginRun(RunCount) && !s.training(), "run bounds");
    int total=0;
    for (int routeId=0;routeId<RunCount;++routeId)
    {
        const auto& routeInfo=Runs[routeId];
        total+=routeInfo.length;
        for (int cadence : {1,4,10})
        for (bool relaxed : {false,true})
        {
            Wayfinder pilot;
            require(s.beginRun(routeId) && s.pad==routeInfo.start, "route starts at the right post");
            s.relaxed=relaxed;
            int marks=0, ringsSeen=0;
            for (int n=0;n<6000 && !s.posted() && !s.rescue;n+=cadence)
            {
                auto a=cadence==1 ? pilot.drive(s) : digitalInput(s,pilot);
                for (int tick=0;tick<cadence && !s.posted() && !s.rescue;++tick)
                {
                    a.use=true; // old station switches must stay inert during practice
                    const int target=s.nextPost();
                    s.tick(a);
                    a.press=false;
                    if (s.events & Stamp)
                    {
                        require(target==routeInfo.stops[marks] && target==s.pad &&
                                s.stamped==marks+1 && s.checkpoint()==target, "ordered stamps only");
                        ++marks;
                        Journey recovery=s;
                        if (!s.posted())
                        {
                            Controls back;
                            back.recall=true;
                            recovery.tick(back);
                            for(int k=0;k<110 && recovery.rescue>0;++k) recovery.tick({});
                            require(recovery.pad==target && recovery.save.rescues==1 &&
                                    recovery.stamped==marks && recovery.nextPost()==s.nextPost() &&
                                    (recovery.feet-recovery.spawn(target)).length()<.001, "return to last stamp");
                        }
                    }
                    if (s.events & Ring) ++ringsSeen;
                    require(valid(s.save) && s.save.passage==routeId && !s.save.shards && !s.canUse() &&
                            !(s.events & (Finish|Pickup|Saved|Activate)), "delivery progress isolated");
                }
            }
            if (!s.posted() || s.grade()!=3 || s.save.rescues)
                std::cerr << "Run " << routeId << " cadence " << cadence << " assist " << relaxed
                          << " stamps " << marks << " pad " << s.pad << " target " << s.nextPost()
                          << " ticks " << s.save.ticks << '\n';
            require(s.posted() && marks==routeInfo.length && !s.save.rescues && s.grade()==3,
                    "stamp run at pace");
            require(ringsSeen==(routeId>0 ? 1 : 0), "required flight gate");
            const int duration=s.save.ticks;
            if (cadence==1 && !relaxed)
                std::cout << "Run " << routeId+1 << " " << duration << " ticks, " << marks << " stamps\n";
            s.tick(Controls{{1,0,0},true,true});
            require(s.save.ticks==duration && !s.events, "single receipt and stopped watch");
            s.save.ticks=(routeInfo.parSeconds+1)*Hertz;
            require(s.grade()==2 && !s.expired(), "no deadline");
            ++s.save.rescues;
            require(s.grade()==1, "completion after retries");
        }
    }
    require(total==23,"stamp count");
    s.beginRun(0);
    s.pad=21;
    s.feet=s.platform(21);
    for(int k=0;k<2*StampTicks;++k) s.tick({});
    require(!s.stamped,"cannot skip an earlier stop");
    s.pad=1;
    s.feet=s.platform(1);
    for (int k=1;k<StampTicks;++k) s.tick({});
    require(!s.stamped && s.dwell==StampTicks-1,"a single touch is not enough");
    s.feet.y+=1.2;
    s.tick({});
    require(!s.stamped && !s.dwell,"must remain inside the mark");
    s.beginRun(1);
    s.feet=Halos[0].centre+Point{-.103,-2.36,0};
    s.velocity={5.84,0,0};
    s.pad=-1;
    s.tick(Controls{{1,0,0},false,true});
    require((s.events & GateMiss) && s.rescue>0 && s.needsGate(), "missed hoop returns to launch");
    s.beginRun(1);
    s.pad=8;
    s.feet=s.platform(8);
    for(int k=0;k<2*StampTicks;++k) s.tick({});
    require(!s.stamped && s.needsGate(),"cannot bypass the required hoop");
    s.begin(Progress{1,7});
    require(!s.training() && s.pad==7 && !s.stamped,"return to a standard delivery");
    std::cout << "23 stamps, three gates and 24 input runs passed\n";
}

static void digitalControls()
{
    // Use only keyboard-like input: eight directions or stop, an edge
    // press, a timed hold and ordinary interactions. Sample both a 30 Hz
    // input stream and a slower twelve decisions per second.
    for (int cadence : {4,10})
    for (bool relaxed : {false,true})
    for (bool night : {false,true})
    for (bool complete : {false,true})
    {
        Wayfinder pilot(complete);
        Journey s;
        s.begin({},night);
        s.relaxed=relaxed;
        for (int i=0;i<21600 && !s.completed() && !s.expired() && !s.rescue;i+=cadence)
        {
            auto a=digitalInput(s,pilot);
            for (int tick=0;tick<cadence && !s.completed() && !s.rescue;++tick)
            {
                s.tick(a);
                a.press=a.use=false;
                a.select=0;
            }
        }
        require(s.completed() && !s.save.rescues, "discrete keyboard route");
        if (complete) require(count(s.save.shards)==ShardCount, "all shards on digital controls");
        if (night) require(count(s.save.rings)==GateCount, "all night halos on digital controls");
    }
    std::cout << "16 digital routes passed at 30 and 12 decisions per second\n";
}

static void chimes()
{
    for (bool night : {false,true})
    {
        Journey s;
        s.begin(Progress{1,10},night);
        const int first=s.tune(0), second=s.tune(1), third=s.tune(2);
        auto play=[&](int note)
        {
            s.feet=Pedals[note];
            Controls input;
            input.use=true;
            s.tick(input);
        };
        play(second);
        require((s.events & Miss) && s.save.notes==0, "later note cannot open the next passage");
        play(first);
        play(second);
        play(first);
        require((s.events & Miss) && s.save.notes==1, "recognize a repeated first note");
        play(second);
        Progress partial=s.save;
        require(valid(partial), "saving an incomplete melody");
        s.begin(partial,night);
        require(s.pad==10 && s.save.notes==2, "resume on the last chime");
        play(third);
        require(s.save.passage==2 && !s.save.notes && (s.events & Activate), "complete the melody");
        require((s.save.bands==2)==night && valid(s.save), "open the correct clock variation");
        partial.notes=3;
        s.begin(partial,night);
        require(s.pad==0 && !s.save.notes, "fall back safely on invalid saved notes");
    }
    std::cout << "Day and night chimes, wrong notes and partial saves passed\n";
}

static void nightRoute()
{
    const Journey quick=route({},false,nullptr,true);
    const Journey full=route({},true,nullptr,true);
    require(quick.remaining()>0 && full.remaining()>0, "night couriers arrive before the deadline");
    require(full.remaining()+full.save.ticks==(NightSeconds+6*ExtraSeconds)*Hertz,
            "six hidden shards buy time");
    Journey s;
    s.begin({},true);
    require(s.tune(0)!=Melody[0] && s.tune(1)!=Melody[1], "new sky chimes");
    s.save.ticks=NightSeconds*Hertz-1;
    s.tick({});
    require(s.expired() && s.remaining()==0, "the challenge reaches midnight");
    const auto at=s.feet;
    s.tick(Controls{{1,0,0},true,true});
    require((s.feet-at).length()==0, "time stops at midnight");
    s.begin(Progress{1,7},true);
    s.feet=Halos[0].centre+Point{-.103,-2.36,0};
    s.velocity={5.84,0,0};
    s.pad=-1;
    s.tick(Controls{{1,0,0},false,true});
    require((s.events & GateMiss) && s.rescue>0 && !s.save.rings, "missed gate triggers a retry");
    std::cout << "Moon Post clock, bonus time and missed halo passed\n";
}

static void stampSounds()
{
    int peak=0,distinct=0;
    for (int id=0;id<RunCount;++id)
    {
        Score full,quiet;
        Journey s;
        Wayfinder pilot;
        s.beginRun(id);
        int tail=0;
        int64_t change=0;
        for (int frame=0;frame<800 && tail<40;++frame)
        {
            bool strike=false;
            for (int i=0;i<4 && !s.posted();++i)
            {
                s.tick(pilot.drive(s));
                full.play(s,s.events);
                quiet.play(s,s.events & ~Stamp);
                strike|=bool(s.events & Stamp);
            }
            if (s.posted()) ++tail;
            std::array<int16_t,Score::Rate/15> a,b;
            full.mix(a.data(),Score::Rate/30,.6,.8,id,s.wing,s.posted());
            quiet.mix(b.data(),Score::Rate/30,.6,.8,id,s.wing,s.posted());
            int64_t delta=0;
            for (std::size_t i=0;i<a.size();++i)
            {
                const int v=std::abs(int(a[i]));
                if(v>peak) peak=v;
                delta+=std::abs(int(a[i])-int(b[i]));
            }
            if (strike && delta>5000) ++distinct;
            change+=delta;
        }
        require(s.posted() && tail==40 && change>10000000,"stamp cues audible in the PCM mix");
    }
    require(distinct==23 && peak>7000 && peak<30000,"23 cues with mix headroom");
    std::cout << distinct << " stamp sounds, stereo peak " << peak << "\n";
}

static void music()
{
    Score score;
    Journey s;
    Wayfinder navigator(true);
    int peak=0;
    int frames=0;
    int64_t total=0;
    double stereo=0;
    std::array<int16_t,Score::Rate/15> block;
    while (!s.completed() && frames<2400)
    {
        for (int i=0;i<4;++i)
        {
            s.tick(navigator.drive(s));
            score.play(s,s.events);
        }
        score.mix(block.data(),Score::Rate/30,.6,.8,s.save.passage,s.wing,false);
        for (std::size_t k=0;k<block.size();++k)
        {
            const int v=block[k];
            if (std::abs(v)>peak) peak=std::abs(v);
            total+=int64_t(v)*v;
            if (k%2) stereo+=std::abs(int(block[k])-int(block[k-1]));
        }
        ++frames;
    }
    const double rms=std::sqrt(double(total)/(frames*block.size()));
    require(peak>8400 && peak<30000 && rms>730 && rms<10000 && stereo>100000,
            "stereo score and effects are audible without clipping");
    std::cout << "Stereo PCM peak " << peak << ", RMS " << rms << "\n";
}

void starTrailTests();

int main()
{
    starTrailTests();
    require(CourierArt::checkPoses(), "courier motion");
    movement();
    rings();
    chimes();
    humanTiming();
    music();
    nightRoute();
    digitalControls();
    stampRuns();
    swallow();
    stampSounds();
    std::vector<Progress> stops;
    const Journey ordinary = route({},false,&stops);
    const Journey complete = route({},true);
    require(ordinary.save.ticks < complete.save.ticks, "optional route takes longer");
    for (const Progress& stop : stops)
        if (stop.passage < 4) route(stop,false);
    std::cout << "All " << stops.size() << " save points resumed successfully\n";
    return 0;
}
