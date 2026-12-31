#pragma once
#include <cstdint>
namespace yt {
struct BufferPolicy {
    int level = 0;
    std::int64_t dry = 0, stable = 0;
    bool armed = true;
    int target(bool live, bool seek, bool seeded = false) const {
        return live ? 600 : level == 2 ? 550 : level ? 350 : (seek || seeded) ? 140 : 180;
    }
    bool sample(std::int64_t now, bool empty) {
        if (!empty) {
            dry = 0;
            if (!stable) stable = now;
            if (now - stable >= 500000) armed = true;
            if (level && now - stable >= 20000000) { --level; stable = now; }
            return false;
        }
        stable = 0;
        if (!dry) dry = now;
        if (!armed || now - dry < 120000) return false;
        armed = false;
        if (level < 2) ++level;
        return true;
    }
};
struct FreezeGuard {
    float stalled_s = 0;
    double last = 0;
    bool sample(float dt, double clock, bool fresh, bool enabled) {
        bool reset = !enabled || fresh || dt <= 0 || dt > 1 || clock < last - .5 || clock > last + 4;
        last = clock;
        stalled_s = reset ? 0 : stalled_s + dt;
        return stalled_s >= 12;
    }
};
}
