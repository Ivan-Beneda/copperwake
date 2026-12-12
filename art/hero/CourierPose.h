#pragma once

#include <algorithm>
#include <cmath>
#include <string_view>

namespace CourierArt {

// A cycle contains both footfalls. time is in seconds.
// Only lift and bank are signed. The other controls are unit intervals.
struct Motion {
    double time = 0, stride = 0, speed = 0, airborne = 0, lift = 0;
    double glide = 0, bank = 0, land = 0, reach = 0, joy = 0;
};

// Add to the local rest translation in centimetres. The glTF bind rotations
// are identity. Use Unreal's pitch, yaw, roll in degrees and local Z stretch.
struct Pose {
    double pitch = 0, yaw = 0, roll = 0;
    double forward = 0, right = 0, up = 0;
    double stretch = 1;
};

namespace Detail {
inline constexpr double tau = 6.2831853071795864769;
inline constexpr double degrees = 360.0 / tau;

inline double unit(double x) { return std::clamp(x, 0.0, 1.0); }
inline double wrap(double x) { return x - std::floor(x); }
inline double ease(double x) {
    const double t = unit(x);
    return t * t * (3.0 - 2.0 * t);
}
inline double mix(double a, double b, double x) { return a + (b - a) * x; }

inline double blink(double time) {
    const auto pulse = [](double x) { return 1.0 - ease(std::abs(x) / 0.098); };
    const double t = wrap(time / 7.7) * 7.7;
    return pulse(t - 1.81) + pulse(t - 5.39) + pulse(t - 5.72);
}

struct Step {
    double forward;
    double raise;
    double toe;
};

inline Step footPath(double phase, double speed, double weight) {
    // Match the root's travel during ground contact. One sole rolls away
    // while the other moves towards its next contact point.
    const double strideCm = 88.0 + 67.0 * speed;
    const double contact = 0.144 - 0.042 * speed;
    const double t = wrap(phase + 0.5) - 0.5;
    if (std::abs(t) <= contact)
        return {-t * strideCm * weight, 0.0, 0.0};
    const double s = (wrap(phase) - contact) / (1.0 - 2.0 * contact);
    const double arc = std::sin(s * tau * 0.5);
    const double roll = std::sin(s * tau);
    const double y = -contact * strideCm * std::cos(s * tau * 0.5) -
                     (2.5 + 6.0 * speed) * roll - 3.0 * arc * arc;
    return {weight * y,
            weight * arc * arc * (7.0 + 8.0 * speed) * (0.90 + 0.33 * roll),
            weight * arc * arc * (-13.0 - 24.0 * roll) * (0.7 + 0.3 * speed)};
}
}  // namespace Detail

inline Pose sample(std::string_view joint, const Motion& m) {
    using namespace Detail;
    const double t = m.time;
    const double stride = wrap(m.stride);
    const double cycle = tau * stride;
    const double side = joint.ends_with("_R") ? 1.0 : -1.0;
    const double speed = unit(m.speed);
    const double fly = unit(m.glide);
    const double air = unit(m.airborne);
    const double lift = std::clamp(m.lift, -1.0, 1.0);
    const double bank = std::clamp(m.bank, -1.0, 1.0);
    const double land = unit(m.land);
    const double reach = unit(m.reach);
    const double joy = unit(m.joy);
    const double walk = ease(speed * 3.8) * (1.0 - air) * (1.0 - 0.77 * land) *
                        (1.0 - 0.75 * reach) * (1.0 - joy);
    const double swing = std::sin(cycle);
    const double breath = std::sin(t * 2.45);
    const double bob = swing * swing;
    const double excited = joy * std::sin(t * 6.3);
    const double tilt = -walk * (3.0 + speed * 7.7) - 18.0 * fly * air -
                        9.0 * land - 10.0 * reach;
    const double pitch = tilt + 0.65 * breath - walk * std::cos(cycle * 2.0);
    const double roll = 1.3 * walk * std::cos(cycle) + 18.0 * bank * air - 2.8 * excited;
    const double heave = -1.05 + 0.28 * breath + walk * (-3.3 - speed + 2.2 * bob) -
                         6.2 * land - 1.9 * reach + excited * 0.68 + air * 3.3;
    Pose p;
    if (joint == "Body") {
        p.pitch = pitch;
        p.yaw = 3.5 * walk * swing - 9.0 * reach;
        p.roll = roll;
        p.up = heave;
        p.right = 0.82 * walk * std::cos(cycle);
    } else if (joint == "Head") {
        p.pitch = -tilt * 0.74 + 1.85 * breath + 1.4 * walk * (1.0 - 2.0 * bob) +
                  6.0 * lift * air - 8.0 * reach + 6.0 * joy;
        p.yaw = std::sin(t * 1.13) * (1.0 - speed) * 7.0 + 7.0 * reach + 9.0 * bank;
        p.roll = std::sin(t * 1.92) * 2.4 - 9.0 * bank * air + excited * 5.0;
        p.up = -0.8 * land;
    } else if (joint.starts_with("Eye_")) {
        p.stretch = std::clamp(1.0 - 0.94 * blink(t) - 0.24 * land - 0.28 * joy, 0.055, 1.0);
        p.roll = side * 8.0 * joy;
        p.up = 0.55 * joy;
    } else if (joint == "Rotor") {
        // The rotor is fivefold symmetric. A stride wrap advances one vane.
        p.roll = std::fmod(t * 95.0 + stride * 72.0, 360.0);
    } else if (joint.starts_with("Thigh_") || joint.starts_with("Shin_") ||
               joint.starts_with("Foot_")) {
        const double phase = stride + (side < 0.0 ? 0.5 : 0.0);
        const auto step = footPath(phase, speed, walk);
        // Two 17.5 cm links, with each hip 9 cm off centre. The hip on the
        // lowered side of the pelvis needs a little more knee flexion.
        const double lean = roll / degrees;
        const double z = 35.0 + heave - step.raise - 9.0 * side * std::sin(lean) *
                         std::cos(pitch / degrees);
        const double length = std::hypot(z, step.forward);
        // Soften the last half-centimetre of travel to avoid snapping straight.
        const double span = length <= 34.5 ? length : 35.0 - 0.5 / (1.0 + 2.0 * (length - 34.5));
        const double bend = std::acos(unit(span / 35.0)) * degrees;
        const double thigh = std::atan2(step.forward, z) * degrees + bend;
        const double knee = -2.0 * bend;
        const double airHip = mix(36.0 + 15.0 * side + 11.0 * lift, -6.0 + 4.0 * side, fly);
        const double airKnee = mix(-71.0 + side * 13.0, -28.0 + side * 6.0, fly);
        if (joint.starts_with("Thigh_")) {
            // Undo pelvis roll before the forward swing. Express the product
            // in Unreal's yaw, pitch, roll order so the sole lands level.
            const double a = std::clamp(thigh - pitch, -87.0, 87.0) / degrees;
            const double cr = std::cos(lean), sr = std::sin(lean);
            p.pitch = mix(std::asin(cr * std::sin(a)) * degrees, airHip, air);
            p.yaw = (1.0 - air) * std::atan2(-sr * std::sin(a), std::cos(a)) * degrees;
            p.roll = mix(-std::atan2(sr, cr * std::cos(a)) * degrees, -side * 6.0, air);
        } else if (joint.starts_with("Shin_")) {
            p.pitch = mix(knee, airKnee, air);
        } else {
            p.pitch = mix(step.toe - thigh - knee, 12.0 - 6.0 * fly, air);
        }
    } else if (joint.starts_with("UpperArm_")) {
        const double gesture = side > 0.0 ? reach : 0.0;
        p.pitch = -9.0 + 1.9 * breath + side * swing * walk * (13.0 + 22.0 * speed) -
                  fly * 12.0 + 74.0 * gesture + 75.0 * joy;
        p.roll = -side * (10.0 + 7.0 * land + 19.0 * air + 30.0 * fly +
                           5.0 * gesture + 54.0 * joy + 7.0 * excited);
    } else if (joint.starts_with("Forearm_")) {
        p.pitch = 22.0 + 35.0 * walk * speed + 10.0 * walk * side * swing +
                  22.0 * air - 37.0 * fly + 11.0 * reach + 23.0 * joy;
        p.roll = side * (5.0 + 4.0 * reach);
    } else if (joint.starts_with("Hand_")) {
        p.pitch = 3.0 * breath + 10.0 * walk * swing * side + 12.0 * reach;
        p.yaw = side * (14.0 + 26.0 * fly);
        p.roll = side * (16.0 * joy + 13.0 * reach);
    } else if (joint.starts_with("Wing_")) {
        p.roll = side * mix(86.0 + 0.8 * breath,
                            -9.0 + 2.1 * std::sin(t * 5.6) + 3.0 * side * bank, fly);
        p.pitch = mix(-20.0, 13.0, fly);
        p.yaw = side * mix(-33.0, 3.0, fly);
    } else if (joint.starts_with("WingTip_")) {
        p.roll = side * mix(-154.0, -5.0 + 4.0 * std::sin(t * 5.6 - 0.85), fly);
    } else if (joint.starts_with("Scarf")) {
        const int link = joint == "ScarfA" ? 0 : (joint == "ScarfB" ? 1 : 2);
        const double flow = std::max({speed, fly, 0.78 * air});
        const double wave = std::sin(t * 7.7 - link * 1.12);
        const double drape[] = {-1.0, 13.0, 25.0};
        const double wind[] = {-4.0, 4.0, -2.0};
        const double turn[] = {24.0, 8.0, 4.0};
        p.pitch = mix(drape[link], wind[link], flow) + (2.0 + link * 2.0) * (1.0 + flow) * wave +
                  link * 3.0 * lift * air;
        p.yaw = turn[link] * (1.0 - 0.4 * flow) +
                std::sin(t * 4.6 - link * 0.8) * (4.0 + link * 2.0) - 4.0 * bank;
        p.roll = wave * (5.0 + link * 3.0);
    }
    return p;
}

}  // namespace CourierArt
