// Fit doors to the visible side of vertical walls, never to the OSM node
// alone. The node can be inside the premises or just outside the entrance.
#include "furniture_survey.hpp"
#include <iomanip>
#include <iostream>

using namespace ik;
namespace fs = std::filesystem;
struct Shop {
    uint64_t id;
    std::string kind, area;
    double lon, lat;
    V pos, normal;
    bool terrace = false;
    V at(double x, double y, double z) const {
        return pos + x * glm::cross(up, normal) + y * up + z * normal;
    }
};

static bool fit(Shop &s, const Perth &map, bool paris, V street, V node, double ceiling) {
    auto pavement = [&](V p) { return map.below({p.x, ceiling, p.z}, ceiling); };
    auto ground = pavement(street);
    if (!furniture::Survey::ground(ground))
        return false;
    const V direction = glm::normalize(node - street);
    V from = ground.point + 1.65 * up;
    V to = node + from.y * up + 6. * direction;
    Surface wall;
    if (!map.intersects(from, to, V(.096), nullptr, &wall) || std::abs(wall.normal.y) > .003 ||
        glm::dot(wall.normal, direction) > -.72)
        return false;
    s.normal = glm::normalize(V(wall.normal.x, 0, wall.normal.z));
    s.pos = wall.point;
    if (glm::length(s.pos - (node + s.pos.y * up)) > 8.5 || glm::length(s.pos - from) < 1.7)
        return false;
    // Work up from the public way. A full-height ray against a Haussmann
    // facade finds a balcony or roof terrace above the actual shop.
    // At Elizabeth Quay the approach can start on a raised walkway.
    // Allow a slope across the street but keep the entrance itself flat.
    const double drop = .82 + .04 * glm::distance(street, node);
    auto groundAt = [&](V p) { return map.below({p.x, ground.point.y + .82, p.z}, .82 + drop); };
    auto front = groundAt(s.at(0., 0., .62));
    if (!furniture::Survey::ground(front))
        return false;
    s.pos.y = front.point.y;
    for (double z : {.39, .92, 1.4, 1.94, 2.45, 3.17, 3.62}) {
        auto entry = groundAt(s.at(0., 0., z));
        if (!furniture::Survey::ground(entry) || std::abs(entry.point.y - s.pos.y) > .27)
            return false;
        if (z <= 2.45 && map.intersects(s.at(0., .235, z), s.at(0., 2.17, z), V(.205)))
            return false;
    }
    // At least 4.7 m of continuous masonry on both levels. Check the
    // returns, skirting, pavement, overhead and full canopy projection.
    for (int i = -5; i <= 5; ++i) {
        double side = i * .47;
        auto slab = groundAt(s.at(side, 0., .62));
        if (!furniture::Survey::ground(slab) || std::abs(slab.point.y - s.pos.y) > .095)
            return false;
        for (double y : {.28, 1.62, 2.48, 3.52}) {
            V target = s.at(side, y, 0.);
            Surface hit;
            if (!map.intersects(target + .23 * s.normal, target - .051 * s.normal, V(.032), nullptr, &hit) ||
                glm::dot(hit.normal, s.normal) < .999 || glm::length(hit.point - target) > .026)
                return false;
        }
        V a = s.at(side, .264, .52);
        if (map.intersects(a, s.at(side, 3.46, .52), V(.216, .183, .39)) || furniture::blocked(paris, a, .65))
            return false;
    }
    const auto &roads = roadTraffic(paris);
    bool busy = false;
    roads.tracks(F(s.pos), 8.f, [&](F a, F b) {
        for (V v : {V(a), V(b), .5 * V(a + b)}) {
            V d = v - s.pos;
            if (std::abs(d.y) < 4. && std::abs(glm::dot(d, s.normal)) < 2.4 &&
                std::abs(glm::dot(d, glm::cross(up, s.normal))) < 3.6)
                busy = true;
        }
    });
    return !busy;
}

int main(int argc, char **argv) {
    if (argc != 3)
        throw std::runtime_error("storefront_probe paris|perth work-directory");
    const std::string city = argv[1];
    const fs::path dir = argv[2];
    const bool paris = city == "paris";
    const auto &map = perthMap(paris);
    const std::map<std::string, double> ceiling{{"halles", 17},   {"haussmann", 27}, {"est", 33},
                                                {"bastille", 16}, {"quay", 6},       {"murray", 43},
                                                {"riverside", 16}, {"montmartre", 21}, {"montorgueil", 20},
                                                {"republique", 21}, {"boulevards", 35}, {"portes", 32},
                                                {"cadet", 59}, {"magenta", 40}, {"temple", 27},
                                                {"canal", 31}, {"stalingrad", 39}};
    std::ifstream in(dir / (city + "-fronts.txt"));
    std::vector<Shop> shops;
    std::set<uint64_t> placed;
    Shop s{};
    V street(0.), node(0.);
    while (in >> s.id >> s.kind >> s.area >> s.lon >> s.lat >> node.x >> node.z >> street.x >> street.z) {
        if (placed.contains(s.id) || !fit(s, map, paris, street, node, ceiling.at(s.area)))
            continue;
        if (std::any_of(shops.begin(), shops.end(), [&](const Shop &other) {
                // A generous gap between the canopies, even on a corner.
                return glm::length(s.pos - other.pos) < 5.85;
            }))
            continue;
        shops.push_back(s);
        placed.insert(s.id);
    }
    if (!in.eof() || shops.empty())
        throw std::runtime_error("No shop wall found");
    furniture::Survey survey(paris);
    std::map<std::string, int> tables;
    for (auto &q : shops) {
        if ((q.kind != "Cafe" && q.kind != "Kitchen") || tables[q.area] >= 5)
            continue;
        // A kiosk is a conservative envelope for a pair of terrace chairs,
        // table and parasol. Require clear ground under each foot as well.
        auto p = q.at(0, 0, 2.62);
        furniture::Item envelope{F(p), F(q.normal), furniture::Kind::Kiosk};
        if (!survey.place(envelope, float(ceiling.at(q.area))) ||
            std::abs(envelope.position.y - p.y) > .035 || furniture::blocked(paris, p, 2.3))
            continue;
        bool flat = true;
        for (double x : {-1., -.57, 0., .57, 1.}) {
            auto pos = q.at(x, .18, 2.62);
            auto slab = map.below(pos, .35);
            flat &= furniture::Survey::ground(slab) && std::abs(slab.point.y - p.y) < .013;
        }
        if (!flat)
            continue;
        q.terrace = true;
        ++tables[q.area];
    }
    std::ofstream out(dir / (city + "-placed.txt"));
    out << std::setprecision(12);
    for (auto &q : shops)
        out << q.id << " " << q.kind << " " << q.area << " " << q.lon << " " << q.lat << " " << q.pos.x << " "
            << q.pos.y << " " << q.pos.z << " " << q.normal.x << " " << q.normal.z << " " << q.terrace
            << '\n';
    std::cout << city << " " << shops.size() << " shop walls\n";
    for (auto &[key, n] : tables)
        std::cout << key << " " << n << " terraces\n";
    return !out;
}
