#pragma once
#include "resources.hpp"
#include "world.hpp"
#include <stdexcept>
#include <zlib.h>

namespace ik {
namespace parisInventory {
#include "paris_genres.inc"
static_assert(sizeof(genera) == (count + 3u) / 4u);
} // namespace parisInventory

// Optional Paris Data overlay. A position is stored in the same float32
// metre frame as IKS3. No nearest-neighbour match, even in dense gardens.
class ParisEssences {
    struct Entry {
        float x, z;
        std::uint16_t species, circumferenceCm;
        bool operator<(const Entry &b) const { return x < b.x || (x == b.x && z < b.z); }
    };
    static_assert(sizeof(Entry) == 12);
    std::vector<Entry> rows;

    const Entry *lookup(F pos) const {
        auto it = std::lower_bound(rows.begin(), rows.end(), Entry{pos.x, pos.z, 0, 0});
        return it != rows.end() && it->x == pos.x && it->z == pos.z ? &*it : nullptr;
    }

  public:
    explicit ParisEssences(const std::filesystem::path &path = resource("assets/paris/essences.ike")) {
        if (!std::filesystem::exists(path))
            return; // Old installations retain their original IKS3 models.
        std::ifstream in(path, std::ios::binary);
        char magic[4];
        std::uint32_t count, hash;
        auto invalid = [] { throw std::runtime_error("Paris • inventaire des arbres invalide"); };
        if (!in.read(magic, 4) || std::memcmp(magic, "IKE1", 4) ||
            !in.read(reinterpret_cast<char *>(&count), 4) || !in.read(reinterpret_cast<char *>(&hash), 4) ||
            !count || count > 300000)
            invalid();
        rows.resize(count);
        const auto bytes = static_cast<uInt>(count * sizeof(Entry));
        if (!in.read(reinterpret_cast<char *>(rows.data()), bytes) || in.peek() != EOF ||
            crc32(0, reinterpret_cast<const Bytef *>(rows.data()), bytes) != hash)
            invalid();
        for (size_t i = 0; i < rows.size(); ++i) {
            auto &r = rows[i];
            if (!(abs(r.x - 2048.f) < 4096.f && abs(r.z) < 4096.f) || (i && !(rows[i - 1] < r)) ||
                (r.species && (r.species < 5 || r.species > 7)) || r.circumferenceCm > 1000)
                invalid();
            // The compact extra genera are keyed by the exact inventory revision.
            // Keep older valid inventories readable and never index them by proximity.
            if (!r.species && count == parisInventory::count && hash == parisInventory::checksum) {
                unsigned genus = (parisInventory::genera[i / 4] >> (2 * (i % 4))) & 3u;
                if (genus)
                    r.species = uint16_t(7 + genus);
            }
        }
    }

    int model(F pos, int fallback) const {
        const Entry *e = lookup(pos);
        return e && e->species ? e->species : fallback;
    }
    float radius(F pos, float fallback) const {
        const Entry *e = lookup(pos);
        return e && e->circumferenceCm ? e->circumferenceCm / float(200. * pi) : fallback;
    }
};
} // namespace ik
