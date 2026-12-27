#pragma once

#include "FlightTrace.h"

#include <cstddef>
#include <cstdint>

namespace Wake
{
// Only a confirmed main deck can be a checkpoint. Mid-air coordinates,
// velocities, camera motion and a partly used boost never enter the save.
struct FlightMark
{
    int ticks=0, recalls=0, deck=0, lanterns=0, strokes=0;
    std::array<int,ChartLines> path{};
    bool active() const { return ticks>0; }
    bool operator==(const FlightMark&) const = default;
    bool restore(Journey& game,int flight) const;
    bool validFor(int flight) const;
};

// A bounded snapshot shared by Windows and the standalone C++ tests.
// The postcard gallery and keyboard preferences are separate from this book.
struct FlightBook
{
    static constexpr int MaxBytes=128*1024;
    Atlas atlas;
    int recent=-1;
    std::array<FlightMark,FlightCount> stopped{};
    std::array<int,RunCount> bestRun{},bestGrade{};
    std::array<FlightTrace,RunCount> fastTrace;

    bool mark(const Journey& game);
    bool clear(int flight);
    bool stamp(const Journey& game,const FlightTrace& attempt);
    bool valid() const;
    int focus() const;
    std::vector<std::uint8_t> encode(int revision) const;
    // A failed read leaves the current book and caller's revision untouched.
    bool decode(const std::uint8_t* bytes,std::size_t length,int& revision);
    static bool newerFormat(const std::uint8_t* bytes,std::size_t length);
};
}
