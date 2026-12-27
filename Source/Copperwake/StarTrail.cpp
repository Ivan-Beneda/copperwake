#include "Journey.h"
#include <algorithm>

namespace Wake
{
const std::array<StarChart,FlightCount> SkyCharts {{
    // A paper kite
    {6,6, {{{4,4},{1,2},{4,0},{7,2},{7,5},{9,4}}},
        {0,1,2,3,0,4,5}},
    // Twin bells
    {8,9, {{{5,3},{2,1},{0,3},{2,5},{8,1},{10,3},{8,5},{5,6}}},
        {0,1,2,3,0,4,5,6,0,7}},
    // Feather
    {9,11, {{{1,6},{3,4},{2,1},{5,3},{6,0},{9,1},{7,3},{9,5},{6,5}}},
        {0,1,2,3,4,5,6,7,8,1,3,6}},
    // Wind pine
    {10,15, {{{5,6},{5,4},{1,4},{4,2},{2,2},{5,0},{8,2},{6,2},{9,4},{5,2}}},
        {0,1,2,3,4,5,6,7,8,1,3,9,7,1,9,5}},
    // Ice mirror
    {10,15, {{{0,3},{2,1},{5,1},{8,1},{10,3},{8,5},{5,5},{2,5},{3,3},{7,3}}},
        {0,1,2,3,4,5,6,7,0,8,2,9,6,8,9,4}},
    // White tern
    {11,19, {{{0,0},{4,2},{5,1},{6,2},{10,0},{8,3},{6,4},{5,6},{4,4},{2,3},{5,3}}},
        {0,1,2,3,4,5,6,7,8,9,0,8,10,6,3,10,1,8,6,4}},
    // Crane
    {10,16, {{{0,5},{2,2},{3,4},{4,0},{6,3},{9,1},{8,4},{10,5},{5,5},{4,3}}},
        {0,1,2,3,4,5,6,7,8,0,2,9,4,6,8,9,3}},
    // Wild rose
    {12,16, {{{5,3},{3,1},{5,0},{7,1},{8,2},{10,3},{8,4},{7,5},{5,6},{3,5},{2,4},{1,2}}},
        {0,1,2,3,0,4,5,6,0,7,8,9,0,10,11,0,2}},
    // Lantern
    {11,18, {{{5,0},{2,1},{8,1},{3,3},{7,3},{2,5},{8,5},{5,5},{5,6},{5,1},{5,3}}},
        {0,1,9,2,3,5,7,6,4,10,3,1,4,2,0,9,10,7,8}},
    // Sun crown
    {9,17, {{{0,1},{3,3},{5,0},{7,3},{10,1},{8,5},{5,5},{2,5},{5,3}}},
        {0,1,2,3,4,5,6,7,0,8,4,2,8,3,5,1,7,8}},
    // Sea star
    {11,19, {{{5,0},{6,2},{9,2},{7,4},{8,6},{5,5},{2,6},{3,4},{1,2},{4,2},{5,3}}},
        {0,1,2,3,4,5,6,7,8,9,0,10,1,3,10,5,7,10,9,1}},
    // Flukes
    {12,19, {{{5,6},{5,4},{2,5},{0,1},{3,2},{5,3},{7,2},{10,1},{8,5},{2,3},{8,3},{5,1}}},
        {0,1,2,3,4,5,6,7,8,1,9,4,11,6,10,1,5,11,7,10}}
}};

int StarChart::neighbour(int from, int edge) const
{
    if (edge < 0 || edge >= lines) return -1;
    if (stroke[edge] == from) return stroke[edge+1];
    if (stroke[edge+1] == from) return stroke[edge];
    return -1;
}

void Trace::open(int index)
{
    if (index < 0 || index >= FlightCount) return;
    chartId = index;
    reset();
}

void Trace::reset()
{
    route[0] = chart().start();
    depth = 0;
    mask = 0;
    selected = -1;
    cycle(1);
}

int Trace::segment(int start, int end) const
{
    if (end < 0 || end >= chart().stars) return -1;
    for (int i=0; i<chart().lines; ++i)
        if (chart().neighbour(start, i) == end) return i;
    return -1;
}

int Trace::edgeTo(int star) const
{
    const int edge = segment(node(), star);
    return used(edge) ? -1 : edge;
}

void Trace::cycle(int direction)
{
    int candidate = selected;
    const int n = chart().stars;
    for (int i=0; i<n; ++i)
    {
        candidate = (candidate + n + (direction>0 ? 1 : -1)) % n;
        if (edgeTo(candidate) != -1) { selected = candidate; return; }
    }
    selected = -1;
}

bool Trace::link(int target)
{
    const int edge = edgeTo(target);
    if (edge < 0 || complete()) return false;
    mask |= 1u << edge;
    route[++depth] = target;
    selected = -1;
    cycle(1);
    return true;
}

bool Trace::undo()
{
    if (depth <= 0) return false;
    selected = node();
    const int edge = segment(prior(), selected);
    mask &= ~(1u << edge);
    --depth;
    return true;
}

bool Trace::viable(int start, unsigned drawn) const
{
    // Euler's criterion applied to only the remaining edges. The starting
    // vertex is fixed, so any open trail has to start on an odd vertex.
    unsigned odd = 0, needed = 0, seen = 1u << start;
    std::array<unsigned,ChartStars> adjacency{};
    const auto& pattern = chart();
    for (int i=0; i<pattern.lines; ++i)
    {
        if (drawn & (1u<<i)) continue;
        const int a = pattern.stroke[i], b = pattern.stroke[i+1];
        const unsigned ends = (1u << a) | (1u << b);
        odd ^= ends;
        needed |= ends;
        adjacency[a] |= 1u << b;
        adjacency[b] |= 1u << a;
    }
    if (odd && (count(odd)!=2 || !(odd & seen))) return false;
    unsigned previous = 0;
    while (previous != seen)
    {
        previous = seen;
        for (int i=0; i<pattern.stars; ++i)
            if (seen & (1u<<i)) seen |= adjacency[i];
    }
    return !(needed & ~seen);
}

int Trace::hint() const
{
    for (int target=0; target<chart().stars; ++target)
    {
        const int edge = edgeTo(target);
        if (edge>=0 && viable(target,mask | (1u<<edge))) return target;
    }
    return -1; // already complete or undo is required
}

bool Atlas::cleared(int id) const
{
    return id >= 0 && id < FlightCount && best[id] > 0;
}

bool Atlas::open(int id) const
{
    if (id < 0 || id >= FlightCount) return false;
    if (!id) return true;
    if (id == FlightCount-1) return cleared(id-1);
    if (id % 3 == 0) return cleared(id-1) || cleared(id-2);
    return cleared(id-id%3);
}

int Atlas::next(int from) const
{
    if (from<0 || from>=FlightCount) from = FlightCount-1;
    for (int i=1; i<=FlightCount; ++i)
    {
        const int n = (from+i)%FlightCount;
        if (open(n) && !cleared(n)) return n;
    }
    for (int i=1; i<=FlightCount; ++i)
    {
        const int n = (from+i)%FlightCount;
        if (open(n) && lights[n]!=7) return n;
    }
    return (from+1)%FlightCount;
}

int Atlas::chartCount() const
{
    int n = 0;
    for (int i=0; i<FlightCount; ++i) if (cleared(i)) ++n;
    return n;
}

int Atlas::lightCount() const
{
    int n = 0;
    for (const int lit : lights) n += count(lit);
    return n;
}

int Atlas::comets() const
{
    int n = 0;
    for (int i=0; i<FlightCount; ++i)
        if (clean[i] && clean[i] <= Flights[i].parSeconds*Hertz) ++n;
    return n;
}

bool Atlas::record(int id, int ticks, unsigned collected, int rescues)
{
    if (!open(id) || ticks<1 || ticks>1000000000 || collected>7 || rescues<0) return false;
    if (!best[id] || ticks<best[id]) best[id] = ticks;
    lights[id] |= int(collected);
    if (collected==7 && !rescues && (!clean[id] || ticks<clean[id])) clean[id] = ticks;
    return true;
}
}
