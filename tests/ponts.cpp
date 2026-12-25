// Sweep the real collision mesh at river level. Height and chainage are
// independent landmarks from the profiles, not samples taken from the mesh.
#include "perth.hpp"
#include "rail.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace ik;
namespace {
int errors = 0, openings = 0, supports = 0;
const Perth &map() {
    return perthMap(true);
}
struct Axis {
    const char *name;
    V start, along, cross;
    double shore;
    Axis(const char *id, double x1, double z1, double x2, double z2, double width)
        : name(id), start(x1, 0., z1), along(glm::normalize(V(x2 - x1, 0., z2 - z1))),
          cross(-along.z, 0., along.x), shore(width * .5 + 2.5) {}
    V at(double s, double y, double z = 0.) const { return start + s * along + y * up + z * cross; }
    void check(bool valid, double s, const char *why) const {
        if (!valid) {
            std::cerr << name << " • " << s << " m • " << why << '\n';
            ++errors;
        }
    }
    void passage(double s, double height = 2.2) const {
        ++openings;
        const V p = at(s, height);
        check(!map().intersects(p - shore * cross, p + shore * cross), s, "Passe obstruée");
        check(map().intersects(p, p + 14. * up), s, "Tablier absent");
    }
    // A transverse probe starts outside the bridge and stops at the centre.
    // It must hit the near face even if the pier is hollow or flared.
    void pier(double s) const {
        ++supports;
        const V p = at(s, 1.35);
        check(map().intersects(p - shore * cross, p), s, "Appui absent");
    }
    // Some outer spans straddle a low quay. Verify both a low flight over
    // water and a higher flight over the towpath. Keep the quay collidable.
    void bank(double water, double quay, double floor) const {
        passage(water);
        passage(quay, floor + 1.15);
        for (double offset : {-shore + 3., 0., shore - 3.}) {
            height(quay, offset, floor - .22, floor + .22);
            check(map().intersects(at(quay, floor + .51, offset), at(quay, floor - .38, offset)), quay,
                  "Quai absent");
        }
    }
    void river(std::initializer_list<double> spans, std::initializer_list<double> columns = {}) const {
        for (double s : spans)
            passage(s);
        for (double s : columns)
            pier(s);
    }
    void height(double s, double offset, double low, double high) const {
        const auto top = map().below(at(s, high + .8, offset), high + 1. - low);
        check(top && top.point.y >= low && top.point.y <= high, s, "Altitude hors profil");
    }
};

void crossings() {
    Axis("Garigliano", -1683, 1872, -1511, 1993, 26).river({33, 105, 169}, {58.7, 151.7});
    Axis("Grenelle", -805, 644, -643, 802, 30).river({58, 163}, {100.3, 120.3});
    Axis("Rouelle", -618, 460, -530, 492, 10).river({48});
    // Change tangent along the bend to start outside each cutwater.
    Axis("Rouelle • petit bras", -509, 498, -438, 504, 10).river({17, 51}, {31, 71});
    Axis("Rouelle • quai", -438, 503.5, -398, 500.5, 10).river({20}, {40});
    Axis debilly("Debilly", 488, -694, 551, -571, 8);
    debilly.river({60.1}, {22.6, 97.6});
    debilly.height(60.1, 4.62, 17.45, 18.3);
    Axis("Invalides", 1507, -810, 1510, -663, 18).river({16, 54, 94, 132}, {34, 74, 114});
    Axis senghor("Senghor", 2586, -593, 2524, -468, 14.6);
    senghor.river({62});
    // Two heights at the same chainage. No ghost slab over the access ramp.
    senghor.height(28, 0, 6.46, 7.12);
    senghor.height(28, 4, 8.31, 9.37);
    senghor.check(!map().intersects(senghor.at(28, 7.4), senghor.at(28, 13)), 28, "Rampe couverte");
    // Both entrances start under the upper deck and join it near the crown.
    // Check both levels around the lips, including the low quay itself.
    for (double station : {18., 104.}) {
        senghor.height(station, -.47, 8.25, 8.6);
        senghor.height(station, -.47, 4.78, 5.34);
    }
    for (double station : {22., 100.})
        senghor.check(!map().intersects(senghor.at(station, 6.4), senghor.at(station, 11.)),
                      station, "Trémie obstruée");
    senghor.height(3, -.47, 1.45, 1.74);
    senghor.height(119, -.47, 1.58, 1.93);
    Axis("Carrousel", 3182, -318, 3126, -171, 33).river({34, 77, 121}, {54.25, 100.75});
    Axis change("Change", 4194, -5, 4153, 97, 30);
    change.bank(26, 19, 2.48);
    change.river({55, 91}, {37, 73});
    Axis dame("Notre-Dame", 4325, 60, 4288, 158, 20);
    dame.bank(16.5, 12.5, 3.05);
    dame.river({52, 89}, {20, 84.7});
    Axis("Arcole", 4475, 136, 4430, 226, 20).river({50});
    Axis("Louis-Philippe", 4757, 327, 4698, 421, 15.2).river({20, 55, 91}, {37.3, 73.6});
    Axis marie("Marie", 4971, 444, 4920, 536, 22.6);
    marie.river({12, 30, 50, 70}, {19.5, 38.7, 60.5, 80.3});
    marie.bank(85.5, 91.8, 2.97);
    Axis("Saint-Louis", 4575, 502, 4640, 482, 16).river({34});
    Axis("Saint-Michel", 4027, 318, 3993, 365, 30).river({9, 29, 49}, {18.9, 39.1});
    Axis("Petit-Pont", 4187, 415, 4175, 445, 20).river({16});
    Axis("Double", 4298, 491, 4281, 525, 20).river({19});
    Axis arche("Archevêché", 4530, 596, 4504, 659, 11);
    arche.river({15, 34}, {24, 44});
    arche.bank(48, 54, 1.9);
    Axis tournelle("Tournelle", 4833, 679, 4770, 785, 23);
    tournelle.river({60}, {19, 101.5});
    tournelle.height(101.5, -17.51, 29.8, 30.75);
    Axis("Sully • rive droite", 5231, 717, 5142, 755, 20).river({14, 48, 82}, {24, 72.7});
    Axis("Sully • rive gauche", 5060, 793, 4922, 857, 20).river({23, 76, 128}, {48.7, 103.1});
    Axis("Austerlitz", 5641, 1314, 5507, 1428, 30).river({17, 52, 88, 123, 158}, {35, 70, 106, 141});
    Axis("Charles-de-Gaulle", 5875, 1567, 5711, 1697, 31.6).river({34, 110, 179}, {69.1, 153.1});
}

// Sample the shipped collision surface, independently of the Python builder.
// The 2 m vertical window on each side excludes arch crowns and the ground.
void survey() {
    std::ifstream input("docs/v76/profils.csv");
    std::string line;
    std::getline(input, line);
    std::vector<double> deviations;
    while (std::getline(input, line)) {
        std::replace(line.begin(), line.end(), ',', ' ');
        std::istringstream row(line);
        std::string name, feature;
        double station, offset, ds, dt, count, level, p95, p985, maximum, x, z, ux, uz;
        if (!(row >> name >> feature >> station >> offset >> ds >> dt >> count >> level >> p95 >>
              p985 >> maximum >> x >> z >> ux >> uz))
            throw std::runtime_error("Profil LiDAR illisible");
        if (feature != "deck")
            continue;
        std::array<double, 35> heights{};
        int n = 0;
        for (int i = -2; i <= 2; ++i)
            for (int j = -3; j <= 3; ++j) {
                V above(x + .5 * (i * ux - j * uz), level + 2., z + .5 * (i * uz + j * ux));
                if (auto h = map().below(above, 4.))
                    heights[n++] = h.point.y;
            }
        std::sort(heights.begin(), heights.end());
        double gap = std::abs(heights[17] - level);
        if (n != 35 || gap > .20) {
            std::cerr << name << " • " << station << " m • " << n << "/35 points, écart " << gap << " m\n";
            ++errors;
        }
        deviations.push_back(gap);
    }
    if (deviations.size() != 69)
        throw std::runtime_error("Relevé de la Seine incomplet");
    std::sort(deviations.begin(), deviations.end());
    std::cout << "69 fenêtres LiDAR • médiane " << deviations[34] << " m, maximum "
              << deviations.back() << " m\n";
}

void metro() {
    Axis bridge("Viaduc M5", 5759.6, 1478.8, 5654.57, 1571.37, 8.5);
    bridge.river({35, 70, 105});
    std::vector<V> lines;
    for (const auto &s : rail::services()) {
        if (!s.viaduct)
            continue;
        const double mid = .5 * (s.viaduct->length[11] + s.viaduct->length[12]);
        const V p = s.point(mid);
        lines.push_back(p);
        bridge.check(p.y > 12.1 && p.y < 12.3, 70, "Hauteur de rail");
        bridge.check(map().intersects(p + up, p - up), 70, "Métro hors tablier");
        bridge.check(!map().intersects(p + .44 * up, p + 3.65 * up), 70, "Obstacle sur voie");
    }
    bridge.check(lines.size() == 2 && abs(glm::length(lines[0] - lines[1]) - 4.52) < .05, 70, "Voies M5");
}
} // namespace

int main() {
    crossings();
    metro();
    survey();
    std::cout << openings << " passages, " << supports << " appuis, " << errors << " erreurs\n";
    return errors ? 1 : 0;
}
