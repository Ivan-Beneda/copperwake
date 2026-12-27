#include "Wayfinder.h"
#include "Score.h"

#include <cstdlib>
#include <iostream>
#include <unordered_map>

using namespace Wake;

namespace
{
void check(bool ok, const char* message)
{
    if (!ok) { std::cerr << "Whale Trail failure: " << message << '\n'; std::exit(1); }
}

// Exhaust every reachable prefix, including dead ends. This is independent
// of the game's Euler test and also verifies undo after arbitrary choices.
bool explore(const Trace& path, std::unordered_map<unsigned,bool>& cache)
{
    const unsigned key = (path.visited()<<4)|unsigned(path.node());
    const auto found = cache.find(key);
    if (found!=cache.end()) return found->second;
    bool possible = path.complete(), suggested = false;
    const int hint = path.hint();
    for (int n=0; n<path.chart().stars; ++n)
    {
        Trace next = path;
        if (!next.link(n)) continue;
        const bool ok = explore(next,cache);
        possible |= ok;
        if (n==hint) suggested = ok;
        check(next.undo() && next.visited()==path.visited() && next.choice()==n &&
              next.node()==path.node() && next.length()==path.length(),"exact undo");
    }
    check((possible && !path.complete()) ? suggested : hint==-1, "hint is extendable to completion");
    cache.emplace(key,possible);
    return possible;
}

void charts()
{
    std::size_t states = 0;
    int segments = 0;
    for (int i=0; i<FlightCount; ++i)
    {
        Trace trace;
        trace.open(i);
        const auto& c = trace.chart();
        check(c.stars>0 && c.stars<=ChartStars && c.lines>0 && c.lines<=ChartLines,
              "chart limits");
        for (int k=0; k<c.stars; ++k)
        {
            const SkyStar p = c.sky[k];
            check(p.x>=0 && p.x<=10 && p.y>=0 && p.y<=6, "printed inside the page");
            for (int n=0; n<k; ++n)
                check(p.x!=c.sky[n].x || p.y!=c.sky[n].y, "distinct buttons");
        }
        check(!trace.link(-1) && !trace.link(c.stars) && !trace.undo(), "off-grid input");
        for (int e=0; e<c.lines; ++e)
        {
            const int a = c.stroke[e], b = c.stroke[e+1];
            check(a!=b && trace.edgeTo(b)==e && trace.link(b) && !trace.link(a), "single-use edge");
        }
        check(trace.complete() && trace.choice()<0, "authored stroke");
        trace.reset();
        std::unordered_map<unsigned,bool> cache;
        check(explore(trace,cache),"solvable");
        states += cache.size();
        segments += c.lines;
    }
    std::cout << segments << " segments, " << states << " reachable puzzle states checked\n";
}

Controls keys(const Journey& s, Wayfinder& pilot)
{
    auto input = pilot.drive(s);
    const auto key=[](double v) { return std::abs(v)>.36 ? (v<0 ? -1. : 1.) : 0.; };
    if (input.movement.along()>.46) input.movement = {key(input.movement.x),key(input.movement.y),0};
    else input.movement = {};
    return input;
}

void flightTests()
{
    Journey s;
    check(!s.beginFlight(-1) && !s.beginFlight(FlightCount) && !s.onTrail(), "flight bounds");
    int failures = 0, rescues = 0, runs = 0;
    for (int id=0; id<FlightCount; ++id)
    for (int cadence : {1,4,10})
    for (bool assist : {false,true})
    for (bool detour : {false,true})
    {
        ++runs;
        check(s.beginFlight(id) && s.onTrail() && !s.training() && !s.night, "route isolation");
        s.relaxed = assist;
        Wayfinder pilot(detour);
        int lifts = 0, hits = 0;
        for (int n=0; n<22000 && !s.completed() && !s.rescue; n+=cadence)
        {
            auto a = cadence==1 ? pilot.drive(s) : keys(s,pilot);
            for (int tick=0; tick<cadence && !s.completed() && !s.rescue; ++tick)
            {
                const bool onChart = s.arranging;
                const int timer = s.save.ticks;
                s.tick(a);
                a.press=a.use=a.clue=a.recall=false;
                a.select=0;
                check(!onChart || s.save.ticks==timer, "no time pressure at the chart table");
                check(valid(s.save) && !s.save.passage && !s.save.shards && !s.save.rings, "original save untouched");
                if ((s.events & Lift) && s.spent) ++lifts;
                if (s.events & Pickup) ++hits;
                if (s.events & Saved)
                {
                    Journey retry = s;
                    Controls back;
                    back.recall = true;
                    retry.tick(back);
                    for (int k=0; k<110 && retry.rescue>0; ++k) retry.tick({});
                    check(retry.pad==s.waypoint && !retry.spent && retry.lanterns==s.lanterns &&
                          retry.save.rescues==1 && (retry.feet-retry.spawn(s.waypoint)).length()<.001,
                          "return to moving checkpoint");
                    ++rescues;
                }
            }
        }
        if (cadence==1 && !assist && detour)
            std::cout << "Whale " << id+1 << " " << s.save.ticks << " ticks, " << lifts << " lifts\n";
        if (!s.completed() || s.rescue || (detour && (s.lanterns!=7 || hits!=3)) ||
            (cadence==1 && s.save.ticks>s.trail().parSeconds*Hertz))
        {
            std::cerr << "Flight " << id+1 << " cadence " << cadence << " assist " << assist
                      << " detours " << detour << " from " << s.departed << " to " << pilot.target()
                      << " pad " << s.pad << " lights " << s.lanterns << " ticks " << s.save.ticks
                      << " rescue " << s.rescue << " end " << s.completed() << '\n';
            ++failures;
        }
    }
    check(!failures,"all routes and optional lights");
    s.begin({});
    check(!s.onTrail() && !s.spent && !s.gust && !s.lanterns && s.pad==0, "back to daylight");
    std::cout << runs << " Whale Trail flights and " << rescues << " checkpoint recoveries\n";
}

void manualFlight()
{
    Journey s;
    s.beginFlight(0);
    Controls a;
    a.press=a.hold=true;
    s.tick(a);
    a.press=false;
    for (int i=0; i<41; ++i) s.tick(a);
    check(s.canLift() && !s.spent, "fresh bellows");
    a.use=true;
    s.tick(a);
    check((s.events & Lift) && s.spent && s.velocity.z>8.3, "charged lift");
    a.hold=false;
    for (int i=0; i<250 && s.pad<0; ++i)
    {
        s.tick(a);
        check(!(s.events & Lift),"cannot double spend charge");
    }
    check(!s.spent && s.pad==0 && !s.rescue, "restored on landing");

    Wayfinder pilot(true);
    for (int i=0; i<4500 && !s.arranging; ++i) s.tick(pilot.drive(s));
    check(s.arranging && s.lanterns==7,"all three lanterns before chart");
    const int ticks=s.save.ticks;
    const auto at=s.feet;
    a={};
    a.target=4;
    s.tick(a);
    check(s.trace.node()==4 && s.trace.length()==1,"direct star hit");
    a.target=0;
    s.tick(a);
    check((s.events&Miss) && s.trace.node()==4 && s.trace.length()==1,"reject retraced line");
    a={};
    a.clue=true;
    s.tick(a);
    check(s.suggestion==-2 && s.trace.length()==1,"stranded trail asks for undo");
    a={};
    a.recall=true;
    s.tick(a);
    check(s.trace.node()==0 && s.trace.length()==0 && !s.rescue, "undo without rescue");
    a={};
    a.select=1;
    s.tick(a);
    check(s.trace.choice()==1 && (s.events&Chime), "wrap choice");
    a={};
    a.use=true;
    s.tick(a);
    check(s.trace.node()==1 && s.save.ticks==ticks && (at-s.feet).length()==0, "stationary on chart");
    a={};
    a.leave=true;
    s.tick(a);
    check(!s.arranging && s.canUse(), "leave chart");
    a={};
    a.use=true;
    s.tick(a);
    check(s.arranging && s.trace.node()==1, "same chart on return");
    a={};
    a.reset=true;
    s.tick(a);
    check(s.trace.node()==0 && s.trace.length()==0, "reset chart");
    for (int i=0; i<3000 && !s.completed(); ++i) s.tick(pilot.drive(s));
    check(s.completed() && (s.events&Finish),"single completion event");
    s.tick({});
    check(!s.events && s.save.ticks==ticks+1, "finished clock");
    int peak=0;
    for (bool together : {false,true})
    {
        s.reunited=together;
        Score call;
        call.play(s,Finish);
        std::array<int16_t,Score::Rate/15> output{};
        int64_t total=0;
        for (int i=0; i<122; ++i)
        {
            call.mix(output.data(),Score::Rate/30,0,1,0,0,false);
            for (const int v:output)
            {
                if (std::abs(v)>peak) peak=std::abs(v);
                total+=int64_t(v)*v;
            }
        }
        check(total>10000000000LL && peak>3400 && peak<30000,"audible whale calls with headroom");
    }
    std::cout << "One lift, charged landing, undo, hint, chart resume, whale calls with peak " << peak << '\n';
}

void atlas()
{
    Atlas a;
    check(!a.record(-1,10,7,0) && !a.record(12,10,7,0) && !a.record(1,10,7,0) &&
          !a.record(0,0,7,0) && !a.record(0,10,8,0) && !a.record(0,10,1,-1), "bad or locked results");
    for (int id : {0,2,3,4,6,8,9,10,11}) check(a.record(id,600,1,1),"branch completion");
    check(a.cleared(11) && a.chartCount()==9 && !a.reunited() && a.next(11)==1,"first ending");
    for (int i=0; i<FlightCount; ++i)
    {
        check(a.record(i,610,3,0) && a.record(i,590,4,0) && a.record(i,620,7,1) &&
              a.best[i]==590 && a.lights[i]==7 && !a.clean[i], "replay retains light union and best");
        const int par = Flights[i].parSeconds*Hertz;
        check(a.record(i,par+1,7,0) && a.comets()==i && a.record(i,par,7,0) && a.comets()==i+1, "comet at par");
    }
    check(a.reunited() && a.lightCount()==36 && a.comets()==12, "second ending");
}
}

void flightBookTests();

void starTrailTests()
{
    flightBookTests();
    charts();
    atlas();
    manualFlight();
    flightTests();
}
