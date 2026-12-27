#pragma once

// Game rules in metres and seconds. No engine, keyboard, camera or file I/O.
// Axes agree with the Unreal world: forward +X, right +Y, up +Z.
#include "StarTrail.h"
#include <array>
#include <cmath>
#include <cstdint>

namespace Wake
{
constexpr int Hertz = 120;
constexpr double Step = 1.0 / Hertz;
constexpr double Circle = 6.283185307179586;
constexpr int PadCount = 25;
constexpr int ShardCount = 20;
constexpr int GateCount = 3;
constexpr int NightSeconds = 90;
constexpr int ExtraSeconds = 4;
constexpr int RunCount = 4;
constexpr int StampTicks = 14;
constexpr double StampRadius = 1.04;

// A stamp run borrows the islands and movement of a delivery. A gate applies
// to one specific leg, even when the route later doubles back to the same pad.
struct PostalRun
{
    int start, length, gateLeg, parSeconds;
    std::array<int,7> stops;
};
inline constexpr std::array<PostalRun,RunCount> Runs {{
    { 0,4,-1,12, { 1,21, 2, 3}},
    { 7,5, 0,15, { 8,22, 8, 9,10}},
    {10,7, 1,20, {11,12,23,12,13,14,15}},
    {15,7, 2,22, {16,17,18,24,18,19,20}}
}};

struct Point
{
    double x = 0, y = 0, z = 0;
    Point operator+(Point b) const { return {x + b.x, y + b.y, z + b.z}; }
    Point operator-(Point b) const { return {x - b.x, y - b.y, z - b.z}; }
    Point operator*(double k) const { return {x * k, y * k, z * k}; }
    double length() const { return std::sqrt(x*x + y*y + z*z); }
    double along() const { return std::sqrt(x*x + y*y); }
    double dot(Point b) const { return x*b.x + y*b.y + z*b.z; }
    Point ground() const { return {x,y,0}; }
    Point unit() const { const double n = length(); return n > .00001 ? *this * (1/n) : Point{}; }
};

inline double limit(double x, double low=0.0, double high=1.0)
{
    return x < low ? low : (x > high ? high : x);
}
inline double smooth(double value)
{
    const double t = limit(value);
    return t * t * (3 - 2*t);
}
inline double towards(double value, double end, double k)
{
    return value + limit(end-value, -k, k);
}
inline double angleDelta(double from, double to)
{
    return std::remainder(to - from, Circle);
}

enum class Surface { Terrace, Stone, Stair, Ferry, Spring, Vault, Spur };
struct Island
{
    Point home;
    double radius;
    Surface kind;
    int area;
    int lock = 0;
    double swing = 0;
    double period = 5;
    double offset = 0;
};

// The forward route occupies pads 0..dock. Optional sidings use
// consecutive ids after the lighthouse. Each has a return landing.
struct TrailLayout
{
    int dock;
    int parSeconds;
    std::array<int,LightCount> lanterns;
    std::array<int,LightCount> returns;
    std::array<Island,PadCount> pads;
};
extern const std::array<TrailLayout,FlightCount> Flights;

struct Shard
{
    int floor;
    Point shift;
};

struct Halo
{
    Point centre;
    double yaw;
};

extern const std::array<Island, PadCount> Islands;
extern const std::array<Shard, ShardCount> Shards;
extern const std::array<Halo, GateCount> Halos;
extern const std::array<Point, 3> Pedals;
extern const std::array<int, 3> Melody;
extern const Point Beacon, Dial, Crown;

enum Event : std::uint32_t
{
    Jump = 1 << 0, Lift = 1 << 1, Unfold = 1 << 2, Land = 1 << 3,
    Pickup = 1 << 4, Chime = 1 << 5, Miss = 1 << 6, Activate = 1 << 7,
    Saved = 1 << 8, Recover = 1 << 9, Reappear = 1 << 10, Finish = 1 << 11,
    Engage = 1 << 12, Rotate = 1 << 13, Ring = 1 << 14, Hint = 1 << 15,
    Cancel = 1 << 16, StepSound = 1 << 17, GateMiss = 1 << 18, Stamp = 1 << 19
};

struct Controls
{
    // Movement is camera-relative before it reaches the simulation.
    Point movement;
    bool press = false, hold = false, use = false, recall = false;
    bool leave = false, clue = false, reset = false;
    int select = 0, target = -1;
};

struct Progress
{
    int passage = 0;
    int camp = 0;
    int notes = 0;
    int bands = 25; // three base-four digits, least significant ring first
    std::uint32_t shards = 0;
    unsigned rings = 0;
    int rescues = 0;
    int ticks = 0;
};

int count(std::uint32_t bits);
bool valid(const Progress& route);
int rotateBands(int packed, int selected);
int clueFor(int packed);
int quarter(int packed, int band);
double speedFor(double intensity);

class Journey
{
public:
    Progress save;
    Point feet, velocity;
    int pad = 0, departed = 0;
    int pulse = -1, highlighted = 0, suggestion = -1;
    std::uint32_t events = 0;
    double elapsed = 0, turning = 0;
    double grace = 0, buffer = 0, air = 0, rescue = 0;
    double stride = 0, yaw = 0, squash = 0, wing = 0, sway = 0;
    double motion = 0, reach = 0, spark = 0, finishTime = 0;
    double clearance = 0, sinceJump = 0, wingTime = 0;
    bool spread = false, arranging = false, boosted = false, relaxed = false;

    int flight = -1, waypoint = 0;
    unsigned lanterns = 0;
    bool spent = false, reunited = false;
    double gust = 0;
    Trace trace;
    bool onTrail() const { return flight >= 0; }
    const TrailLayout& trail() const { return Flights[flight]; }
    const Island& isle(int id) const { return onTrail() ? trail().pads[id] : Islands[id]; }
    bool beginFlight(int index);
    int nextIsle() const;
    int sideTrip() const;
    bool canLift() const { return onTrail() && !spent && pad < 0 && !rescue && air >= .08; }

    bool night = false;
    int course = -1, stamped = 0, dwell = 0, stampTick = 0;
    bool training() const { return course >= 0; }
    bool posted() const { return training() && stamped == Runs[course].length; }
    int checkpoint() const;
    int nextPost() const;
    bool needsGate() const;
    bool beginRun(int index);
    int grade() const;
    Journey();
    void begin(const Progress& route, bool moonlight=false);
    void tick(const Controls& action);
    Point platform(int id, double lead=0) const;
    int tune(int index) const;
    int remaining() const;
    bool expired() const { return night && !completed() && remaining()<=0; }
    Point shard(int id) const;
    Point objective() const;
    Point spawn(int id) const;
    bool present(int id) const;
    bool completed() const { return onTrail() ? trace.complete() : save.passage == 4; }
    int below() const;
    bool canUse() const;
    int nearbyNote() const;

private:
    friend struct FlightMark;
    void restore();
    void footwork(const Controls& action, Point previousPlatform);
    void land(int on);
    void activate();
    void stamp();
    void console(const Controls& action);
    void collect(Point old);
    void chartInput(const Controls& action);
    void findLights();
    void recall();
    void finishStage();
    void animate(Point oldVelocity);
};
}
