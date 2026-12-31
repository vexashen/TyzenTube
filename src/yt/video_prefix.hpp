#pragma once
#include <string>
#include <string_view>
#include <charconv>
#include <cstdint>
namespace yt {
struct VideoPrefix {
    static constexpr std::size_t limit = 512 * 1024;
    std::string url, bytes;
    std::int64_t total = 0;
    bool matches(const std::string &target) const {
        return !bytes.empty() && bytes.size() <= limit &&
            total >= static_cast<std::int64_t>(bytes.size()) && url == target;
    }
    static std::int64_t length(long status, std::string_view range, std::size_t n) {
        if (status != 206 || !n || n > limit) return 0;
        const auto start = "bytes 0-" + std::to_string(n-1) + "/";
        if (range.substr(0,start.size()) != start) return 0;
        range.remove_prefix(start.size());
        std::int64_t size = 0;
        auto r = std::from_chars(range.data(), range.data()+range.size(), size);
        if (r.ec != std::errc{} || r.ptr != range.data()+range.size() ||
            size < static_cast<std::int64_t>(n)) return 0;
        return size;
    }
};
}
