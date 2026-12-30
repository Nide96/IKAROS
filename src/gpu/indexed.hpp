#pragma once
#include "perth.hpp"
#include <bit>
#include <limits>

namespace ik::gpu::city {
// Scratch owned by one decoder. Keep the original order of every triangle,
// so the visibility ranges continue to address the same parts of a page.
class IndexCache {
    std::vector<uint32_t> slots;

    static uint32_t hash(const QuayVertex &q) {
        // All 24 bytes matter, including the half-float UVs and material tag.
        auto words = std::bit_cast<std::array<uint64_t, 3>>(q);
        uint64_t h = words[0] * 0x9e3779b185ebca87ULL ^ words[1] * 0xc2b2ae3d27d4eb4fULL ^
                     words[2] * 0x165667b19e3779f9ULL;
        return uint32_t(h ^ (h >> 32));
    }

  public:
    std::vector<uint16_t> indices;

    // The permanent meshes can exceed 65536 unique vertices. Use a small
    // direct-mapped cache for local reuse (quad corners, adjacent rings)
    // without allocating a hash table as large as the entire city.
    // A collision only misses a reuse. Never merge by position alone.
    static std::vector<uint32_t> resident(std::vector<QuayVertex> &data) {
        if (data.size() > std::numeric_limits<uint32_t>::max())
            throw std::length_error("Maillage résident trop volumineux");
        std::array<uint32_t, 1024> recent{};
        std::vector<uint32_t> result;
        result.reserve(data.size());
        uint32_t used = 0;
        for (const auto &q : data) {
            auto &slot = recent[hash(q) & (recent.size() - 1)];
            if (!slot || std::memcmp(&data[slot - 1], &q, sizeof q)) {
                data[used++] = q;
                slot = used;
            }
            result.push_back(slot - 1);
        }
        data.resize(used);
        return result;
    }

    void pack(std::vector<QuayVertex> &data) {
        constexpr size_t limit = 1u << 16;
        const size_t count = data.size();
        indices.clear();
        if (!count)
            return;
        // At most half full. The high half of each slot is a nonzero hash
        // fingerprint, the low half can use all 65536 possible indices.
        slots.assign(std::bit_ceil(2 * std::min(count, limit)), 0);
        indices.reserve(count);
        const size_t mask = slots.size() - 1;
        size_t used = 0;
        for (const auto &q : data) {
            uint32_t key = hash(q);
            uint32_t tag = (key & 0xffff0000u) | 0x10000u;
            size_t i = key & mask;
            while (slots[i]) {
                if ((slots[i] & 0xffff0000u) == tag && !std::memcmp(&data[uint16_t(slots[i])], &q, sizeof q))
                    break;
                i = (i + 1) & mask;
            }
            if (!slots[i]) {
                if (used == limit || (used + 1) * sizeof q + count * sizeof(uint16_t) >= count * sizeof q) {
                    // Expand the processed prefix backwards. Each index is
                    // <= its original offset, so no unread data is lost.
                    for (size_t j = indices.size(); j > 0; --j)
                        data[j - 1] = data[indices[j - 1]];
                    indices.clear();
                    return;
                }
                slots[i] = tag | uint32_t(used);
                data[used++] = q;
            }
            indices.push_back(uint16_t(slots[i]));
        }
        data.resize(used);
    }
};
} // namespace ik::gpu::city
