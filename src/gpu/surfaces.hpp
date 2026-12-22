#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstring>
#include <vector>
#include <stdexcept>

// Draw-only cleanup. Never edit the collision BVH or an archive. Only merge
// identical corners, in the same winding and within one draw/LOD domain.
namespace ik::gpu::surfaces {
struct Audit {
    uint64_t checked = 0, duplicates = 0, conflicts = 0;
    Audit &operator+=(const Audit &other) {
        checked += other.checked;
        duplicates += other.duplicates;
        conflicts += other.conflicts;
        return *this;
    }
};

class Filter {
    std::vector<uint32_t> slots;
    static uint32_t mix(uint32_t x) {
        x ^= x >> 16;
        x *= 0x7feb352du;
        x ^= x >> 15;
        return x * 0x846ca68bu;
    }
    static uint32_t hash(const auto &p) {
        return mix(std::bit_cast<uint32_t>(p.x)) ^ std::rotl(mix(std::bit_cast<uint32_t>(p.y)), 11) ^
               std::rotl(mix(std::bit_cast<uint32_t>(p.z)), 22);
    }

  public:
    Audit total;
    // The accessor references the compacted prefix or unread suffix of the
    // same array. A cyclic permutation retains winding. Opposite windings
    // and different finishes are logged, even on the exact same footprint.
    template <class Item, class Get> unsigned compact(Item *items, unsigned count, Get vertex) {
        if (!count)
            return 0;
        if (count % 3)
            throw std::invalid_argument("Incomplete triangle list");
        slots.assign(std::bit_ceil(std::max(4u, 2 * (count / 3))), 0);
        const unsigned mask = unsigned(slots.size() - 1);
        unsigned write = 0;
        total.checked += count / 3;
        for (unsigned i = 0; i < count; i += 3) {
            unsigned k =
                mix(hash(vertex(items[i]).p) + hash(vertex(items[i + 1]).p) + hash(vertex(items[i + 2]).p)) &
                mask;
            bool same = false, overlap = false;
            while (slots[k]) {
                unsigned base = slots[k] - 1;
                for (unsigned j = 0; j < 3; ++j) {
                    const auto &a = vertex(items[base + j]);
                    if (a.p != vertex(items[i]).p)
                        continue;
                    const auto &b = vertex(items[base + (j + 1) % 3]);
                    const auto &c = vertex(items[base + (j + 2) % 3]);
                    const auto &u = vertex(items[i + 1]), &v = vertex(items[i + 2]);
                    if (b.p == u.p && c.p == v.p) {
                        bool identical = !std::memcmp(&a, &vertex(items[i]), sizeof a) &&
                                         !std::memcmp(&b, &u, sizeof b) && !std::memcmp(&c, &v, sizeof c);
                        if (identical) {
                            same = true;
                            break;
                        }
                        overlap = true;
                    } else if (b.p == v.p && c.p == u.p)
                        overlap = true;
                }
                k = (k + 1) & mask;
            }
            // Preserve the original draw order when the same footprint
            // also has another finish (e.g. stone, paint, stone).
            if (same && !overlap) {
                ++total.duplicates;
                continue;
            }
            total.conflicts += overlap;
            slots[k] = write + 1;
            if (write != i)
                std::copy_n(items + i, 3, items + write);
            write += 3;
        }
        return write;
    }
    template <class V> unsigned triangles(V *v, unsigned count) {
        return compact(v, count, [](const V &q) -> const V & { return q; });
    }
};
} // namespace ik::gpu::surfaces
