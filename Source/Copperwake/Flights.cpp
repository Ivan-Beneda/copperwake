#include "Journey.h"

namespace Wake
{
namespace
{
// Authored in metres. Stations are broad junctions. Positive swings
// translate the ferry sideways. Negative swings put it into orbit.
constexpr Island harbour(double x,double y,double z) { return {{x,y,z},4.18,Surface::Terrace,0}; }
constexpr Island lighthouse(double x,double y,double z) { return {{x,y,z},4.44,Surface::Vault,0}; }
constexpr Island waystation(double x,double y,double z) { return {{x,y,z},2.89,Surface::Terrace,0}; }
constexpr Island bellows(double x,double y,double z) { return {{x,y,z},2.48,Surface::Spring,0}; }
constexpr Island stepStone(double x,double y,double z) { return {{x,y,z},2.12,Surface::Stone,0}; }
constexpr Island pearl(double x,double y,double z) { return {{x,y,z},1.95,Surface::Spur,0}; }
constexpr Island ferry(double x,double y,double z,double swing,double period,double phase)
{
    return {{x,y,z},2.31,Surface::Ferry,0,0,swing,period,phase};
}
}

const std::array<TrailLayout,FlightCount> Flights {{
    // Wheat Quay
    {7, 22, {2,8,5}, {4}, {{
        harbour(0,0,0),
        stepStone(7,0,0),
        stepStone(14,-1,.2),
        stepStone(22,-2,.1),
        waystation(31,0,0),
        stepStone(39,1,0),
        bellows(47,0,.4),
        lighthouse(64,0,1),
        pearl(31,-8,.25)
    }}},
    // Bell Orchard
    {9, 32, {10,5,11}, {2,7}, {{
        harbour(0,0,0),
        stepStone(7,1,.25),
        waystation(15,3,.55),
        ferry(24,2,.55,1.2,5,.4),
        stepStone(33,0,.1),
        stepStone(42,-3,-.65),
        bellows(50,-5,-.25),
        waystation(68,-1,1.2),
        ferry(77,3,1,1.7,5,.8),
        lighthouse(87,5,.5),
        pearl(15,11,.8),
        pearl(67,-10,1.5)
    }}},
    // The Windward Feather
    {10, 35, {11,6,12}, {3,8}, {{
        harbour(0,0,0),
        stepStone(8,0,-.3),
        stepStone(17,-2,-.4),
        waystation(29,-5,.3),
        ferry(38,-5,.35,1.9,5,.3),
        bellows(47,-1,.55),
        stepStone(65,5,2),
        ferry(74,9,2.45,1.5,4,.5),
        waystation(83,11,2.5),
        stepStone(96,10,3.2),
        lighthouse(106,5,2.8),
        pearl(27,-14,.4),
        pearl(86,21,3.1)
    }}},
    // Needlepoint
    {11, 37, {12,6,13}, {3,8}, {{
        harbour(0,0,0),
        ferry(9,0,.25,1.5,5,.1),
        stepStone(18,-4,.6),
        waystation(26,-9,1.2),
        bellows(35,-11,1),
        ferry(52,-7,2.7,1.7,5,.6),
        ferry(62,-2,2.6,1.9,5,.1),
        stepStone(72,3,2.2),
        waystation(84,7,2.8),
        ferry(93,9,3,2.2,4.7,.3),
        stepStone(102,7,3.6),
        lighthouse(115,3,3.8),
        pearl(24,-18,1.8),
        pearl(85,-3,3)
    }}},
    // Mirror Sound
    {11, 43, {12,13,14}, {2,6,9}, {{
        harbour(0,0,0),
        ferry(9,0,-.4,1.7,5,0),
        waystation(18,2,0),
        ferry(28,7,.25,2.5,5,.5),
        ferry(38,11,.35,2.5,5,0),
        ferry(48,7,.5,2.5,5,.5),
        waystation(57,2,.8),
        bellows(66,0,1),
        stepStone(85,-8,1.6),
        waystation(92,-14,2),
        bellows(101,-16,2.4),
        lighthouse(119,-10,4.6),
        pearl(19,-8,.25),
        pearl(59,12,1.5),
        pearl(88,-24,2.2)
    }}},
    // White Tern
    {12, 44, {3,13,14}, {5,10}, {{
        harbour(0,0,0),
        stepStone(9,1,.25),
        bellows(19,5,.55),
        stepStone(38,13,1.8),
        ferry(47,16,2,2,4,.1),
        waystation(57,16,3),
        bellows(67,11,2.75),
        ferry(85,-1,4.4,1.7,6,.8),
        ferry(96,-9,3.85,2,5,.3),
        stepStone(105,-15,3.3),
        waystation(115,-18,4),
        bellows(125,-18,4.5),
        lighthouse(146,-11,6),
        pearl(56,26,3.8),
        pearl(116,-29,4.9)
    }}},
    // Ink Harbour
    {12, 44, {13,6,14}, {2,9}, {{
        harbour(0,0,0),
        stepStone(8,-2,.1),
        waystation(17,-5,.45),
        ferry(27,-8,.4,-1.5,5,0),
        ferry(37,-6,.3,-1.75,5,.333),
        ferry(47,-1,.45,-1.75,5,.667),
        stepStone(57,3,.6),
        bellows(67,5,0),
        stepStone(85,12,2),
        waystation(93,19,2.7),
        ferry(104,22,2.3,-2,4.5,0),
        ferry(115,18,2,-2,4.5,.5),
        lighthouse(125,11,2.4),
        pearl(15,-15,1.2),
        pearl(90,30,3.4)
    }}},
    // Rose Wheel
    {13, 49, {14,15,16}, {3,6,10}, {{
        harbour(0,0,0),
        stepStone(8,-1,.45),
        ferry(17,-4,.9,-1.4,4.4,.2),
        waystation(27,-9,1.2),
        bellows(37,-11,1.25),
        stepStone(55,-2,3.1),
        waystation(61,7,3.4),
        ferry(60,17,3.1,-1.65,4.5,.7),
        ferry(69,24,3,-1.7,4.5,.2),
        stepStone(80,26,3.2),
        waystation(90,22,3.45),
        bellows(100,19,3.75),
        ferry(119,11,5.4,-1.87,5.1,.2),
        lighthouse(131,6,5.5),
        pearl(24,-19,1.9),
        pearl(72,6,4),
        pearl(91,33,4)
    }}},
    // Caravan of Lamps
    {14, 52, {15,16,17}, {2,7,12}, {{
        harbour(0,0,0),
        ferry(10,0,0,2.15,4,.2),
        waystation(22,4,.35),
        ferry(32,7,1,2.6,5,.5),
        bellows(42,13,1.1),
        ferry(60,23,3,-1.5,4,.4),
        ferry(70,27,3,-1.5,4,.9),
        waystation(80,27,3.5),
        stepStone(88,19,4),
        stepStone(88,7,4.3),
        ferry(95,-3,4.5,1.75,5,.1),
        ferry(106,-7,4.8,2.5,5,.7),
        waystation(118,-6,5.1),
        bellows(128,-3,5.25),
        lighthouse(149,5,6.9),
        pearl(20,15,1.2),
        pearl(82,38,4.5),
        pearl(120,-17,5.6)
    }}},
    // The Sunken Crown
    {14, 54, {15,16,17}, {3,7,11}, {{
        harbour(0,0,0),
        ferry(10,0,0,-1.7,5,.3),
        ferry(21,4,.5,-1.7,5,.8),
        waystation(31,9,1),
        bellows(43,12,1.8),
        ferry(61,8,4,2.3,5,.4),
        ferry(71,1,3.6,-2,5,.8),
        waystation(77,-9,3.5),
        ferry(85,-18,3.8,-1.85,5,.4),
        stepStone(96,-22,4.6),
        bellows(106,-19,5),
        waystation(126,-7,6.25),
        ferry(136,1,6,2,4.25,.5),
        ferry(148,5,6.7,2,4.25,0),
        lighthouse(161,7,7.3),
        pearl(27,20,1.85),
        pearl(66,-14,4.3),
        pearl(132,-17,7)
    }}},
    // Starfish Reef
    {15, 58, {16,17,18}, {3,8,12}, {{
        harbour(0,0,0),
        stepStone(10,-2,.45),
        ferry(21,-5,.5,-2,5,.35),
        waystation(32,-9,1),
        ferry(43,-13,1.4,2,4.6,.1),
        stepStone(51,-20,2),
        bellows(50,-32,2.5),
        ferry(68,-42,4.1,-1.45,5,.75),
        waystation(78,-37,4.7),
        ferry(84,-26,4.8,1.9,5,.33),
        ferry(82,-14,4.7,2.2,5,.66),
        stepStone(91,-6,5.5),
        waystation(103,-8,6),
        bellows(114,-12,6.7),
        ferry(135,-4,7.9,-2.05,5,.2),
        lighthouse(149,1,8.3),
        pearl(33,3,1.65),
        pearl(80,-49,5.1),
        pearl(106,4,6.6)
    }}},
    // Home Water
    {18, 65, {19,20,21}, {4,9,14}, {{
        harbour(0,0,0),
        stepStone(8,0,.3),
        ferry(19,-4,.4,-1.55,5.25,.25),
        ferry(30,-9,.5,-1.7,5.25,.75),
        waystation(41,-13,1.2),
        bellows(52,-15,1.8),
        ferry(72,-6,3.7,2.2,4.8,.2),
        ferry(81,2,4,2.1,4.8,.7),
        stepStone(86,12,4.25),
        waystation(86,24,4.9),
        ferry(95,33,4.5,-1.55,5,.4),
        bellows(107,34,4.8),
        ferry(126,23,6.2,-1.7,4.65,.55),
        ferry(136,16,6.4,-1.7,4.65,.8),
        waystation(140,5,6.9),
        ferry(144,-7,7.4,2.2,4.9,.1),
        stepStone(155,-12,7.9),
        bellows(168,-12,8.35),
        lighthouse(191,-4,9.4),
        pearl(38,-25,2.1),
        pearl(74,27,5.6),
        pearl(128,2,7.8)
    }}}
}};

bool Journey::beginFlight(int index)
{
    if (index < 0 || index >= FlightCount) return false;
    begin({});
    flight = index;
    trace.open(index);
    restore();
    return true;
}

int Journey::nextIsle() const
{
    if (!onTrail()) return -1;
    const int origin = pad < 0 ? departed : pad;
    if (origin > trail().dock) return trail().returns[origin-trail().dock-1];
    return origin < trail().dock ? origin+1 : origin;
}

int Journey::sideTrip() const
{
    if (!onTrail() || pad < 0) return -1;
    for (int i=0; i<LightCount; ++i)
    {
        const int stop = trail().lanterns[i];
        if (stop>trail().dock && trail().returns[stop-trail().dock-1]==pad && !(lanterns & (1u<<i)))
            return stop;
    }
    return -1;
}

void Journey::findLights()
{
    for (int i=0; i<LightCount; ++i)
    {
        const unsigned bit = 1u<<i;
        if (lanterns & bit) continue;
        const Point delta = feet - platform(trail().lanterns[i]);
        if (delta.along() <= 1.36 && delta.z >= -.22 && delta.z <= 1.65)
        {
            lanterns |= bit;
            pulse = i;
            events |= Pickup;
        }
    }
}

void Journey::chartInput(const Controls& action)
{
    if (action.leave)
    {
        arranging = false;
        events |= Cancel;
        return;
    }
    if (action.reset || action.recall)
    {
        suggestion = -1;
        if (action.reset) trace.reset();
        else if (!trace.undo()) { events |= Miss; return; }
        events |= Rotate;
        return;
    }
    if (action.clue)
    {
        const int node = trace.hint();
        suggestion = node<0 ? -2 : node;
        if (node>=0)
        {
            for (int i=0; i<trace.chart().stars && trace.choice()!=node; ++i)
                trace.cycle(1);
        }
        events |= Hint;
        return;
    }
    if (action.select)
    {
        suggestion = -1;
        trace.cycle(action.select);
        events |= Chime;
    }
    if (action.use || action.press || action.target>=0)
    {
        const int star = action.target >= 0 ? action.target : trace.choice();
        if (!trace.link(star)) { events |= Miss; return; }
        suggestion = -1;
        events |= Rotate;
        reach = .26;
        if (trace.complete())
        {
            arranging = false;
            events |= Finish | Activate;
            spark = 1;
            velocity = {};
            yaw = Circle/2;
        }
    }
}
}
