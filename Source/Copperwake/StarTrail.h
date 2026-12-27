#pragma once

#include <array>
#include <cstdint>

namespace Wake
{
constexpr int FlightCount = 12;
constexpr int LightCount = 3;
constexpr int ChartStars = 12;
constexpr int ChartLines = 20;

// A chart uses a 10 x 6 drawing grid. Each consecutive pair is an
// undirected line. The first point lights when the chart opens.
struct SkyStar { int x = 0, y = 0; };
struct StarChart
{
    int stars, lines;
    std::array<SkyStar,ChartStars> sky;
    std::array<int,ChartLines+1> stroke;
    int start() const { return stroke[0]; }
    int neighbour(int from, int edge) const;
};
extern const std::array<StarChart,FlightCount> SkyCharts;

// The history is the sole source of truth for the active end and used
// segments. Hints are computed from whatever path the player drew.
class Trace
{
public:
    void open(int index);
    void reset();
    void cycle(int direction);
    bool link(int target);
    bool undo();
    int hint() const;
    int node() const { return route[depth]; }
    int length() const { return depth; }
    int stepAt(int index) const { return index>0 && index<=depth ? route[index] : -1; }
    int choice() const { return selected; }
    int prior() const { return depth ? route[depth-1] : -1; }
    bool used(int edge) const { return edge>=0 && edge<ChartLines && (mask & (1u<<edge)); }
    int edgeTo(int star) const;
    const StarChart& chart() const { return SkyCharts[chartId]; }
    bool complete() const { return depth == chart().lines; }
    unsigned visited() const { return mask; }
private:
    int chartId = 0, depth = 0, selected = -1;
    std::array<int,ChartLines+1> route{};
    unsigned mask = 0;
    int segment(int start, int end) const;
    bool viable(int start, unsigned drawn) const;
};

// Progress is independent from the postman's original journey. Discovering
// a pair of neighbouring routes offers a choice of which letter to carry.
struct Atlas
{
    std::array<int,FlightCount> lights{}; // union of lights from completed flights
    std::array<int,FlightCount> best{};   // best flight time before chart work
    std::array<int,FlightCount> clean{};  // all three lights, no rescue
    bool cleared(int id) const;
    bool open(int id) const;
    int next(int from) const;
    int chartCount() const;
    int lightCount() const;
    int comets() const;
    bool reunited() const { return cleared(FlightCount-1) && lightCount() == FlightCount*LightCount; }
    bool record(int id, int ticks, unsigned collected, int rescues);
};
}
