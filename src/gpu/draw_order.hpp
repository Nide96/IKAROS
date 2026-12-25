#pragma once
#include "perth.hpp"
#include <numeric>
#include <span>

namespace ik::gpu::city {
// Optional, offline triangle permutations for Paris detail blocks (IKO1).
// Only local triangle numbers are stored. No indices into another block,
// vertices or collision data ever come from the cache.
class DrawOrder {
    struct Entry {
        uint32_t block, source;
        std::vector<uint16_t> order;
    };
    using Header = std::array<uint32_t, 3>;
    static constexpr uint32_t magic = 0x314f4b49, limit = 8u << 20;
    std::vector<Entry> entries;

    static uint32_t signature(std::span<const QuayVertex> data) {
        return uint32_t(crc32(0, reinterpret_cast<const Bytef *>(data.data()), unsigned(data.size_bytes())));
    }
    static bool valid(std::span<const uint16_t> permutation) {
        std::vector<uint8_t> seen(permutation.size());
        for (auto k : permutation)
            if (k >= seen.size() || seen[k]++)
                return false;
        return !seen.empty();
    }
    static uint32_t sum(std::span<const Entry> records) {
        uint32_t crc = 0;
        for (auto &e : records) {
            Header row{e.block, e.source, uint32_t(e.order.size())};
            crc = crc32(crc, reinterpret_cast<const Bytef *>(row.data()), sizeof row);
            crc = crc32(crc, reinterpret_cast<const Bytef *>(e.order.data()), unsigned(e.order.size() * 2));
        }
        return crc;
    }

  public:
    size_t count() const { return entries.size(); }
    void add(unsigned block, std::span<const QuayVertex> src, std::vector<uint16_t> permutation) {
        if (src.size() != permutation.size() * 3 || !valid(permutation))
            throw std::logic_error("Permutation de triangles invalide");
        entries.push_back({block, signature(src), std::move(permutation)});
    }
    void save(const std::filesystem::path &path) {
        std::sort(entries.begin(), entries.end(), [](auto &a, auto &b) { return a.block < b.block; });
        auto tmp = path.string() + ".tmp";
        std::ofstream out(tmp, std::ios::binary);
        auto write = [&](Header h) { out.write(reinterpret_cast<const char *>(h.data()), sizeof h); };
        write({magic, uint32_t(entries.size()), sum(entries)});
        for (auto &e : entries) {
            write({e.block, e.source, uint32_t(e.order.size())});
            out.write(reinterpret_cast<const char *>(e.order.data()), e.order.size() * 2);
        }
        out.close();
        if (!out)
            throw std::runtime_error("Écriture IKO1 impossible");
        std::filesystem::rename(tmp, path);
    }
    bool load(const std::filesystem::path &path, const Metro &metro) {
        entries.clear();
        if (!metro.paris)
            return false;
        std::ifstream in(path, std::ios::binary);
        auto read = [&](Header &h) { return bool(in.read(reinterpret_cast<char *>(h.data()), sizeof h)); };
        Header h{}, row{};
        if (!read(h) || h[0] != magic || h[1] > metro.blocks.size())
            return false;
        std::vector<Entry> staged;
        staged.reserve(h[1]);
        unsigned remaining = limit;
        for (unsigned i = 0; i < h[1]; ++i) {
            if (!read(row))
                return false;
            auto [block, crc, n] = row;
            if (block >= metro.blocks.size() || metro.blocks[block].layer != 2 ||
                n > metro.blocks[block].count || !n || n > 65536 || n > remaining ||
                (i && staged.back().block >= block))
                return false;
            remaining -= n;
            std::vector<uint16_t> order(n);
            if (!in.read(reinterpret_cast<char *>(order.data()), n * 2) || !valid(order))
                return false;
            staged.push_back({block, crc, std::move(order)});
        }
        if (in.peek() != EOF || in.bad() || sum(staged) != h[2])
            return false;
        entries.swap(staged);
        return true;
    }
    // Called on the two decoder threads. Skip stale records independently,
    // including after local edits, new material tags or surface filtering.
    bool append(unsigned block, std::span<const QuayVertex> src, std::vector<QuayVertex> &out) const {
        auto it = std::lower_bound(entries.begin(), entries.end(), block,
                                   [](const Entry &e, unsigned b) { return e.block < b; });
        if (it == entries.end() || it->block != block || it->order.size() * 3 != src.size() ||
            it->source != signature(src))
            return false;
        auto start = out.size();
        out.resize(start + src.size());
        auto dest = out.data() + start;
        for (auto k : it->order) {
            std::copy_n(src.data() + k * 3, 3, dest);
            dest += 3;
        }
        return true;
    }
};
} // namespace ik::gpu::city
