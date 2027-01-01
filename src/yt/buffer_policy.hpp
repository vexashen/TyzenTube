#pragma once
#include <cstdint>
namespace yt {
inline double downloaded_seconds(std::uint64_t bytes, std::int64_t bits_per_second) {
    return bits_per_second > 0 ? 8.0 * bytes / bits_per_second : -1.0;
}
struct BufferPolicy {
    int initial_ms(bool live, bool seek, bool seeded, double ahead) const {
        if (level || live || ahead < 1.5) return target(live,seek,seeded);
        return seek || seeded ? 90 : 120;
    }
    int level = 0;
    std::int64_t dry = 0, stable = 0;
    bool armed = true;
    int target(bool live, bool seek, bool seeded = false) const {
        return live ? 600 : level == 2 ? 550 : level ? 350 : seek ? 140 : seeded ? 110 : 180;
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
// Only sound actually accepted by the sink earns another recovery window.
// A jump in media timestamps must never re-arm a failed read by itself.
struct AudioRecovery {
    int attempts = 0;
    std::uint64_t frames = 0;
    bool retry() {
        if (attempts >= 12) return false;
        ++attempts;
        frames = 0;
        return true;
    }
    void wrote(std::uint64_t count, unsigned rate) {
        if (attempts && (frames += count) >= 30ULL*rate) *this = {};
    }
};
inline bool sound_first(bool live, std::uint64_t queued, unsigned rate) {
    return !live && queued < rate/10;
}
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
