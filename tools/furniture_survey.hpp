#pragma once
// Offline CPU checks against the final, patched collision surfaces. No part
// of this code, tile reads or actor sampling runs in flight.
#include "city_walks_paths.hpp"
#include "furniture_layout.hpp"
#include "marais_vie.hpp"
#include "perth.hpp"
#include "perth_materials.hpp"
#include "perth_walk.hpp"
#include "rail.hpp"
#include "terrace.hpp"
#include "water_motion.hpp"
#include <map>
#include <set>

namespace ik::furniture {
inline bool tooClose(const Item &i, const Item &other) {
    const F d = other.position - i.position;
    if (std::abs(d.y) > 4.f || std::abs(d.x) > 10.f || std::abs(d.z) > 10.f)
        return false;
    for (F n : {i.axis, i.right(), other.axis, other.right()}) {
        auto extent = [n](const Item &a) {
            F e = a.extent();
            return e.x * std::abs(glm::dot(n, a.right())) + e.z * std::abs(glm::dot(n, a.axis));
        };
        if (std::abs(glm::dot(d, n)) > extent(i) + extent(other) + .28f)
            return false;
    }
    return true;
}

class Survey {
    const bool paris;
    const Perth &map;
    const ParisTraffic &roads;
    StreetMap street;
    std::map<int, std::vector<uint8_t>> tiles;
    struct Point {
        F p;
        float radius;
        bool lamp = false;
    };
    std::map<std::pair<int, int>, std::vector<Point>> reserved;
    static int cell(float x) { return (int)std::floor(x / 16.f); }
    float asphalt(F p) {
        F2 grid = paris ? F2(p.x + 2048.f, p.z + 4096.f) : (F2(p.x, p.z) + 7800.f) * (8192.f / 15600.f);
        grid -= .5f;
        auto read = [&](int x, int z) -> float {
            const int key = (x >> 8) + (z >> 8) * 64;
            auto &bytes = tiles[key];
            if (bytes.empty()) {
                auto raw = street.read(x >> 8, z >> 8);
                bytes.assign(raw, raw + street.bytes);
            }
            return bytes[4 * ((x & 255) + 256 * (z & 255))];
        };
        const int x = (int)grid.x, z = (int)grid.y;
        const float u = grid.x - x, v = grid.y - z;
        return std::lerp(std::lerp(read(x, z), read(x + 1, z), u),
                         std::lerp(read(x, z + 1), read(x + 1, z + 1), u), v);
    }
    bool occupied(const Item &i) const {
        const F p = i.position;
        for (int z = cell(p.z - 10); z <= cell(p.z + 10); ++z)
            for (int x = cell(p.x - 10); x <= cell(p.x + 10); ++x) {
                auto it = reserved.find({x, z});
                if (it == reserved.end())
                    continue;
                for (const auto &[point, radius, lamp] : it->second) {
                    const F d = point - p;
                    const float r = lamp && i.kind == Kind::Kiosk ? 1.10f : radius;
                    if ((lamp || std::abs(d.y) < 4.4f) && std::abs(d.x) < r + 2.25f &&
                        std::abs(d.z) < r + 2.25f && i.planDistance(point) <= r)
                        return true;
                }
            }
        bool hit = false;
        auto check = [&](F q, float reach) {
            if (std::abs(q.y - p.y) < 4.1f && i.planDistance(q) <= reach)
                hit = true;
        };
        auto sweep = [&](F a, F b, float reach) {
            int n = (int)std::ceil(glm::length(b - a) / .35f);
            for (int k = 0; k <= n && !hit; ++k)
                check(glm::mix(a, b, float(k) / std::max(1, n)), reach);
        };
        roads.localSites(p, 17.f, [&](const traffic::Site &site) {
            site.signs([&](const traffic::Approach &lane) { check(lane.post, .65f); });
            if (site.pedestrian())
                sweep(site.start, site.end, 1.35f);
        });
        roads.visit(p, 0., 8.f, [&](const ParisTraffic::Pose &q, float) {
            if (q.parked)
                sweep(q.position - 2.24f * q.axis, q.position + 2.24f * q.axis, 1.22f);
        });
        roads.tracks(p, 10.f, [&](F a, F b) { sweep(a, b, 1.08f); });
        if (!paris)
            perth_life::footpaths().tracks(p, 7.f, [&](F a, F b) { sweep(a, b, .94f); });
        return hit;
    }

  public:
    void avoid(F p, float radius) { reserved[{cell(p.x), cell(p.z)}].push_back({p, radius}); }
    explicit Survey(bool paris) : paris(paris), map(perthMap(paris)), roads(roadTraffic(paris)) {
        street.open(paris ? "assets/paris/streets.iks" : "assets/perth/streets.iks");
        // IKL1 records bulb heights. Its horizontal exclusion must extend
        // all the way to ground level even when the head is eight metres up.
        for (F p : map.metro.lampPositions)
            reserved[{cell(p.x), cell(p.z)}].push_back({p, .61f, true});
        // Reserve the entire swept strip, including passing pairs, leashes
        // and both semicircular turns. Worker-generated samples aren't needed.
        auto reserveWalk = [&](const city_walks::Course &c, const city_walks::Level *levels) {
            const float floor = .001f * levels[c.first].height[3];
            const int n = int(std::ceil(c.length / .31f));
            for (int k = 0; k <= n; ++k) {
                F2 q = c.start + c.axis * (k * c.length / n);
                avoid({q.x, floor, q.y}, c.width + 1.14f);
            }
        };
        for (unsigned j = 0; j < std::size(city_walks::courses); ++j)
            if ((j < city_walks::parisCount) == paris)
                reserveWalk(city_walks::courses[j], city_walks::levels);
        // Keep the new walks clear, including the east alley at Sully.
        if (paris)
            for (const auto &way : marais_vie::ways)
                reserveWalk(way.route, marais_vie::grades);
        for (auto tables :
             {std::span<const cafe::Table>(paris ? cafe::rivoli : cafe::quay, 3),
              std::span<const cafe::Table>(cafe::champsTables, paris ? std::size(cafe::champsTables) : 0),
              std::span<const cafe::Table>(cafe::coeur, paris ? std::size(cafe::coeur) : 0),
              std::span<const cafe::Table>(cafe::stravinsky, paris ? std::size(cafe::stravinsky) : 0)})
            for (auto &t : tables)
                avoid(t.center, 1.74f);
        if (paris) {
            for (const auto &course : paris_walk::courses)
                for (float a = 0; a < course.length + .31f; a += .31f)
                    avoid(paris_walk::position(course, {a, 0, 1, 0}).point, course.radius + 1.23f);
            for (const auto &s : rail::fleet())
                for (double d = 0; d <= s.strip; d += .42)
                    avoid(s.point(d), 4.4f);
            const auto &tour = roads.excursion();
            for (double t = 0; t < tour.duration(); t += .05)
                avoid(tour.pose(t).position, 1.95f);
        } else {
            for (const auto &w : perth_life::walks)
                for (int j = 0; j <= 420; ++j) {
                    const F2 q = glm::mix(w.path.a, w.path.b, j / 420.f);
                    avoid({q.x, w.height, q.y}, w.path.radius + 1.17f);
                }
        }
    }
    // Sample all footprint edges and the interior at 32 cm or finer. A
    // tightly curved kerb, an opening, a roof or a pre-existing piece of
    // street furniture disqualifies the location. Test the volume too.
    bool place(Item &i, float ceiling) {
        const F e = i.extent();
        const auto surface = map.below({i.position.x, ceiling, i.position.z}, ceiling);
        if (!ground(surface))
            return false;
        i.position.y = float(surface.point.y);
        if (occupied(i))
            return false;
        // A short vertical ray alone would accept the ground mesh inside a
        // tall block or the original floor under a station. Keep open sky
        // over all new furniture, allowing only foliage high above the feet.
        const auto skyline = map.below({i.position.x, 410, i.position.z}, 410);
        if (skyline.point.y > surface.point.y + .1 &&
            (skyline.kind != Site::Obstacle || skyline.point.y > surface.point.y + 25.))
            return false;
        const int nx = std::max(2, int(std::ceil(2 * e.x / .32f)));
        const int nz = std::max(2, int(std::ceil(2 * e.z / .32f)));
        for (int k = 0; k <= nx; ++k)
            for (int j = 0; j <= nz; ++j) {
                auto pos = i.at(std::lerp(-e.x, e.x, k / float(nx)), 0, std::lerp(-e.z, e.z, j / float(nz)));
                if (asphalt(pos) > 61.f)
                    return false;
                auto bottom = map.below(V(pos) + .19 * up, .39);
                if (!ground(bottom) || std::abs(bottom.point.y - i.position.y) > .045)
                    return false;
                V a = V(pos) + .24 * up, b = V(pos) + double(e.y + .014f) * up;
                if (map.intersects(a, b, V(.249, .172, .249)))
                    return false;
            }
        return true;
    }
    static bool ground(const Surface &s) {
        return (s.kind == Site::Terrain || s.kind == Site::Deck) && s.normal.y > .995;
    }
};
} // namespace ik::furniture
