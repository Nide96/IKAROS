// CPU checks against the actual Paris flight boundary and a brute-force
// distance oracle. No window, renderer, profile or physical device needed.
#include "navigation.hpp"
#include "perth.hpp"
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
using namespace ik::nav;

void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

double distance2(const detail::Edge &edge, double x, double z) {
    const glm::dvec2 a(edge.a.x, edge.a.z), b(edge.b.x, edge.b.z), p(x, z);
    const auto d = b - a;
    const auto closest = a + d * std::clamp(glm::dot(d, p - a) / glm::dot(d, d), 0., 1.);
    return glm::dot(p - closest, p - closest);
}

void catalogue() {
    check(places().size() == 4639 && detail::streetCount == 4593, "Unexpected road or landmark count");
    const auto &edges = detail::atlas().segments;
    check(edges.size() == 27365, "Unexpected number of clipped street segments");
    std::vector<double> best(places().size(), std::numeric_limits<double>::infinity());
    for (const auto &edge : edges) {
        const auto &p = places().at(edge.id);
        check(!p.landmark, "Landmark received street geometry");
        check(edge.a.x != edge.b.x || edge.a.z != edge.b.z, "Degenerate street segment");
        for (auto point : {edge.a, edge.b})
            check(ik::parisBoundary(ik::V(point.x, 0., point.z)).gap >= 0., "Street outside Paris");
        best[edge.id] = std::min(best[edge.id], distance2(edge, p.x, p.z));
    }
    for (std::size_t id = 0; id < places().size(); ++id) {
        const auto &p = places()[id];
        check(!p.name.empty() && ik::parisBoundary(ik::V(p.x, 0., p.z)).gap > 0., "Unreachable place");
        check(p.landmark == (id >= detail::streetCount), "Landmark inserted among streets");
        // Rounding a projected point to the metre can move it by sqrt(0.5).
        check(p.landmark || best[id] < .501, "Target is not on the original street");
    }
}

void lookup() {
    check(search("").empty() && search("! -").empty() && search("rue", 0).empty(), "Empty lookup");
    check(search("rue", 7).size() == 7 && search("xyzzy1234").empty(), "Wrong suggestion count");
    const auto matches = search("Montorgueil");
    check(!matches.empty(), "Rue Montorgueil missing");
    const int id = matches.front();
    const auto &p = places().at(id);
    check(id == 2885 && p.name == "Rue Montorgueil" && p.x == 4177 && p.z == -833, "Target changed");
    check(search(" RUE MONTORGUEIL ", 1) == std::vector<int>{id}, "Exact street is not first");
    check(nearest(p.x, p.z, 1.) == id, "Montorgueil target does not identify the street");
    check(nearest(4136.5, -642., 0.) == id && nearest(4204.5, -994.5, 0.) == id, "Remote street ends");
    check(nearest(-4000., 0., 5.) == -1 && nearest(4131., -653., -1.) == -1, "Invalid radius or position");
    check(nearest(std::numeric_limits<double>::quiet_NaN(), 0., 20.) == -1, "Nonfinite position");
    for (const auto &[query, name] : {std::pair{"sacre coeur", "SACRÉ-CŒUR"},
                                      {"SAcré-cœur", "SACRÉ-CŒUR"},
                                      {"tour-eiffel", "TOUR EIFFEL"},
                                      {"rue de rivoli", "Rue de Rivoli"},
                                      {"pont d’Iéna", "Pont d'Iéna"},
                                      {"rue saint denis", "Rue Saint-Denis"},
                                      {"place de la nation", "Place de la Nation"}}) {
        const auto ids = search(query, 1);
        check(ids.size() == 1 && places()[ids.front()].name == name, "Accent, punctuation or rank");
    }
}

void spatial() {
    // Cross grid seams on both axes at several scales and include both
    // corridor extensions. A segment that spans four cells is still drawn once.
    for (const auto &point : {glm::dvec2(4096., -768.), glm::dvec2(4177., -833.), glm::dvec2(7820., 1009.),
                              glm::dvec2(5500., -2780.), glm::dvec2(0., 0.)}) {
        for (double radius : {0., 7.3, 128., 250.5, 12000.}) {
            int expected = 0, actual = 0;
            double best = radius * radius;
            int id = -1;
            for (const auto &edge : detail::atlas().segments) {
                const double d2 = distance2(edge, point.x, point.y);
                if (d2 <= radius * radius) {
                    ++expected;
                    if (d2 < best || (d2 == best && (id < 0 || edge.id < id))) {
                        best = d2;
                        id = edge.id;
                    }
                }
            }
            nearby(point.x, point.y, radius, [&](double, double, double, double) { ++actual; });
            check(actual == expected, "Grid has duplicate or missing segments");
            check(nearest(point.x, point.y, radius) == id, "Incorrect nearest street");
        }
    }
}
} // namespace

int main() try {
    catalogue();
    lookup();
    spatial();
    std::cout << "Paris navigation: " << places().size() << " targets, " << detail::segmentCount
              << " street segments\n";
} catch (const std::exception &e) {
    std::cerr << "Paris navigation: " << e.what() << '\n';
    return 1;
}
