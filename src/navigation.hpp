#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

// The index uses metres in the flight frame, east along X and south along Z.
// A target on a street is a point on its centreline, never a new launch pad.
namespace ik::nav {
struct Place {
    std::string_view name;
    double x, z;
    bool landmark = false;
};

namespace detail {
#include "navigation_data.inc"

// Fold punctuation and accents without using the process locale. Combining
// accent marks are discarded, so NFD and NFC keyboards produce the same key.
inline std::string fold(std::string_view text) {
    std::string key;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const unsigned char c = text[i];
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
            key += char(c);
        else if (c >= 'A' && c <= 'Z')
            key += char(c + 'a' - 'A');
        else if (c == 0xc3 && i + 1 < text.size()) {
            const unsigned char d = static_cast<unsigned char>(text[++i]) | 32;
            if (d >= 0xa0 && d <= 0xa5)
                key += 'a';
            else if (d == 0xa6)
                key += "ae";
            else if (d == 0xa7)
                key += 'c';
            else if (d >= 0xa8 && d <= 0xab)
                key += 'e';
            else if (d >= 0xac && d <= 0xaf)
                key += 'i';
            else if (d >= 0xb2 && d <= 0xb6)
                key += 'o';
            else if (d >= 0xb9 && d <= 0xbc)
                key += 'u';
            else if (d == 0xbf)
                key += 'y';
        } else if (c == 0xc5 && i + 1 < text.size() && (text[i + 1] & 0xfe) == 0x92) {
            key += "oe";
            ++i;
        }
    }
    return key;
}

struct Position {
    int x, z;
};
struct Edge {
    Position a, b;
    int id;
};
inline Position decode(std::string_view &row) {
    unsigned code = 0;
    for (int i = 0; i < 5; ++i)
        code |= unsigned(row[i] - '0') << (6 * i);
    row.remove_prefix(5);
    // The Z ordinate is biased as before, now signed on 14 bits so that
    // Ney can cross the old northern edge without recoding prior targets.
    const int z = int(code >> 14);
    return {int(code & 16383u) - 2048, z - (z >= 8192 ? 16384 : 0) - 4096};
}

struct Atlas {
    static constexpr int cols = 84, rows = 70;
    static int col(double x) { return int(std::clamp((x + 2048.) / 128., 0., double(cols - 1))); }
    static int row(double z) { return int(std::clamp((z + 4864.) / 128., 0., double(rows - 1))); }
    std::vector<Place> labels;
    std::vector<std::string> keys;
    std::vector<Edge> segments;
    std::vector<std::vector<int>> cells{cols * rows};

    Atlas() {
        labels.reserve(placeCount);
        keys.reserve(placeCount);
        segments.reserve(segmentCount);
        std::string_view map(mapData, sizeof(mapData) - 1);
        while (!map.empty()) {
            auto line = map.substr(0, map.find('\n'));
            map.remove_prefix(line.size() + 1);
            const auto title = line.substr(0, line.find('\t'));
            line.remove_prefix(title.size() + 1);
            const auto target = decode(line);
            const int id = int(labels.size());
            labels.push_back({title, double(target.x), double(target.z), line.empty()});
            keys.push_back(fold(title));
            Position a{};
            while (!line.empty()) {
                if (line.front() == '.') {
                    line.remove_prefix(1);
                    a = decode(line);
                }
                const auto b = decode(line);
                const int index = int(segments.size());
                segments.push_back({a, b, id});
                for (int r = row(std::min(a.z, b.z)); r <= row(std::max(a.z, b.z)); ++r)
                    for (int c = col(std::min(a.x, b.x)); c <= col(std::max(a.x, b.x)); ++c)
                        cells[r * cols + c].push_back(index);
                a = b;
            }
        }
    }

    void visit(double x, double z, double radius, auto callback) const {
        if (!std::isfinite(x) || !std::isfinite(z) || !std::isfinite(radius) || radius < 0.)
            return;
        const int west = col(x - radius), north = row(z - radius);
        const int east = col(x + radius), south = row(z + radius);
        for (int r = north; r <= south; ++r)
            for (int c = west; c <= east; ++c)
                for (int index : cells[r * cols + c]) {
                    const auto &edge = segments[index];
                    const auto a = edge.a, b = edge.b;
                    // Emit each segment only in its first overlapping cell.
                    if ((c > west && c > col(std::min(a.x, b.x))) ||
                        (r > north && r > row(std::min(a.z, b.z))))
                        continue;
                    const double dx = b.x - a.x, dz = b.z - a.z;
                    const double t =
                        std::clamp(((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz), 0., 1.);
                    const double rx = x - a.x - t * dx, rz = z - a.z - t * dz;
                    const double d2 = rx * rx + rz * rz;
                    if (d2 <= radius * radius)
                        callback(edge, d2);
                }
    }
};
inline const Atlas &atlas() {
    static const Atlas instance;
    return instance;
}
} // namespace detail

inline const std::vector<Place> &places() {
    return detail::atlas().labels;
}

inline std::vector<int> search(std::string_view query, std::size_t limit = 12) {
    const auto key = detail::fold(query);
    if (key.empty() || !limit)
        return {};
    const auto &names = detail::atlas().keys;
    using Hit = std::tuple<std::size_t, std::size_t, int>;
    std::vector<Hit> hits;
    for (int id = 0; id < int(names.size()); ++id) {
        const auto offset = names[id].find(key);
        if (offset != std::string::npos)
            hits.emplace_back(offset, names[id].size(), id);
    }
    const auto count = std::min(hits.size(), limit);
    std::partial_sort(hits.begin(), hits.begin() + count, hits.end());
    std::vector<int> result;
    result.reserve(count);
    for (std::size_t i = 0; i < count; ++i)
        result.push_back(std::get<2>(hits[i]));
    return result;
}

// Query actual street axes rather than the single anchor used for guidance.
// Landmarks have no street geometry and will not replace a street label.
inline int nearest(double x, double z, double maxMetres) {
    int id = -1;
    double best = maxMetres * maxMetres;
    detail::atlas().visit(x, z, maxMetres, [&](const detail::Edge &edge, double d2) {
        if (d2 < best || (d2 == best && (id < 0 || edge.id < id))) {
            best = d2;
            id = edge.id;
        }
    });
    return id;
}
inline void nearby(double x, double z, double radius, auto visit) {
    detail::atlas().visit(x, z, radius, [&](const detail::Edge &edge, double) {
        visit(double(edge.a.x), double(edge.a.z), double(edge.b.x), double(edge.b.z));
    });
}
} // namespace ik::nav
