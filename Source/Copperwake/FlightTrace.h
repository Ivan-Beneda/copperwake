#pragma once

#include "Journey.h"
#include <vector>

namespace Wake
{
// An optional opponent replays the position of a real clean flight. The local
// logbook keeps one best route per run. It never collides with the courier.
class FlightTrace
{
public:
    static constexpr int Capacity=2401; // 120 seconds sampled at 20 Hz
    int course=-1, duration=0;
    std::array<int,7> splits{};

    void begin(const Journey& run)
    {
        course=run.course;
        duration=0;
        validRun=run.training() && !run.save.ticks;
        splits={};
        stride=Hertz/20;
        points.clear();
        if (validRun) points.push_back(run.feet);
    }

    void push(const Journey& run)
    {
        if (!validRun || duration) return;
        if (run.course!=course || run.save.rescues)
        {
            validRun=false;
            return;
        }
        const int time=run.save.ticks;
        if (run.events & Stamp) splits[run.stamped-1]=time;
        if (!time || (time%stride && !run.posted())) return;
        if (points.size()==Capacity)
        {
            // Keep the first point and every other sample. Repeating this
            // permits long rests without imposing a timer or growing memory.
            for (int i=1;i<=Capacity/2;++i) points[i]=points[2*i];
            points.resize(Capacity/2+1);
            stride*=2;
        }
        if (time%stride==0 || run.posted()) points.push_back(run.feet);
        if (run.posted()) duration=time;
    }

    bool ready() const { return validRun && duration>0; }
    int samples() const { return static_cast<int>(points.size()); }

    bool offer(const FlightTrace& attempt)
    {
        if (!attempt.ready() || (ready() && (course!=attempt.course || duration<=attempt.duration)))
            return false;
        *this=attempt;
        return true;
    }

    Point at(int tick) const
    {
        if (!ready()) return {};
        if (tick<=0) return points.front();
        if (tick>=duration) return points.back();
        const int i=tick/stride;
        const int left=i*stride;
        const int right=(i+1)*stride<duration ? (i+1)*stride : duration;
        return points[i]+(points[i+1]-points[i])*(double(tick-left)/(right-left));
    }

private:
    friend struct FlightBook;
    std::vector<Point> points;
    bool validRun=false;
    int stride=Hertz/20;
};
}
