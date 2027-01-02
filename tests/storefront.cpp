// Check alignment and contacts against the installed city archives, independent
// of the OSM database used to select the service and access direction.
#include "storefront_render.hpp"
#include "street_contacts.hpp"
#include <iostream>

using namespace ik;
namespace sf = ik::storefront;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void stores(bool french) {
    const auto &map = perthMap(french);
    const auto all = sf::locations(french);
    check(all.size() == (french ? 688u : 138u), "Shop inventory");
    if (french) {
        // Four generic shop fronts were replaced by modelled joinery on rue de Lappe.
        for (F p : {F(6009.372, 8.825, 356.538), F(6012.212, 8.784, 351.317),
                    F(6035.238, 8.640, 368.679), F(6095.112, 8.283, 411.117)}) {
            check(std::none_of(all.begin(), all.end(), [p](const auto &s) {
                      return glm::distance(p, s.wall) < 2.f;
                  }), "Duplicate storefront on rue de Lappe");
            F axis(-.6f, 0, .8f);
            if (p.x < 6010.f)
                axis = -axis;
            Surface wall;
            F q = p + F(0, 1.65f, 0);
            check(map.intersects(q + .23f * axis, q - .07f * axis, V(.03), nullptr, &wall) &&
                      glm::dot(wall.point - V(q), V(axis)) > .05,
                  "Missing modelled shop on rue de Lappe");
        }
    }
    check(std::is_sorted(all.begin(), all.end(),
                         [](const auto &a, const auto &b) { return a.wall.x < b.wall.x; }),
          "Shop spatial index");
    std::array<unsigned, 5> types{};
    unsigned tables = 0;
    sf::Groups groups;
    std::vector<QuayVertex> vertices(12);
    vertices.reserve(12 + sf::capacity(french));
    const auto *base = vertices.data();
    sf::paint(vertices, groups, french);
    check(vertices.data() == base, "Paint reallocated the city vertex buffer");
    check(groups.size() == all.size() && groups.front().first == 12, "Overwrote pre-existing map");
    for (size_t i = 0; i < all.size(); ++i) {
        const auto &s = all[i];
        const auto &g = groups[i];
        ++types.at(unsigned(s.type));
        check(s.style < 12 && s.sign < 8 && std::abs(glm::length(s.normal) - 1.f) < 1.e-5f,
              "Invalid wall frame");
        std::array<float, 8> nearest;
        nearest.fill(160.f);
        for (auto &other : all.first(i))
            if (other.type == s.type)
                nearest[other.sign] = std::min(nearest[other.sign],
                                               std::hypot(other.wall.x - s.wall.x, other.wall.z - s.wall.z));
        check(nearest[s.sign] + .002f >= *std::max_element(nearest.begin(), nearest.end()),
              "Identical signs while another title is available");
        check(g.count(s.wall, false) == g.fine && g.count(s.wall, true) == g.coarse &&
                  g.count(s.wall + 110.f * s.normal, false) == g.coarse &&
                  !g.count(s.wall + 205.f * s.normal, false) && g.fine > g.coarse && g.fine <= 402 &&
                  g.first + g.fine == (i + 1 == all.size() ? vertices.size() : groups[i + 1].first),
              "Shop LOD");
        unsigned sills = 0;
        for (unsigned j = g.first; j < g.first + g.fine; j += 3) {
            const auto &a = vertices.at(j);
            if (glm::unpackHalf1x16(a.uv[1]) > 1.f) {
                ++sills;
                for (unsigned k = j; k < j + 3; ++k) {
                    const auto &v = vertices.at(k);
                    float u = glm::unpackHalf1x16(v.uv[0]), t = glm::unpackHalf1x16(v.uv[1]);
                    check(v.id == sf::Paint && (t == 2.f || t == 3.f) &&
                              glm::distance(v.p, s.at(sf::halfWidth * (2 * u - 1), .5f * (t - 2) - .11f,
                                                      .158f)) < .002f,
                          "Kickboard on the wrong side of the glass");
                }
            }
            check(a.id >= sf::Display && a.id <= sf::Brass && a.params == 8 * unsigned(s.type) + s.sign,
                  "Incorrect shop material");
            F face = glm::cross(vertices.at(j + 1).p - a.p, vertices.at(j + 2).p - a.p);
            check(glm::length(face) > 1.e-5 &&
                      glm::dot(glm::normalize(face), F(a.n[0], a.n[1], a.n[2])) > 125.f,
                  "Invalid shop winding");
        }
        check(sills == 2, "Incomplete shop kickboard");
        auto checkWidth = [&](float x) {
            V q = s.at(x, .18, .62);
            auto floor = map.below(q, .41);
            check(floor.supports() && std::abs(floor.point.y - s.wall.y) < .11, "Floating shop base");
            for (float y : {.28f, 1.65f, 3.52f}) {
                Surface wall;
                check(map.intersects(s.at(x, y, .23), s.at(x, y, -.07), V(.03), nullptr, &wall) &&
                          glm::length(wall.point - V(s.at(x, y, 0.))) < .028,
                      "No existing facade behind storefront");
                const auto hit = sf::contact(french, s.at(x, y, .095), V(.021));
                check(hit.cause && std::abs(glm::length(hit.normal) - 1.) < .001, "Missing panel contact");
            }
        };
        for (float x : {-2.25f, -.72f, 0.f, .72f, 2.25f})
            checkWidth(x);
        // Inspect both edges at 2 cm intervals beside the new portals.
        if (french && (glm::distance(s.wall, F(4349.989, 11.194, -1203.733)) < 2.f ||
                       glm::distance(s.wall, F(3817.416, 9.546, -1469.211)) < 2.f ||
                       glm::distance(s.wall, F(4634.395, 7.06, -793.452)) < 2.f))
            for (int k = -114; k <= 114; ++k)
                checkWidth(.02f * k);
        // A balcony may support the same base as a pavement. Its edge
        // must never be treated as a grade-level shop entrance.
        for (float z : {.39f, .92f, 1.4f, 1.94f, 2.45f, 3.17f, 3.62f}) {
            const auto entrance = map.below(s.at(0., .41f, z), .83);
            check(entrance.supports() && std::abs(entrance.point.y - s.wall.y) < .28,
                  "Balcony or step at entrance");
        }
        auto canopy = sf::contact(french, s.at(0., 2.46, .934), V(.035));
        check(bool(canopy.cause) == s.awning(), "Canvas contact");
        check(!sf::contact(french, s.at(0., 2.17, .77), V(.13)).cause, "Invisible obstacle under awning");
        if (s.terrace) {
            ++tables;
            auto p = s.table();
            check(glm::distance(p, s.wall) > 1.218f + .934f, "Parasol intersects canopy");
            unsigned guests = 0, seats = 0;
            cafe::visit(
                french, p, .6f, 7., [&](const auto &) { ++seats; },
                [&](const auto &, double, unsigned, bool) { ++guests; });
            check(seats == 1 && guests == 2, "Unserved terrace");
        }
    }
    check(tables == (french ? 11u : 8u) && *std::min_element(types.begin(), types.end()),
          "Incomplete shop range");
    std::cout << (french ? "Paris " : "Perth ") << all.size() << " shops " << tables << " tables "
              << (vertices.size() - 12) * sizeof(QuayVertex) << " static bytes\n";
}

int main() {
    stores(true);
    stores(false);
}
