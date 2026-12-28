#pragma once
#include "perth.hpp"
#include <span>

namespace ik::gpu::city {
// Optional offline coarse index stream for the Arc and Madeleine sculptures.
// Entries address *corners* within one decoded block, never another block's
// vertices. The city worker resolves them through the current page index.
class ReliefLod {
    struct Entry {
        uint32_t block, source;
        std::vector<uint16_t> corners;
    };
    using Header = std::array<uint32_t, 3>;
    static constexpr uint32_t magic = 0x324c4b49; // IKL2
    std::vector<Entry> rows;

    static uint32_t checksum(std::span<const Entry> entries) {
        uint32_t crc = 0;
        for (auto &e : entries) {
            Header row{e.block, e.source, uint32_t(e.corners.size())};
            crc = crc32(crc, reinterpret_cast<const Bytef *>(row.data()), sizeof row);
            crc =
                crc32(crc, reinterpret_cast<const Bytef *>(e.corners.data()), unsigned(e.corners.size() * 2));
        }
        return crc;
    }

  public:
    static bool eligible(const District &b) {
        return b.layer == 2 && b.detail == 232 &&
               ((b.lo.x > 300 && b.hi.x < 500 && b.lo.z > -2000 && b.hi.z < -1800) ||
                (b.lo.x > 2400 && b.hi.x < 2600 && b.lo.z > -1500 && b.hi.z < -1300));
    }
    static bool coarse(float distanceSquared, int8_t &history) {
        const float radius = history < 0 ? 100.f : history ? 96.f : 104.f;
        history = distanceSquared > radius * radius;
        return history;
    }
    static uint32_t signature(std::span<const QuayVertex> data) {
        return uint32_t(crc32(0, reinterpret_cast<const Bytef *>(data.data()), unsigned(data.size_bytes())));
    }
    size_t count() const { return rows.size(); }
    void add(unsigned block, std::span<const QuayVertex> data, std::vector<uint16_t> corners) {
        if (corners.empty() || corners.size() % 3 || corners.size() >= data.size() ||
            *std::max_element(corners.begin(), corners.end()) >= data.size())
            throw std::logic_error("Indices IKL2 invalides");
        rows.push_back({block, signature(data), std::move(corners)});
    }
    void save(const std::filesystem::path &path) {
        std::sort(rows.begin(), rows.end(), [](auto &a, auto &b) { return a.block < b.block; });
        auto tmp = path.string() + ".tmp";
        std::ofstream out(tmp, std::ios::binary);
        auto write = [&](Header h) { out.write(reinterpret_cast<const char *>(h.data()), sizeof h); };
        write({magic, uint32_t(rows.size()), checksum(rows)});
        for (auto &e : rows) {
            write({e.block, e.source, uint32_t(e.corners.size())});
            out.write(reinterpret_cast<const char *>(e.corners.data()), e.corners.size() * 2);
        }
        out.close();
        if (!out)
            throw std::runtime_error("Écriture IKL2 impossible");
        std::filesystem::rename(tmp, path);
    }
    bool load(const std::filesystem::path &path, const Metro &metro) {
        rows.clear();
        if (!metro.paris)
            return false;
        std::ifstream in(path, std::ios::binary);
        auto read = [&](Header &h) { return bool(in.read(reinterpret_cast<char *>(h.data()), sizeof h)); };
        Header h{}, row{};
        if (!read(h) || h[0] != magic || !h[1] || h[1] > metro.blocks.size() || h[1] > 256)
            return false;
        std::vector<Entry> staged;
        for (unsigned i = 0; i < h[1]; i++) {
            if (!read(row))
                return false;
            auto [block, crc, n] = row;
            if (block >= metro.blocks.size() || !eligible(metro.blocks[block]) || !n || n % 3 ||
                n >= 3 * metro.blocks[block].count || n > 65535 || (i && staged.back().block >= block))
                return false;
            std::vector<uint16_t> corners(n);
            if (!in.read(reinterpret_cast<char *>(corners.data()), 2 * n) ||
                *std::max_element(corners.begin(), corners.end()) >= 3 * metro.blocks[block].count)
                return false;
            staged.push_back({block, crc, std::move(corners)});
        }
        if (in.peek() != EOF || in.bad() || checksum(staged) != h[2])
            return false;
        rows.swap(staged);
        return true;
    }
    unsigned append(unsigned block, unsigned crc, unsigned first, unsigned count,
                    std::vector<uint16_t> &indices) const {
        auto it = std::lower_bound(rows.begin(), rows.end(), block,
                                   [](auto &e, unsigned id) { return e.block < id; });
        if (it == rows.end() || it->block != block || it->source != crc || it->corners.size() >= count ||
            size_t(first) + count > indices.size() ||
            *std::max_element(it->corners.begin(), it->corners.end()) >= count)
            return 0;
        size_t start = indices.size();
        indices.resize(start + it->corners.size());
        for (uint16_t k : it->corners)
            indices[start++] = indices[first + k];
        return unsigned(it->corners.size());
    }
};
} // namespace ik::gpu::city
