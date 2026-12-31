#pragma once
#include <cstddef>
namespace hui::app {
// One large upload always gets through. Never pair it with another.
struct UploadBudget {
    std::size_t remaining;
    std::size_t slots;
    bool started = false;
    explicit UploadBudget(bool busy) : remaining(768u*1024u), slots(busy ? 1 : 3) {}
    bool take(std::size_t bytes) {
        if (!slots || (started && bytes > remaining)) return false;
        remaining = bytes >= remaining ? 0 : remaining-bytes;
        started = true;
        --slots;
        return true;
    }
};
}
