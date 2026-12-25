#include "gpu/profile_route.hpp"
#include "paris_horizon.hpp"
#include "airlight.hpp"
#include <iostream>
#include <map>
#include <set>
using namespace ik;
using namespace ik::gpu::profiles;
static void check(bool ok, const char *msg) {
    if (!ok)
        throw std::runtime_error(msg);
}
struct Coverage {
    std::string name;
    double x, z, radius;
    unsigned lots = 0, special = 0, resident = 0;
    double gap = 1.e6;
    float summit = 0.f;
};

// Evaluate the actual skyline triangles and the same transition as city.vert.
// Neither the terrain nor a second copy of a tall building may cover the
// upper silhouette of the Eiffel or Montparnasse tower from the parvis.
static void sightLines(const panorama::Mesh &m) {
    const F eye(position(Section::Butte, 0.));
    const float end = 1980.f + std::abs(eye.y);
    std::vector<F> points;
    points.reserve(m.vertices.size());
    for (const auto &v : m.vertices) {
        float reveal = glm::smoothstep(end - 340.f, end, glm::distance(eye, v.p));
        points.emplace_back(v.p - F(up) * ((1.f - reveal) * v.params));
    }
    for (auto id : {27, 32}) {
        const auto &s = perthMap(true).cells.at(id);
        const auto &vertices = perthMap(true).vertices;
        auto first = vertices.begin() + s.proxy;
        auto peak = std::max_element(first, first + s.levels[0],
                                     [](const auto &a, const auto &b) { return a.p.y < b.p.y; });
        const V ray = V(peak->p - eye);
        check(ray.y > 100., "Sommet du modèle lointain absent");
        for (size_t j = 0; j < m.indices.size(); j += 3) {
            const auto &a = points[m.indices[j]], &b = points[m.indices[j + 1]],
                       &c = points[m.indices[j + 2]];
            if (std::max({a.y, b.y, c.y}) < eye.y)
                continue;
            const V u(b - a), v(c - a), o(eye - a), p = glm::cross(ray, v);
            const double det = glm::dot(u, p);
            if (std::abs(det) < 1.e-8)
                continue;
            double x = glm::dot(o, p) / det;
            if (x < 0. || x > 1.)
                continue;
            const V q = glm::cross(o, u);
            double y = glm::dot(ray, q) / det, t = glm::dot(v, q) / det;
            check(y < 0. || x + y > 1. || t <= 0. || t >= 1., "Vue du Sacré-Cœur obstruée");
        }
    }
}

// Count actual vertices in the named discs. The terrain is checked
// separately: a bridge, open basin or a plaza need not have a roof.
static void inventory(std::vector<Coverage> &places, const panorama::Mesh &m, size_t nv, size_t ni,
                      const std::filesystem::path &directory) {
    std::map<std::pair<int, int>, std::vector<Coverage *>> bins;
    auto bin = [](double x) { return int(std::floor(x / 128.)); };
    for (auto &s : places) {
        double d = s.radius + 95.;
        for (int x = bin(s.x - d); x <= bin(s.x + d); ++x)
            for (int z = bin(s.z - d); z <= bin(s.z + d); ++z)
                bins[{x, z}].push_back(&s);
    }
    auto sample = [&](const QuayVertex &v, bool resident, bool special) {
        auto it = bins.find({bin(v.p.x), bin(v.p.z)});
        if (it == bins.end())
            return;
        for (auto *s : it->second) {
            double gap = std::sqrt(sq(v.p.x - s->x) + sq(v.p.z - s->z)) - s->radius;
            if (!resident)
                s->gap = std::min(s->gap, gap);
            if (gap > 0.)
                continue;
            if (resident)
                ++s->resident;
            else if (special) {
                ++s->special;
                s->summit = std::max(s->summit, v.p.y);
            } else
                ++s->lots;
        }
    };
    auto &map = perthMap(true);
    for (const auto &s : map.cells)
        if (parisSectorReach(s.hi.y, false) > 5000.f)
            for (unsigned j = 0; j < s.levels[0]; ++j)
                sample(map.vertices.at(s.proxy + j), true, false);
    size_t landmark = 0, tiles = 0, zinc = 0, warm = 0, pitch = 0;
    for (size_t i = nv; i < m.vertices.size(); ++i) {
        const auto &v = m.vertices[i];
        const float tone = glm::unpackHalf1x16(v.uv[0]), hue = glm::unpackHalf1x16(v.uv[1]);
        if (tone < 0.f) {
            check(tone == -1.f && hue == 0.f && v.p.y < v.params, "Silhouette ou occultation invalide");
            ++landmark;
        } else {
            check(tone > .15f && tone < .85f && std::abs(hue) < .38f, "Teinte de toiture invalide");
            ++tiles;
            zinc += hue < -.05f;
            warm += hue > .05f;
        }
        sample(v, false, tone < 0.f);
    }
    for (size_t j = ni; j < m.indices.size(); j += 3) {
        const auto &a = m.vertices.at(m.indices[j]), &b = m.vertices.at(m.indices[j + 1]),
                   &c = m.vertices.at(m.indices[j + 2]);
        const auto n = glm::cross(b.p - a.p, c.p - a.p);
        const float area = glm::length(n);
        check(area > 1.e-6f, "Triangle de fond dégénéré");
        check(a.uv[0] == b.uv[0] && b.uv[0] == c.uv[0] && a.uv[1] == b.uv[1] && b.uv[1] == c.uv[1],
              "Une face mélange plusieurs types de toits");
        pitch += glm::unpackHalf1x16(a.uv[0]) > 0.f && n.y > .22f * area && n.y < .98f * area;
    }
    check(landmark > 50000 && tiles > 600000 && zinc > 10000 && warm > 10000 && pitch > 30000,
          "Toits, reliefs ou teintes de quartier absents");
    std::ofstream out(directory / "couverture.csv");
    out << "id;terrain_fin;sommets_ilots;sommets_edifices;sommets_residents_lointains;ilots_45m;ilots_95m\n";
    unsigned direct = 0, near = 0, wide = 0, above = 0;
    for (const auto &s : places) {
        out << s.name << ";1;" << s.lots << ';' << s.special << ';' << s.resident << ';' << (s.gap <= 45.)
            << ';' << (s.gap <= 95.) << '\n';
        direct += s.lots || s.special;
        near += s.gap <= 45.;
        wide += s.gap <= 95.;
        above += s.lots || s.special || s.resident;
        if (s.name == "eustache" || s.name == "chapelle" || s.name == "sulpice")
            check(s.summit > 65.f && s.special > 300, "Clocher ou flèche absent");
        if (s.name == "tertre")
            check(s.summit > 112.f && s.special > 150, "Toitures du Tertre absentes");
        if (s.name == "sacre")
            check(s.resident > 1000, "Sacré-Cœur absent du lointain");
        if (s.name == "funiculaire-de-montmartre" || s.name == "square-louise-michel")
            check(s.special > 80, "Gares ou escalier de Montmartre absents du panorama");
        if (s.name == "eglise-saint-pierre-de-montmartre")
            check(s.special > 200 && s.summit > 130.f, "Clocher de Saint-Pierre aplati");
        if (s.name == "musee-de-montmartre")
            check(s.special > 54 && s.summit > 104.f, "Maison du Bel Air absente du panorama");
        if (s.name == "basilique-sainte-clotilde" || s.name == "eglise-saint-pierre-de-chaillot")
            check(s.summit > 71.f, "Clocher écrasé dans le panorama");
        if (s.name == "statue-de-la-liberte")
            check(s.special > 10 && s.summit > 22.f && s.summit < 23.f, "Pointe de l’île aux Cygnes");
        if (s.name == "grande-mosquee-de-paris")
            check(s.summit > 51.f, "Minaret absent du quartier");
    }
    check(out.good() && direct >= 140 && near >= 170 && wide >= 190, "Couverture des îlots");
    std::cout << direct << " lieux dans les îlots, " << near << " à 45 m, " << wide << " à 95 m, " << above
              << " dans les îlots ou les monuments résidents, " << pitch << " pans inclinés\n";
}

static void compatibility(const std::filesystem::path &directory) {
    const auto path = directory / "test-blocks.ikv";
    const panorama::Point vertices[]{
        {0, 0, 50, {152, 128, 84}, 9}, {4, 0, 50, {152, 128, 84}, 9}, {0, 4, 60, {152, 128, 84}, 9}};
    const uint32_t header[]{1, 3, 3};
    const uint16_t ids[]{0, 2, 1};
    auto write = [&](const char *id, const uint8_t *tones) {
        auto f = std::ofstream(path, std::ios::binary);
        f.write(id, 4);
        f.write(reinterpret_cast<const char *>(header), sizeof header);
        f.write(reinterpret_cast<const char *>(vertices), sizeof vertices);
        if (tones)
            f.write(reinterpret_cast<const char *>(tones), 6);
        f.write(reinterpret_cast<const char *>(ids), sizeof ids);
    };
    write("IKB1", nullptr);
    panorama::Mesh old;
    panorama::append(old, path, true);
    check(old.vertices.size() == 3 && old.vertices[0].uv[0] == 0 && old.vertices[0].uv[1] == 0,
          "Rétrolecture IKB1");
    const uint8_t invalid[]{10, 48, 10, 48, 10, 48};
    for (const uint8_t *tones : {invalid, static_cast<const uint8_t *>(nullptr)}) {
        write("IKB2", tones);
        bool rejected = false;
        try {
            panorama::Mesh bad;
            panorama::append(bad, path, true);
        } catch (const std::runtime_error &) {
            rejected = true;
        }
        check(rejected, "Teinte IKB2 manquante ou invalide acceptée");
    }
}
int main(int argc, char **argv) try {
    for (auto s : {Section::Seine, Section::Quay, Section::Chalet, Section::Butte}) {
        auto prev = position(s, 0.);
        for (int i = 0; i <= 180; ++i) {
            double t = i / 60.;
            auto a = at(s, t, true);
            if (s == Section::Chalet)
                check(!cabinContact(a.p) && a.p.y > 2. && glm::length(a.p - finish) > 5., "Ponton");
            else if (perthMap(s != Section::Quay).intersects(prev, a.p)) {
                std::cerr << name(s) << " t=" << t << " p=" << a.p.x << "," << a.p.y << "," << a.p.z << '\n';
                throw std::runtime_error("Obstacle sur le parcours");
            }
            check(std::abs(glm::length(a.q) - 1.) < 1.e-6, "Orientation");
            if (i == 90)
                check((a.q * up).y < -.9, "Vol inversé");
            prev = a.p;
        }
    }
    auto &map = perthMap(true);
    for (auto id : {27, 32}) {
        const auto &s = map.cells.at(id);
        check(s.levels[0] && s.levels[1] && s.hi.y > 200, "Tour incomplète");
        double d = glm::length(V(.5f * (s.lo + s.hi)) - position(Section::Butte, 0));
        check(d > 4500. && d < 5185. && parisSectorReach(s.hi.y, false) > d &&
                  parisSectorReach(s.hi.y, true) > d,
              "Silhouette hors portée");
        double luma[2]{};
        for (int l = 0; l <= 1; ++l) {
            int n = 0;
            for (auto &v : std::span(map.vertices.data() + (l ? s.first : s.proxy), s.levels[l]))
                if (v.id == (id == 27 ? 17 : 19)) {
                    luma[l] += (v.rgb[0] + 2 * v.rgb[1] + v.rgb[2]) * .25;
                    ++n;
                }
            check(n > 100, "Matériau absent");
            luma[l] /= n;
        }
        check(luma[0] < 100. && std::abs(luma[0] - luma[1]) < 5., "Blanchiment des matériaux distants");
        std::cout << "Tour " << id << " : " << d << " m, luma " << luma[0] << " / " << luma[1] << '\n';
    }
    auto m = panorama::load(resource("assets/paris/horizon.ikv"));
    check(!m.tiles.empty() && m.vertices.size() < 250000 && m.indices.size() < 1200000, "Budget du panorama");
    std::set<std::pair<int, int>> detailed;
    for (auto &v : m.vertices) {
        check(v.id == panorama::material && v.p.y > -30 && v.p.y < 150 && v.params == 5,
              "Couche incohérente");
        if (glm::length(glm::vec2(v.p.x - 2338, v.p.z - 1657)) < 100)
            check(v.p.y < 40, "La tour Montparnasse ne doit pas relever le sol");
        int x = int(v.p.x), z = int(v.p.z);
        if (x % 32 || z % 32)
            detailed.emplace(x, z);
    }
    for (auto &t : m.tiles) {
        check(t.count && t.first + t.count <= m.indices.size() && t.count % 3 == 0, "Plage hors tuile");
        check(!t.inRange(.5f * (t.lo + t.hi), 600), "Fond trop proche");
        check(!t.inRange(.5f * (t.lo + t.hi) + F(6200, 0, 0), 600), "Fond au-delà du plan lointain");
    }
    std::ifstream in("tools/paris-200.csv");
    std::string line;
    std::getline(in, line);
    std::set<std::string> seen;
    std::vector<Coverage> places;
    while (std::getline(in, line)) {
        std::istringstream s(line);
        std::string k;
        double x, z, r;
        char c;
        std::getline(s, k, ';');
        s >> x >> c >> z >> c >> r >> c;
        check(s && r >= 30 && !k.empty() && seen.insert(k).second, "Registre parisien");
        bool fine = false;
        for (int j = -12; j <= 12; j++)
            for (int i = -12; i <= 12; i++)
                if (sq(round(x / 8) * 8 + i * 8 - x) + sq(round(z / 8) * 8 + j * 8 - z) <= sq(r + 8.) &&
                    detailed.contains({int(round(x / 8) + i) * 8, int(round(z / 8) + j) * 8}))
                    fine = true;
        if (!fine)
            std::cerr << "Pas de terrain autour de " << k << '\n';
        check(fine, "Zone sans maillage fin");
        places.push_back({k, x, z, r});
    }
    check(seen.size() == 200, "200 lieux distincts requis");
    const auto nv = m.vertices.size(), ni = m.indices.size();
    panorama::append(m, resource("assets/paris/ilots.ikv"), true);
    check(m.vertices.size() > nv + 500000 && m.vertices.size() < nv + 900000 && m.indices.size() > ni &&
              m.indices.size() < ni + 3800000,
          "Îlots manquants ou trop lourds");
    for (size_t i = ni; i < m.indices.size(); ++i)
        check(m.indices[i] >= nv && m.vertices.at(m.indices[i]).id == panorama::blockMaterial,
              "Mélange du sol et des bâtiments");
    check(argc == 2, "Répertoire de test");
    std::filesystem::path dir(argv[1]);
    std::filesystem::create_directories(dir);
    inventory(places, m, nv, ni, dir);
    sightLines(m);
    compatibility(dir);
    auto bad = dir / "partial.ikv";
    std::ofstream(bad, std::ios::binary).write("IKV1\1\0\0\0\0", 9);
    bool rejected = false;
    try {
        (void)panorama::load(bad);
    } catch (const std::runtime_error &) {
        rejected = true;
    }
    check(rejected, "Archive tronquée acceptée");
    std::cout << m.tiles.size() << " tuiles, " << m.vertices.size() << " sommets, " << m.indices.size() / 3
              << " triangles, " << seen.size() << " zones protégées\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
