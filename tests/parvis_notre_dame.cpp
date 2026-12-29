// CPU only. Compare the original paving and the installed map at the same
// world locations. Keep the older Petit-Pont repair on both sides of the test.
#include "perth.hpp"
#include "street_motion.hpp"
#include <iomanip>
#include <iostream>
#include <set>

using namespace ik;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

using Seam = std::set<std::pair<float, float>>;
Seam original(const Metro &metro, unsigned id, CollisionMesh &before) {
    const auto &b = metro.blocks.at(id);
    std::string path = "assets/paris/metro.iks";
    if (b.overlayArea)
        path = "assets/paris/ruesfin.ikh";
    else if (b.part)
        path += "." + std::to_string(b.part);
    std::ifstream input(path, std::ios::binary);
    std::vector<Bytef> data(b.bytes);
    input.seekg(b.offset);
    require(bool(input.read(reinterpret_cast<char *>(data.data()), b.bytes)), "Lecture du bloc source");
    std::vector<QuayVertex> v(b.count * 3);
    auto *raw = reinterpret_cast<Bytef *>(v.data());
    uLongf bytes = v.size() * sizeof(QuayVertex);
    require(uncompress(raw, &bytes, data.data(), data.size()) == Z_OK && bytes == v.size() * sizeof(QuayVertex),
            "Décompression du bloc source");
    require(crc32(0, raw, bytes) == (id == 2225 ? 0x5966fc84u : 0x0113596du), "Relevé de référence modifié");
    if (id == 2289)
        require(quai_petit_pont::fit(id, v), "Petit-Pont absent du relevé de référence");
    before.vertices.insert(before.vertices.end(), v.begin(), v.end());

    const auto after = metro.load(id);
    require(after.size() == v.size(), "Nombre de sommets incorrect");
    Seam seam;
    size_t changed = 0;
    for (size_t i = 0; i < v.size(); ++i) {
        auto &a = v[i];
        const auto &z = after[i];
        if (!memcmp(&a, &z, sizeof(a)))
            continue;
        ++changed;
        if (z.p.z == 384.f)
            seam.emplace(z.p.x, z.p.y);
        const double dx = a.p.x - 4340.3076, dz = a.p.z - 433.8851;
        const double x = dz * .8905166 - dx * .45495075, d = -dx * .8905166 - dz * .45495075;
        require(a.id == 5 && x > -24. && x < 32. && d >= 0. && d < 96., "Modification hors parvis");
        a.p.y = z.p.y;
        memcpy(a.n, z.n, sizeof(a.n));
        require(!memcmp(&a, &z, sizeof(a)), "Déplacement horizontal ou matériau modifié");
    }
    require(changed > 0, "Bloc inchangé");
    return seam;
}

struct Sample {
    double x, longitudinal, y;
};
double rms(const std::vector<Sample> &s) {
    // Centred rectangular grid: 1, x, longitudinal are mutually orthogonal.
    double mean = 0, xx = 0, xy = 0, dd = 0, dy = 0;
    for (const auto &[x, d, y] : s) {
        mean += y;
        xx += x * x;
        xy += x * y;
        dd += d * d;
        dy += d * y;
    }
    double sum = 0;
    for (const auto &[x, d, y] : s) {
        const double e = y - mean / s.size() - x * xy / xx - d * dy / dd;
        sum += e * e;
    }
    return 1000. * std::sqrt(sum / s.size());
}

void grid(const Perth &city, const CollisionMesh &reference, int width, int first, int last, double limit) {
    const V centre{4399.97229883, 0, 464.36677985}, axis{-.45495074, 0, .89051660}, front{-.89051660, 0, -.45495074};
    std::vector<Sample> before, after;
    for (double d = first; d <= last; d += .5)
        for (double x = -width; x <= width; x += .5) {
            const V p = centre + x * axis + (67. + d) * front + 10.6 * up;
            Surface a;
            double bottom = p.y - 5.;
            reference.lower(p, bottom, a);
            const auto b = city.below(p, 5.);
            require(a.supports() && b.supports(), "Appui manquant sur le parvis");
            const double t = d - .5 * (first + last);
            before.push_back({x, t, a.point.y});
            after.push_back({x, t, b.point.y});
        }
    const double a = rms(before), b = rms(after);
    std::cout << after.size() << " points, RMS avant " << a << " mm, après " << b << " mm\n";
    require(b < limit && b < .25 * a, "Planéité insuffisante");
}

void paths(const Perth &city) {
    int seen = 0;
    for (const auto &c : paris_walk::courses) {
        if (c.first != 114 && c.first != 126)
            continue;
        ++seen;
        size_t probes = 0;
        double worst = 0;
        for (float d = 0; d < 2 * (c.length + pi * c.radius); d += .05f) {
            const V p(paris_walk::locate(c, d).point);
            const auto s = city.below(p + up * .20, .44);
            require(s.supports(), "Appui manquant sous un parcours piéton");
            worst = std::max(worst, std::abs(s.point.y - p.y));
            if (++probes % 15 == 0)
                require(city.clearToLand(s, glm::normalize(s.tilt()), .154), "Atterrissage bloqué");
        }
        std::cout << c.first << ", " << probes << " points, " << probes / 15 << " poses, écart maximal "
                  << 1000. * worst << " mm\n";
        require(probes > 2400 && worst < .010, "Parcours piéton décalé");
    }
    require(seen == 2, "Parcours du parvis manquant");
}
} // namespace

int main() try {
    std::cout << std::fixed << std::setprecision(3);
    const Perth city("assets/paris/seine.ikp", 1);
    CollisionMesh reference;
    const auto north = original(city.metro, 2225, reference);
    const auto south = original(city.metro, 2289, reference);
    require(north.size() == 9 && north == south, "Raccord de terrain discontinu");
    reference.buildIndex();
    grid(city, reference, 14, 6, 25, 4.);
    grid(city, reference, 18, 1, 25, 12.);
    grid(city, reference, 18, 1, 60, 16.);
    paths(city);
    return 0;
} catch (const std::exception &error) {
    std::cerr << "Parvis de Notre-Dame. " << error.what() << '\n';
    return 1;
}
