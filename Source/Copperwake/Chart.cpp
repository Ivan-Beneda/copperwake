#include "Journey.h"

namespace Wake
{
// Four waystations form the main route, with optional spurs away from it.
// The surface position is also the collision plane. All drifting lanes carry
// the courier and their own pickups with the very same transform.
using S = Surface;
const std::array<Island, PadCount> Islands {{
    {{  0.00,  0.00, 0.00}, 4.82, S::Terrace, 0},
    {{  7.59,  0.72, 0.43}, 1.74, S::Stone,   0},
    {{ 12.52, -0.66, 0.94}, 1.66, S::Stone,   0},
    {{ 19.33, -0.24, 1.12}, 3.84, S::Vault,   0},
    {{ 24.00,  0.23, 1.34}, 1.83, S::Stair,   0, 1},
    {{ 27.01,  0.66, 1.55}, 1.83, S::Stair,   0, 1},
    {{ 30.09,  1.14, 1.76}, 1.83, S::Stair,   0, 1},
    {{ 34.18,  1.88, 1.93}, 3.08, S::Terrace, 1, 1},
    {{ 46.43,  1.52, 0.65}, 3.39, S::Terrace, 1, 1},
    {{ 52.56,  3.52, 0.79}, 1.77, S::Ferry,   1, 1, .84, 5.3},
    {{ 59.36,  4.69, 0.69}, 4.36, S::Vault,   1, 1},
    {{ 66.64,  5.15, 0.99}, 2.00, S::Spring,  1, 2},
    {{ 78.29,  5.68, 4.11}, 3.24, S::Terrace, 2, 2},
    {{ 84.29,  7.22, 4.32}, 1.89, S::Ferry,   2, 2, 1.52, 5.7, .3},
    {{ 89.64,  6.29, 4.71}, 1.87, S::Ferry,   2, 2,-1.47, 5.7, .3},
    {{ 96.71,  5.85, 4.58}, 4.52, S::Vault,   2, 2},
    {{104.12,  5.12, 4.82}, 1.99, S::Ferry,   2, 3, 1.17, 4.9, .74},
    {{110.07,  3.39, 5.21}, 2.63, S::Terrace, 3, 3},
    {{123.47,  0.38, 3.37}, 3.85, S::Terrace, 3, 3},
    {{130.76, -1.11, 3.96}, 2.07, S::Spring,  3, 3},
    {{143.47, -2.02, 6.41}, 5.26, S::Vault,   3, 3},
    {{ 10.77,  4.12, 0.66}, 1.47, S::Spur,    0},
    {{ 50.33, -3.09, 1.07}, 1.53, S::Spur,    1, 1},
    {{ 80.71, 10.85, 4.61}, 1.47, S::Spur,    2, 2},
    {{120.93, -5.34, 3.83}, 1.66, S::Spur,    3, 3}
}};

const std::array<Shard, ShardCount> Shards {{
    { 0, { 2.38,  .02, .75}}, { 1, { .02,  .00, .79}},
    { 2, { -.03,  .04, .81}}, {21, { .00,  .00, .83}},
    { 5, {  .00,  .00, .85}}, { 7, { .22, -.04, .81}},
    { 8, {  .18,  .09, .78}}, {22, { .00,  .00, .84}},
    { 9, {  .00,  .00, .79}}, {10, { .00, 2.98, .86}},
    {12, { -.23,  .06, .82}}, {23, { .00,  .00, .79}},
    {13, {  .00,  .00, .85}}, {14, { .00,  .00, .76}},
    {15, { -.18,-3.04, .89}}, {16, { .00,  .00, .85}},
    {17, {  .00,  .00, .82}}, {24, { .00,  .00, .89}},
    {18, {  .10,  .00, .86}}, {20, {-2.33,-.03, .86}}
}};

const std::array<Halo, GateCount> Halos {{
    {{40.79, 1.79, 3.95}, -.033},
    {{72.12, 5.41, 6.40},  .052},
    {{117.1, 1.86, 7.08}, -.225}
}};

const std::array<Point,3> Pedals {{
    {59.27, 2.26, .69}, {59.47, 7.11, .69}, {61.74, 4.61, .69}
}};
const std::array<int,3> Melody {2,0,1};
const Point Beacon {20.37,-.27,1.12};
const Point Dial {97.22,5.68,4.58};
const Point Crown {144.33,-2.16,6.41};

Point Journey::spawn(int id) const
{
    const auto here = platform(id);
    if (onTrail()) return id == 0 ? here + Point{-1.36,0,0} : here;
    if (id == 0) return here + Point{-1.89, 0, 0};
    if (id == 3 || id == 10 || id == 15 || id == 20) return here + Point{-1.38,0,0};
    return here + Point{-.73,0,0};
}

Point Journey::objective() const
{
    if (onTrail()) return platform(nextIsle());
    if (training())
    {
        const int stop = nextPost();
        // Keep the landing stamp just in front of station instruments.
        return Islands[stop].kind == Surface::Vault ? spawn(stop) : platform(stop);
    }
    switch (save.passage)
    {
        case 0: return Beacon;
        case 1: return (feet - Islands[10].home).along() < 7
                    ? Pedals[tune(save.notes)] : Islands[10].home;
        case 2: return Dial;
        default: return Crown;
    }
}

Point Journey::platform(int id,double lead) const
{
    if (onTrail())
    {
        const Island& rock = trail().pads[id];
        Point p = rock.home;
        const double phase = Circle*((elapsed+lead)/rock.period + rock.offset);
        p.y += rock.swing*std::sin(phase);
        if (rock.swing < 0) p.x -= .73*rock.swing*std::cos(phase);
        return p;
    }
    const Island& isle = Islands[id];
    Point p = isle.home;
    if (isle.swing != 0)
    {
        const double pace=night ? 1.33 : 1.;
        const double phase=night ? .237 : .0;
        p.y += isle.swing * std::sin(Circle * ((elapsed+lead)*pace/isle.period + isle.offset + phase));
    }
    if (isle.lock != 0 && isle.lock == save.passage && turning > 0)
    {
        const double delay = isle.kind == S::Stair ? (id-4) * .096 : .0;
        p.z -= 2.9 * (1.0 - smooth((1.04-turning-delay)/.58));
    }
    return p;
}

int Journey::tune(int index) const
{
    constexpr int moonSong[3] {1,2,0};
    return night ? moonSong[index] : Melody[index];
}

int Journey::remaining() const
{
    constexpr unsigned rare=(1u<<3)|(1u<<7)|(1u<<9)|(1u<<11)|(1u<<14)|(1u<<17);
    return Hertz*(NightSeconds+ExtraSeconds*count(rare&save.shards))-save.ticks;
}

bool Journey::present(int id) const
{
    if (id < 0 || id >= PadCount) return false;
    return onTrail() ? trail().pads[id].radius > 0 : Islands[id].lock <= save.passage;
}

Point Journey::shard(int id) const
{
    return platform(Shards[id].floor) + Shards[id].shift;
}
}
