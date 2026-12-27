#include "Wayfinder.h"
#include <algorithm>

namespace Wake
{
namespace
{
Point steering(Point from, Point to)
{
    Point d = (to - from).ground();
    return d.unit() * limit(d.along() * 1.39);
}

int route(const Journey& s, bool detours)
{
    const int id = s.pad;
    if (detours)
    {
        if (id == 1 && !(s.save.shards & (1u<<3))) return 21;
        if (id == 8 && !(s.save.shards & (1u<<7))) return 22;
        if (id == 12 && !(s.save.shards & (1u<<11))) return 23;
        if (id == 18 && !(s.save.shards & (1u<<17))) return 24;
    }
    switch (id)
    {
        case 21: return 2;
        case 22: return 8;
        case 23: return 12;
        case 24: return 18;
        case 20: return 20;
        default: return id + 1;
    }
}

Point forecast(const Journey& s, int id)
{
    return s.platform(id,.696);
}
}

Controls Wayfinder::drive(const Journey& s)
{
    Controls a;
    if (s.completed() || s.posted() || s.rescue > 0) return a;
    if (s.onTrail()) return trailPilot(s);
    if (s.arranging)
    {
        if (++keyTime < 58) return a;
        keyTime = 0;
        const int solution = clueFor(s.save.bands);
        if (s.highlighted == solution) a.use = true;
        else a.select = (solution + 3 - s.highlighted) % 3 == 1 ? 1 : -1;
        return a;
    }
    keyTime = 0;
    if (s.pad < 0 && destination >= 0)
    {
        Point to = s.platform(destination);
        if (s.air < .696) to = forecast(s, destination);
        a.movement = steering(s.feet, to);
        a.hold = s.air < .264 || (soaring && (s.feet-to).along() > .84);
        return a;
    }
    if (s.pad < 0) return a;
    if (s.pad != lastPad)
    {
        lastPad = s.pad;
        standing = 0;
        delay = 0;
    }
    ++standing;
    soaring = false;
    destination = s.pad;
    if (s.turning > .254 || (s.pad == 0 && standing < 61)) return a;
    if (s.training() && s.pad == s.nextPost())
    {
        a.movement = steering(s.feet, s.objective());
        return a;
    }
    if (detours && !s.training())
    {
        for (int i = 0; i < ShardCount; ++i)
        {
            if (Shards[i].floor == s.pad && (s.save.shards & (1u<<i)) == 0)
            {
                a.movement = steering(s.feet, s.shard(i));
                return a;
            }
        }
    }
    if (!s.training() && ((s.pad == 3 && s.save.passage == 0) || (s.pad == 10 && s.save.passage == 1) ||
        (s.pad == 15 && s.save.passage == 2) || (s.pad == 20 && s.save.passage == 3)))
    {
        Point focus = s.objective();
        if (s.pad != 10) focus.x -= 1.012;
        a.movement = steering(s.feet, focus);
        if ((s.feet-focus).along() < .41 && s.canUse())
        {
            a.movement = {};
            if (++delay >= (s.pad == 10 ? 32 : 48)) { a.use = true; delay = 0; }
        }
        else delay = 0;
        return a;
    }

    destination = s.training() ? s.nextPost() : route(s, detours);
    const Point target = forecast(s, destination);
    const Point origin = s.platform(s.pad);
    const Point delta = (target - s.feet).ground();
    a.movement = steering(s.feet, target);
    if (s.pad >= 3 && s.pad < 7) return a;

    const bool longJump = (s.pad == 7 || s.pad == 11 || s.pad == 17 || s.pad == 19);
    const bool spring = Islands[s.pad].kind == Surface::Spring;
    const Point axis = delta.unit();
    const double rim = Islands[s.pad].radius - (s.feet-origin).dot(axis);
    const bool aimed = s.velocity.ground().unit().dot(axis) > .966;
    const bool takeoff = longJump ? rim <= (spring ? 1.43 : 1.26)
                                  : (delta.along() < 4.149 || rim < .422);
    if ((aimed || rim < .181) && takeoff && standing > 2)
    {
        a.press = true;
        a.hold = true;
        soaring = longJump;
    }
    return a;
}

Controls Wayfinder::trailPilot(const Journey& s)
{
    Controls a;
    if (s.arranging)
    {
        if (++keyTime < 38) return a;
        keyTime = 0;
        const int node = s.trace.hint();
        if (node < 0) a.recall = true;
        else if (node == s.trace.choice()) a.use = true;
        else a.clue = true;
        return a;
    }
    keyTime = 0;
    if (s.pad < 0)
    {
        if (destination < 0) return a;
        const Point current = s.platform(destination);
        const double distance = (s.feet-current).along();
        // Track the ferry while it is under the courier. Earlier in the
        // arc, aim ahead of a moving deck rather than chasing its wake.
        const Point target = s.platform(destination, limit(distance*.116,.1,.71));
        const double braking = s.velocity.along()/(2*(s.spread ? 24.7 : 29.8));
        a.movement = steering(s.feet+s.velocity.ground()*braking, target);
        const double ascent = s.boosted ? .65 : .38;
        a.use = s.canLift() && s.air>=ascent &&
                (distance>5.6 || (distance>2.65 && current.z>s.feet.z-.43));
        a.hold = s.air < ascent || distance>1.18;
        return a;
    }
    if (s.pad != lastPad)
    {
        lastPad = s.pad;
        standing = 0;
        delay = 0;
    }
    ++standing;
    destination = s.pad;
    if (!s.pad && standing<61) return a;
    const Point origin = s.platform(s.pad);
    if (detours)
    {
        for (int i=0; i<LightCount; ++i)
            if (s.trail().lanterns[i]==s.pad && !(s.lanterns & (1u<<i)))
            {
                a.movement = steering(s.feet,origin);
                return a;
            }
    }
    if (s.canUse())
    {
        a.movement = steering(s.feet,origin);
        if (++delay>=62) a.use = true;
        return a;
    }
    destination = (detours && s.sideTrip()>=0) ? s.sideTrip() : s.nextIsle();
    const Point target = s.platform(destination, 1.24);
    const Point axis = (target - s.feet).ground().unit();
    const double rim = s.isle(s.pad).radius - (s.feet-origin).dot(axis);
    const bool aimed = s.velocity.ground().unit().dot(axis)>.81;
    a.movement = steering(s.feet,target);
    if (standing>2 && ((rim<1.38 && aimed) || rim<.78))
    {
        a.press = true;
        a.hold = true;
    }
    return a;
}
}
