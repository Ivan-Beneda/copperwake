#include "Journey.h"
#include <algorithm>
#include <bit>

namespace Wake
{
namespace
{
constexpr double Coast = .125;
constexpr double Queue = .16;
constexpr double Shoulder = .087;
constexpr double JumpSpeed = 9.91;
constexpr double WindSpeed = 16.97;
constexpr double Gravity = 26.3;
constexpr double WingSink = 1.72;
constexpr int StartBands = 25;
constexpr int MidnightBands = 2;

bool restingPlace(int id)
{
    switch (id)
    {
        case 0: case 3: case 7: case 8: case 10:
        case 12: case 15: case 17: case 18: case 20: return true;
        default: return false;
    }
}
}

int count(std::uint32_t bits) { return std::popcount(bits); }

int quarter(int packed, int band) { return (packed >> (band * 2)) & 3; }

int rotateBands(int packed, int selected)
{
    for (int band : {selected, (selected + 1) % 3})
    {
        const int offset = 2 * band;
        const int digit = (quarter(packed, band) + 1) & 3;
        packed = (packed & ~(3 << offset)) | (digit << offset);
    }
    return packed;
}

int clueFor(int packed)
{
    // One crank also drives its successor. At most three turns per ring are
    // necessary, because all turns commute and a fourth is the identity.
    if (!packed) return -1;
    int first = -1;
    int best = 10;
    for (int n = 1; n < 64; ++n)
    {
        int state = packed;
        int cost = 0;
        int initial = -1;
        for (int i = 0; i < 3; ++i)
        {
            for (int k = 0; k < quarter(n, i); ++k)
            {
                if (initial == -1) initial = i;
                ++cost;
                state = rotateBands(state, i);
            }
        }
        if (state == 0 && cost < best) { best = cost; first = initial; }
    }
    return first;
}

bool valid(const Progress& s)
{
    if (s.passage < 0 || s.passage > 4 || !restingPlace(s.camp)) return false;
    if (s.ticks < 0 || s.ticks > 1000000000 || s.rescues < 0 || s.rescues > 1000000) return false;
    if (s.rings >= 1u << GateCount || s.shards >= 1u << ShardCount) return false;
    if (s.notes < 0 || s.notes > 2 || (s.notes > 0 && s.passage != 1)) return false;
    if (s.bands < 0 || s.bands > 63) return false;
    if (s.passage < 2 && s.bands != StartBands) return false;
    if (s.passage == 2 && clueFor(s.bands) < 0) return false;
    if (s.passage >= 3 && s.bands != 0) return false;
    constexpr int starts[] {0, 3, 10, 15, 20, 20};
    return s.camp >= starts[s.passage] && s.camp <= starts[s.passage + 1];
}

double speedFor(double intensity)
{
    const double t = limit(intensity);
    return 5.84 * t * (.66 + .34*t);
}

Journey::Journey()
{
    feet = spawn(0);
}

void Journey::begin(const Progress& route,bool moonlight)
{
    const Progress initial = valid(route) ? route : Progress{};
    *this = Journey{};
    save = initial;
    night = moonlight;
    elapsed = Step * save.ticks;
    restore();
    events = 0;
}

bool Journey::beginRun(int index)
{
    if (index < 0 || index >= RunCount) return false;
    Progress start;
    start.passage = index;
    start.camp = Runs[index].start;
    if (index == 3) start.bands = 0;
    begin(start);
    course = index;
    return true;
}

int Journey::checkpoint() const
{
    if (onTrail()) return waypoint;
    return training() && stamped ? Runs[course].stops[stamped-1] : save.camp;
}

int Journey::nextPost() const
{
    return training() && !posted() ? Runs[course].stops[stamped] : checkpoint();
}

bool Journey::needsGate() const
{
    return course > 0 && stamped == Runs[course].gateLeg && !(save.rings & (1u << (course-1)));
}

int Journey::grade() const
{
    if (!posted()) return 0;
    if (save.rescues) return 1;
    return save.ticks <= Runs[course].parSeconds * Hertz ? 3 : 2;
}

void Journey::restore()
{
    pad = departed = checkpoint();
    dwell = 0;
    if (course > 0 && stamped == Runs[course].gateLeg) save.rings = 0;
    feet = spawn(pad);
    velocity = {};
    yaw = 0;
    boosted = spread = arranging = false;
    spent = false;
    gust = 0;
    suggestion = -1;
    air = buffer = rescue = reach = squash = 0;
    stride = wing = wingTime = motion = sway = sinceJump = 0;
    grace = relaxed ? .202 : Coast;
    clearance = feet.z;
}

void Journey::recall()
{
    if (rescue > 0) return;
    rescue = .778;
    events |= Recover;
    if (save.rescues < 1000000) ++save.rescues;
    spread = false;
    velocity = {};
}

void Journey::land(int on)
{
    if (pad == -1)
    {
        if (air > .074) events |= Land;
        squash = limit(-velocity.z / 10.77, .31, 1);
    }
    pad = departed = on;
    feet.z = platform(on).z;
    velocity.z = 0;
    air = 0;
    spread = boosted = false;
    grace = relaxed ? .202 : Coast;
    clearance = feet.z;
    if (onTrail())
    {
        spent = false;
        gust = 0;
        if (on > waypoint && on <= trail().dock)
        {
            waypoint = on;
            events |= Saved;
        }
        return;
    }
    if (!training() && on > save.camp && restingPlace(on))
    {
        save.camp = on;
        events |= Saved;
    }
}

void Journey::footwork(const Controls& action, Point previousPlatform)
{
    const bool grounded = pad >= 0;
    if (grounded)
    {
        feet = feet + (platform(pad) - previousPlatform);
        grace = relaxed ? .202 : Coast;
    }
    else grace = towards(grace, 0, Step);

    buffer = action.press ? (relaxed ? .23 : Queue) : towards(buffer, 0, Step);
    if (buffer > 0 && grace > 0)
    {
        boosted = isle(departed).kind == Surface::Spring;
        velocity.z = boosted ? WindSpeed : JumpSpeed;
        grace = buffer = air = sinceJump = 0;
        events |= boosted ? Lift : Jump;
        pad = -1;
    }
    // Each landing winds the bellows. An airborne tap of Use spends
    // the charge. The impulse works even when falling at terminal speed.
    gust = towards(gust, 0, Step);
    if (action.use && canLift())
    {
        spent = true;
        gust = .37;
        velocity.z = std::max(velocity.z, 8.86);
        grace = buffer = 0;
        spread = false;
        reach = .41;
        events |= Lift;
    }
    const Point input = action.movement.ground();
    const double amount = limit(input.along());
    const Point direction = input.unit();
    const double horizontal = amount * (gust>0 ? 9.18 : spread ? 6.72 : boosted ? 6.45 : 0.0);
    const double desired = horizontal > 0 ? horizontal : speedFor(amount);
    const Point difference = direction * desired - velocity.ground();
    const double accel = pad >= 0 ? (amount > .08 ? 39.5 : 51.) : (spread ? 24.7 : 29.8);
    velocity = velocity + difference.unit() * std::min(difference.along(), Step * accel);

    const double oldHeight = feet.z;
    if (pad < 0)
    {
        air += Step;
        sinceJump += Step;
        // A short tap still clears the first stones. Holding past the apex
        // trades a steep descent for controllable, banked flight.
        if (!action.hold && !boosted && !gust && sinceJump > .133 && velocity.z > 5.51)
            velocity.z = 5.51;
        const int dock = relaxed && air>.35 ? below() : -1;
        const bool fold = dock>=0 && dock!=departed && oldHeight-platform(dock).z<2.1;
        const bool glideNow = action.hold && velocity.z <= .0 && air > .126 && !fold;
        if (glideNow && !spread) events |= Unfold;
        spread = glideNow;
        if (spread)
        {
            velocity.z = towards(velocity.z, -WingSink, Step * 20.0);
            wingTime += Step;
        }
        else velocity.z = std::max(-24.0, velocity.z - Gravity * Step);
    }

    feet = feet + velocity * Step;
    int floorId = -1;
    double highest = -1.0e6;
    if (velocity.z <= 0)
    {
        for (int i = 0; i < PadCount; ++i)
        {
            if (!present(i)) continue;
            Point centre = platform(i);
            if ((feet - centre).along() > isle(i).radius + (relaxed ? .272 : Shoulder)) continue;
            // Small steps connect the rising brass bridge. A jump can land
            // only when the feet have actually crossed the upper surface.
            const bool stepAcross = pad >= 0 && std::abs(feet.z - centre.z) <= .267;
            const bool crossPlane = oldHeight >= centre.z - .003 && feet.z <= centre.z + .002;
            if ((stepAcross || crossPlane) && centre.z > highest)
            {
                highest = centre.z;
                floorId = i;
            }
        }
    }
    if (floorId >= 0) land(floorId);
    else if (pad >= 0) { pad = -1; sinceJump = 0; air = 0; }
    if (feet.z < clearance - 5.15) recall();
}

void Journey::collect(Point old)
{
    for (int i = 0; !training() && i < ShardCount; ++i)
    {
        const auto bit = 1u << i;
        if ((save.shards & bit) || !present(Shards[i].floor)) continue;
        const Point delta = shard(i) - feet;
        if (delta.along() <= .928 && std::abs(delta.z - .727) < 1.221)
        {
            save.shards |= bit;
            pulse = i;
            events |= Pickup;
        }
    }
    for (int i = 0; i < GateCount; ++i)
    {
        if (training() && (!needsGate() || course != i + 1)) continue;
        if (save.passage<=i || (save.rings & (1u << i))) continue;
        const Halo& halo = Halos[i];
        const Point n {std::cos(halo.yaw), std::sin(halo.yaw), 0};
        const Point delta = feet + Point{0,0,.559} - halo.centre;
        if (delta.dot(n) >= 0 && (old - halo.centre).dot(n) < 0)
        {
            if (delta.length()<1.725)
            {
                save.rings |= 1u << i;
                events |= Ring;
            }
            else if ((night || training()) && save.passage==i+1)
            {
                events |= GateMiss;
                recall();
            }
        }
    }
}

int Journey::below() const
{
    int id=-1;
    double height=-1.0e6;
    for (int i=0;i<PadCount;++i)
    {
        if (!present(i)) continue;
        const Point p=platform(i);
        if (feet.z >= p.z-.009 && feet.z-p.z<6. && p.z>height && (feet-p).along()<=isle(i).radius)
        {
            id=i;
            height=p.z;
        }
    }
    return id;
}

void Journey::stamp()
{
    if (pad != nextPost() || needsGate() || (feet - objective()).along() > StampRadius)
    {
        dwell = 0;
        return;
    }
    if (++dwell < StampTicks) return;
    dwell = 0;
    ++stamped;
    stampTick = save.ticks;
    events |= Stamp;
    reach = .41;
    if (posted()) velocity = {};
}

int Journey::nearbyNote() const
{
    if (training() || onTrail()) return -1;
    if (pad == 10 && save.passage == 1)
        for (int i = 0; i < 3; ++i)
            if ((Pedals[i] - feet).along() < 1.199) return i;
    return -1;
}

bool Journey::canUse() const
{
    if (onTrail()) return pad == trail().dock && !completed();
    if (training()) return false;
    switch (save.passage)
    {
        case 0: return pad == 3 && (Beacon - feet).along() < 1.875;
        case 1: return nearbyNote() >= 0;
        case 2: return pad == 15 && (Dial - feet).along() < 2.29;
        case 3: return pad == 20 && (Crown - feet).along() < 2.234;
        default: return false;
    }
}

void Journey::finishStage()
{
    ++save.passage;
    if (night && save.passage==2) save.bands=MidnightBands;
    save.notes = 0;
    turning = 1.04;
    spark = 1;
    events |= Activate | Saved;
    if (completed())
    {
        events |= Finish;
        velocity = {};
        yaw = Circle / 2;
    }
}

void Journey::activate()
{
    if (!canUse()) return;
    reach = .58;
    if (onTrail())
    {
        arranging = true;
        suggestion = -1;
        events |= Engage;
        velocity = {};
    }
    else if (save.passage == 1)
    {
        if (nearbyNote() == tune(save.notes))
        {
            events |= Chime;
            if (++save.notes == 3) finishStage();
        }
        else
        {
            save.notes = nearbyNote() == tune(0) ? 1 : 0;
            events |= Miss;
        }
    }
    else if (save.passage == 2)
    {
        arranging = true;
        events |= Engage;
        velocity = {};
        highlighted = 0;
        suggestion = -1;
    }
    else finishStage();
}

void Journey::console(const Controls& action)
{
    if (action.leave)
    {
        arranging = false;
        events |= Cancel;
        return;
    }
    if (action.reset)
    {
        save.bands = night ? MidnightBands : StartBands;
        highlighted = 0;
        suggestion = -1;
        events |= Rotate;
    }
    if (action.select)
    {
        highlighted = (highlighted + (action.select > 0 ? 1 : 2)) % 3;
        events |= Chime;
    }
    if (action.clue)
    {
        highlighted = suggestion = clueFor(save.bands);
        events |= Hint;
    }
    if (action.use || action.press)
    {
        save.bands = rotateBands(save.bands, highlighted);
        events |= Rotate;
        suggestion = -1;
        reach = .313;
        if (save.bands == 0)
        {
            arranging = false;
            finishStage();
        }
    }
}

void Journey::animate(Point oldVelocity)
{
    const double speed = velocity.along();
    const double target = pad >= 0 ? limit(speed / 5.84) : 0;
    motion = towards(motion, target, Step * 7.6);
    if (pad >= 0)
    {
        const int before = int(stride * 2);
        stride = std::fmod(stride + speed * Step / (88.0 + 67.0 * target) * 100, 1.0);
        if (before != int(stride * 2) && speed > 1.43) events |= StepSound;
    }
    if (speed > .21)
    {
        const double turn = angleDelta(yaw, std::atan2(velocity.y, velocity.x));
        yaw += limit(turn, -Step*12, Step*12);
    }
    const double cross = oldVelocity.x*velocity.y - oldVelocity.y*velocity.x;
    const double tilt = limit(cross / .94, -1, 1);
    sway += (tilt - sway) * Step * 8.44;
    wing = towards(wing, spread ? 1.0 : 0.0, Step * (spread ? 5.9 : 8.8));
}

void Journey::tick(const Controls& action)
{
    events = 0;
    if (expired() || posted()) return;
    elapsed += Step;
    reach = towards(reach, 0, Step);
    squash = towards(squash, 0, Step * 4.81);
    spark = towards(spark, 0, Step * .716);
    turning = towards(turning, 0, Step);
    if (completed()) { finishTime += Step; animate(velocity); return; }
    if (arranging && onTrail())
    {
        chartInput(action);
        animate({});
        return;
    }
    if (save.ticks < 1000000000) ++save.ticks;
    if (rescue > 0)
    {
        rescue = towards(rescue, 0, Step);
        if (rescue <= 0) { restore(); events |= Reappear; }
        return;
    }
    if (arranging) { console(action); animate({}); return; }
    if (action.recall) { recall(); return; }
    const Point old = feet;
    const Point before = velocity;
    const Point previousPlatform=pad>=0 ? platform(pad,-Step) : Point{};
    footwork(action, previousPlatform);
    if (rescue <= 0)
    {
        if (onTrail()) findLights();
        else collect(old);
        if (training() && rescue <= 0) stamp();
        else if (action.use && !(events&Lift)) activate();
    }
    animate(before);
}
}
