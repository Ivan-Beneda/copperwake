#pragma once

#include "CourierPose.h"

namespace CourierArt {

// Test the transform chain independently of the two-link pose solver. All
// distances here are in centimetres, matching the engine's local transforms.
inline bool checkPoses() {
    struct Point { double right, forward, up; };
    const auto apply = [](const Pose& p, Point v) -> Point {
        const double r = p.roll / Detail::degrees;
        const double a = p.pitch / Detail::degrees;
        const double y = p.yaw / Detail::degrees;
        const double x = std::cos(r) * v.right + std::sin(r) * v.up;
        const double z = std::cos(r) * v.up - std::sin(r) * v.right;
        const double f = std::cos(a) * v.forward - std::sin(a) * z;
        return {p.right + std::cos(y) * x + std::sin(y) * f,
                p.forward + std::cos(y) * f - std::sin(y) * x,
                p.up + std::cos(a) * z + std::sin(a) * v.forward};
    };
    for (const int side : {-1, 1}) {
        for (const double speed : {0.35, 0.7, 1.0}) {
            for (int i = -10; i <= 10; ++i) {
                const double phase = i * 0.006;
                const Motion m{1.1 + i * 0.29, (side < 0 ? 0.5 : 1.0) + phase, speed};
                const auto foot = sample(side < 0 ? "Foot_L" : "Foot_R", m);
                const auto shin = sample(side < 0 ? "Shin_L" : "Shin_R", m);
                const auto thigh = sample(side < 0 ? "Thigh_L" : "Thigh_R", m);
                const auto sole = [&](double right, double forward) {
                    Point v = apply(foot, {right, forward, -7.5});
                    v.up -= 17.5;
                    v = apply(shin, v);
                    v.up -= 17.5;
                    v = apply(thigh, v);
                    v.right += 9.0 * side;
                    v = apply(sample("Body", m), v);
                    v.up += 42.5;
                    return v;
                };
                // The shoe lands level and travels back at the root's speed.
                if (std::abs(sole(0, -6).up) > 0.01 || std::abs(sole(0, 11).up) > 0.01 ||
                    std::abs(sole(5, 0).up) > 0.01 || std::abs(sole(-5, 0).up) > 0.01)
                    return false;
                const double travel = phase * (88.0 + 67.0 * speed);
                if (std::abs(sole(0, 0).forward + travel) > 0.35)
                    return false;
            }
        }
    }

    constexpr std::string_view names[] = {
        "Body", "Head", "Eye_L", "Eye_R", "Pack", "Rotor", "ScarfA", "ScarfB", "ScarfC",
        "UpperArm_L", "UpperArm_R", "Forearm_L", "Forearm_R", "Hand_L", "Hand_R",
        "Thigh_L", "Thigh_R", "Shin_L", "Shin_R", "Foot_L", "Foot_R",
        "Wing_L", "Wing_R", "WingTip_L", "WingTip_R"
    };
    for (int i = 0; i < 4096; ++i) {
        const Motion m{i * 0.015, i * 0.008, (i % 35) / 34.0, (i % 90) / 89.0,
                       std::sin(i * 0.013), (i % 117) / 116.0, std::cos(i * 0.005),
                       (i % 51) / 50.0, (i % 75) / 74.0, (i % 215) / 214.0};
        for (const auto joint : names) {
            const auto v = sample(joint, m);
            for (const double x : {v.pitch, v.yaw, v.roll, v.forward, v.right, v.up, v.stretch})
                if (!std::isfinite(x)) return false;
            if (v.stretch < 0.05 || v.stretch > 1.0) return false;
        }
    }

    const Motion glide{0.25, 0, 0, 1, -0.5, 1};
    const Motion reach{0.5, 0, 0, 0, 0, 0, 0, 0, 1};
    const Motion land{0.75, 0, 0, 0, 0, 0, 0, 1};
    return sample("Eye_R", Motion{1.81}).stretch < 0.1 &&
           sample("Eye_L", Motion{2.1}).stretch == 1.0 &&
           sample("Wing_R", {}).roll > 70.0 && sample("Wing_L", {}).roll < -70.0 &&
           sample("Wing_R", glide).roll < -6.0 && sample("Wing_L", glide).roll > 6.0 &&
           std::abs(sample("WingTip_L", glide).roll) < 10.0 &&
           sample("UpperArm_R", reach).pitch > 55.0 &&
           sample("Body", land).up < -6.0;
}

}  // namespace CourierArt
