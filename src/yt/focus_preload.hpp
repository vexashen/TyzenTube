#pragma once
#include <string>
#include <algorithm>
namespace yt {
struct FocusPreload {
    std::string id;
    float dwell = 0, cooldown = 0;
    bool sent = false;
    bool enabled = true;
    bool tick(const std::string &next, float dt) {
        dt = std::clamp(dt, 0.f, 0.1f);
        cooldown = std::max(0.f, cooldown - dt);
        if (next != id) {
            id = next;
            dwell = 0;
            sent = false;
            return false;
        }
        if (sent || id.empty()) return false;
        dwell += dt;
        if (dwell < 0.45f || cooldown > 0) return false;
        sent = true;
        cooldown = 3.f;
        return true;
    }
};
}
