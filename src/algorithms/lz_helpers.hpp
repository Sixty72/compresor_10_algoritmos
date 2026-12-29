#ifndef COMPRESOR_LZ_HELPERS_HPP
#define COMPRESOR_LZ_HELPERS_HPP
#include "algorithms.hpp"
#include <unordered_map>
#include <algorithm>

namespace compresor::lzdetail {
using PositionMap = std::unordered_map<std::uint32_t, std::vector<std::size_t>>;
 
inline std::uint32_t key3(const Bytes &input, std::size_t p) {
    return (static_cast<std::uint32_t>(input[p]) << 16) |
           (static_cast<std::uint32_t>(input[p + 1]) << 8) |
           static_cast<std::uint32_t>(input[p + 2]);
}
 
inline void addPosition(const Bytes &input, std::size_t p, PositionMap &positions) {
    if (p + 2 < input.size())
        positions[key3(input, p)].push_back(p);
}
 
inline std::pair<std::size_t, std::size_t> longestMatch(const Bytes &input, std::size_t p,
                                                        const PositionMap &positions,
                                                        std::size_t window, std::size_t maxLen,
                                                        std::size_t candidateLimit = 96) {
    if (p + 2 >= input.size())
        return {0, 0};
    auto it = positions.find(key3(input, p));
    if (it == positions.end())
        return {0, 0};
    const auto &candidates = it->second;
    std::size_t bestOffset = 0, bestLength = 0, checked = 0;
     
    for (auto rit = candidates.rbegin(); rit != candidates.rend() && checked < candidateLimit;
         ++rit, ++checked) {
        const std::size_t candidate = *rit;
        const std::size_t offset = p - candidate;
        if (offset == 0 || offset > window)
            break;  
         
        std::size_t len = 0;
        while (len < maxLen && p + len < input.size() && input[candidate + len] == input[p + len])
            ++len;
        if (len > bestLength) {
            bestLength = len;
            bestOffset = offset;
        }
    }
    return {bestOffset, bestLength};
}
}  
#endif
