#pragma once

#include "Journey.h"

namespace Wake
{
// An exhibition player for the title screen, reproducible film takes and
// end-to-end checks. It can read the journey but writes only ordinary inputs.
class Wayfinder
{
public:
    explicit Wayfinder(bool sideTrips = false) : detours(sideTrips) {}
    Controls drive(const Journey& run);
    int target() const { return destination; }

private:
    Controls trailPilot(const Journey& run);
    bool detours = false;
    bool soaring = false;
    int destination = -1;
    int standing = 0;
    int lastPad = -1;
    int delay = 0;
    int keyTime = 0;
};
}
