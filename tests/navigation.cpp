// CPU checks against the actual Paris flight boundary and a brute-force
// distance oracle. No window, renderer, profile or physical device needed.
#include "navigation.hpp"
#include "paris_outline.hpp"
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
    check(places().size() == 5448 && detail::streetCount == 5358, "Unexpected road or landmark count");
    const auto &edges = detail::atlas().segments;
    check(edges.size() == 34030, "Unexpected number of clipped street segments");
    std::vector<double> best(places().size(), std::numeric_limits<double>::infinity());
    for (const auto &edge : edges) {
        const auto &p = places().at(edge.id);
        check(!p.landmark, "Landmark received street geometry");
        check(edge.a.x != edge.b.x || edge.a.z != edge.b.z, "Degenerate street segment");
        for (auto point : {edge.a, edge.b})
            check(ik::parisBoundary(ik::V(point.x, 0., point.z)).gap >= 0., "Street outside Paris");
        best[edge.id] = std::min(best[edge.id], distance2(edge, p.x, p.z));
    }
    // A profile may keep numeric destinations from 0.67. Fingerprint the
    // old ordered UTF-8 names, including the 46 intermediate landmarks.
    std::uint64_t ids = 14695981039346656037ull;
    std::uint64_t oldTargets = ids;
    const auto mix = [&](unsigned char ch) { oldTargets = (oldTargets ^ ch) * 1099511628211ull; };
    for (std::size_t id = 0; id < places().size(); ++id) {
        const auto &p = places()[id];
        check(!p.name.empty() && ik::parisBoundary(ik::V(p.x, 0., p.z)).gap > 0., "Unreachable place");
        check(p.landmark == ((id >= 4593 && id < 4639) || (id >= 5174 && id < 5208) ||
                             (id >= 5314 && id < 5318) || id >= 5442), "Wrong kind of map target");
        if (id < 5318) {
            for (unsigned char ch : p.name)
                mix(ch);
            mix(0);
            for (double c : {p.x, p.z}) {
                const auto n = static_cast<std::uint32_t>(static_cast<int>(c));
                for (int shift = 0; shift < 32; shift += 8)
                    mix(static_cast<unsigned char>(n >> shift));
            }
        }
        if (id < 4639) {
            for (unsigned char ch : p.name)
                ids = (ids ^ ch) * 1099511628211ull;
            ids *= 1099511628211ull;
        }
        // Rounding a projected point to the metre can move it by sqrt(0.5).
        check(p.landmark || best[id] < .501, "Target is not on the original street");
    }
    check(oldTargets == 0x0b181f73a79cd262ull, "Saved 0.68.4 names, order or coordinates changed");
    check(ids == 0x6e77726e9385e27cull, "Saved 0.67 navigation IDs changed");
}

void boundary() {
    using namespace ik;
    static_assert(parisSites.size() == 95);
    for (const auto &site : parisSites)
        check(parisBoundary(site.probe).gap > 0., "Launch site lost");
    for (V p : {V{4050, 0, -4040}, V{4077, 0, -4504}, V{4056, 0, -3938}, V{4064, 0, -3974}, V{6080, 0, 1350}, V{7978, 0, -834}, V{6970, 0, -1540}, V{7163, 0, 1689},
                V{6618, 0, -54}, V{7290, 0, -1270}, V{7650, 0, -450}, V{8300, 0, -350}}) {
        const auto edge = parisBoundary(p);
        check(edge.gap >= 49.99 && edge.gap == parisBoundary(p + 500. * up).gap, "East missing or sloped");
    }
    for (V p : {V{4050, 0, -4610}, V{-1952, 0, 0}, V{2048, 0, 4000}, V{5500, 0, -3384}, V{8350, 0, -350},
                V{7000, 0, 1920}, V{6230, 0, -1980}}) {
        const auto edge = parisBoundary(p);
        check(std::abs(edge.gap) < 1.e-7 && horiz(edge.outward) > .99, "Incorrect cardinal boundary");
        const auto normal = glm::normalize(edge.outward);
        check(parisBoundary(p + normal).gap < -.99 && parisBoundary(p - normal).gap > .99,
              "Incorrect orientation at flight limit");
    }
    const auto &outline = parisOutline();
    check(outline.size() > 10 && outline.front() == outline.back(), "Open flight outline");
    double area = 0.;
    for (size_t i = 1; i < outline.size(); ++i) {
        const glm::dvec2 a(outline[i - 1]), b(outline[i]);
        area += .5 * (a.x * b.y - a.y * b.x);
        for (int j = 0; j < 8; ++j) {
            const auto v = glm::mix(a, b, j / 8.);
            const V p{v.x, 100., v.y};
            const auto e = parisBoundary(p);
            check(std::abs(e.gap) < .1, "Map outline deviates from playable edge");
            const auto normal = glm::normalize(e.outward);
            // At a concave join one normal can enter the neighbouring
            // primitive. The ray from the shared interior still exits.
            const auto ray = glm::normalize(p - V(5500., 100., -1324.));
            check(parisBoundary(p - normal).gap > .8 && parisBoundary(p + 3. * ray).gap < 0.,
                  "Interior seam displayed as outer boundary");
        }
    }
    check(std::abs(area - 62848069.) < 1000., "Paris surface area differs from survey");
    int count = 0;
    parisBorder({8320, -350}, {135, 80}, .32f, [&](F2 a, F2 b) {
        for (auto v : {a, b})
            check(std::abs(v.x) <= 135.01 && std::abs(v.y) <= 80.01, "Unclipped eastern outline");
        ++count;
    });
    check(count > 0, "Missing zoomed outline");
    count = 0;
    parisBorder({4050, -4610}, {135, 80}, .32f, [&](F2 a, F2 b) {
        for (auto v : {a, b})
            check(std::abs(v.x) <= 135.01 && std::abs(v.y) <= 80.01, "Unclipped northern outline");
        ++count;
    });
    check(count > 0, "Missing zoomed northern outline");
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
                                      {"place de la nation", "Place de la Nation"},
                                      {"rue de belleville", "Rue de Belleville"},
                                      {"rue de menilmontant", "Rue de Ménilmontant"},
                                      {"place gambetta", "Place Gambetta"},
                                      {"place leon blum", "Place Léon Blum"},
                                      {"rue montgallet", "Rue Montgallet"},
                                      {"le bataclan", "Le Bataclan"},
                                      {"cirque d hiver", "Cirque d’Hiver"},
                                      {"eglise saint ambroise", "Église Saint-Ambroise"},
                                      {"eglise saint joseph des nations", "Église Saint-Joseph-des-Nations"},
                                      {"eglise sainte marguerite", "Église Sainte-Marguerite"},
                                      {"cafe charbon", "Café Charbon"},
                                      {"place du 8 fevrier 1962", "Place du 8-Février-1962"},
                                      {"le train bleu", "Le Train Bleu"},
                                      {"marche beauvau", "Marché Beauvau"},
                                      {"eglise saint antoine des quinze vingts", "Église Saint-Antoine-des-Quinze-Vingts"},
                                      {"aux cadrans", "Aux Cadrans"},
                                      {"viaduc des arts", "Viaduc des Arts"},
                                      {"metro jules joffrin", "Métro Jules Joffrin"},
                                      {"metro simplon", "Métro Simplon"},
                                      {"metro porte de clignancourt", "Métro Porte de Clignancourt"},
                                      {"boulevard ney", "Boulevard Ney"},
                                      {"rue du simplon", "Rue du Simplon"},
                                      {"les jardins du ruisseau", "Les Jardins du Ruisseau"},
                                      {"theatre des beliers", "Théâtre des Béliers Parisiens"},
                                      {"tram angelique compoint", "Tram Angélique Compoint · Porte de Montmartre"},
                                      {"tram diane arbus", "Tram Diane Arbus · Porte des Poissonniers"},
                                      {"rue du poteau", "Rue du Poteau"},
                                      {"rue ordener", "Rue Ordener"},
                                      {"place jules joffrin", "Place Jules Joffrin"},
                                      {"fontaine gambetta", "Fontaine Gambetta"},
                                      {"eglise notre dame de la croix", "Église Notre-Dame-de-la-Croix"},
                                      {"porte principale du pere lachaise", "Porte principale du Père-Lachaise"},
                                      {"crematorium du pere lachaise", "Crématorium du Père-Lachaise"},
                                      {"gare de lyon", "Gare de Lyon"},
                                      {"cimetiere du pere lachaise", "Cimetière du Père-Lachaise"}}) {
        const auto ids = search(query, 1);
        check(ids.size() == 1 && places()[ids.front()].name == name, "Accent, punctuation or rank");
    }
}

void spatial() {
    // Cross grid seams on both axes at several scales and include both
    // corridor extensions. A segment that spans four cells is still drawn once.
    for (const auto &point : {glm::dvec2(4096., -768.), glm::dvec2(4177., -833.), glm::dvec2(7820., 1009.),
                              glm::dvec2(5500., -2780.), glm::dvec2(0., 0.), glm::dvec2(8192., -384.),
                              glm::dvec2(8304., -377.), glm::dvec2(6820., -1740.),
                              glm::dvec2(4096., -4096.), glm::dvec2(4264., -4086.),
                              glm::dvec2(4077., -4504.), glm::dvec2(4103., -4561.),
                              glm::dvec2(4050., -4610.)}) {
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
    boundary();
    lookup();
    spatial();
    std::cout << "Paris navigation: " << places().size() << " targets, " << detail::segmentCount
              << " street segments\n";
} catch (const std::exception &e) {
    std::cerr << "Paris navigation: " << e.what() << '\n';
    return 1;
}
