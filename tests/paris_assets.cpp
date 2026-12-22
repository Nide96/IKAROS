#include "sim.hpp"
#include "perth_materials.hpp"
using namespace ik;

static void verify(bool test, const char *why) {
    if (!test)
        throw std::runtime_error(why);
}

int main() {
    // Decode the entire map, including remote sectors, without relying on GL
    // or on the subset of city blocks visible during the scripted lap.
    Metro metro("assets/paris/metro.iks");
    verify(metro.paris && metro.lampPositions.size() > 25000, "Éclairage parisien absent");
    MonumentAtlas atlas;
    for (unsigned site = 0; site < atlas.layers; ++site) {
        bool excluded = site == 17 || site == 27 || site == 28;
        unsigned active = 0, contrast = 0;
        for (unsigned k = 0; k < atlas.side * atlas.side; ++k) {
            const auto *c = &atlas.rgba[4 * (site * atlas.side * atlas.side + k)];
            active += c[3] > 12;
            contrast += c[0] > 130 || c[0] < 126;
            if (!c[3])
                verify(c[0] == 128 && c[1] == 128 && c[2] == 128, "Bord de projection coloré");
        }
        verify(excluded ? (!active && !contrast) : (active > 200 && contrast > 10),
               "Masque de photographie aérienne inattendu");
    }
    FacadeArchive elevations;
    std::vector<unsigned> seen(elevations.count);
    size_t awnings = 0, gables = 0, brick = 0, shops = 0;
    for (unsigned i = 0; i < elevations.count; i++) {
        auto rgb = elevations.read();
        auto [lo, hi] = std::minmax_element(rgb, rgb + 3 * elevations.side * elevations.side);
        verify(*hi - *lo > 24, "Façade vide");
    }
    verify(elevations.count >= 60 && elevations.file.peek() == EOF, "Archive IKF incomplète");
    size_t trees = 0, rails = 0, bulbs = 0;
    std::array<size_t, 5> spray{};
    std::array<size_t, 10> highRise{};
    size_t planted = 0, deck = 0;
    std::vector<std::array<float, 6>> seams;
    size_t surveyed = 0, pitched = 0;
    size_t pools = 0, lawns = 0;
    std::array<size_t, 3> relief{};
    std::array<size_t, 12> carvings{};
    size_t railing = 0, sculpted = 0, ledges = 0, pediment = 0;
    for (unsigned i = 0; i < metro.blocks.size(); ++i) {
        auto &b = metro.blocks[i];
        if (b.layer == 3)
            trees += b.count;
        auto vertices = metro.load(i);
        verify(!vertices.empty() && vertices.size() % 3 == 0, "Bloc invalide");
        if (b.detail) {
            verify(b.layer == 2 && b.count <= 7000 && b.count * 3 == vertices.size(),
                   "Taille du relief architectural");
            verify(b.detail == 58 || b.detail == 132 || b.detail == 232, "Portée du relief");
            relief[b.detail == 58 ? 0 : b.detail == 132 ? 1 : 2] += b.count;
            for (size_t j = 0; j < vertices.size(); j += 3) {
                auto v = &vertices[j];
                F normal(v->n[0], v->n[1], v->n[2]);
                F area = glm::cross(v[1].p - v->p, v[2].p - v->p);
                verify(glm::length(area) > 1.e-7f && glm::length(normal) > 125.f,
                       "Triangle de relief dégénéré");
                if (b.detail == 232) {
                    if (v->id == 33) {
                        verify(v->params < carvings.size(), "Couche de sculpture");
                        ++carvings[v->params];
                        for (int k = 0; k < 3; ++k)
                            verify(v[k].id == 33 && v[k].params == v->params && v[k].uv[0] <= 0x3c00 &&
                                       v[k].uv[1] <= 0x3c00,
                                   "Projection de sculpture hors limites");
                        sculpted += abs(v->p.x - 392.f) < 25.f && abs(v->p.z + 1881.f) < 26.f;
                    } else if (v->id == 21 && !v->params) {
                        ledges += abs(v->p.x - 392.f) < 25.f && abs(v->p.z + 1881.f) < 27.f &&
                                  v->p.y > 65.f && v->p.y < 71.f;
                    } else {
                        verify(v->id == 21 && v->params == 250, "Matériau du fronton");
                        pediment += abs(v->p.x - 2525.f) < 15.f && abs(v->p.z + 1400.f) < 15.f;
                    }
                }
                railing += v->id == 32;
            }
        }
        // Each dry edge on an interior 128 m boundary must have an exact
        // counterpart. Matching heights alone would miss T junctions.
        if (b.layer == 0) {
            for (size_t t = 0; t < vertices.size(); t += 3)
                for (int j = 0; j < 3; ++j) {
                    auto a = vertices[t + j].p, c = vertices[t + (j + 1) % 3].p;
                    if (a.y <= 0 || c.y <= 0)
                        continue;
                    bool x = a.x == c.x && a.x > -2048 && a.x < 6144 && fmod(a.x, 128.) == 0.;
                    bool z = a.z == c.z && abs(a.z) < 4096 && fmod(a.z, 128.) == 0.;
                    if (!x && !z)
                        continue;
                    if (a.x > c.x || (a.x == c.x && a.z > c.z))
                        std::swap(a, c);
                    seams.push_back({a.x, a.y, a.z, c.x, c.y, c.z});
                }
        }
        for (auto &v : vertices) {
            verify(b.overlaps({v.p, v.p}), "Géométrie hors des limites du bloc");
            auto blended = [](uint8_t id) { return id == 24 || id == 30; };
            verify(blended(v.id) == blended(vertices.front().id), "Bloc transparent mélangé au décor opaque");
            if (v.id == 30) {
                verify(v.params > 0 && v.params < spray.size(), "Type de jet inconnu");
                ++spray[v.params];
            }
            pools += v.id == 29;
            lawns += v.id == 31;
            if (v.id == 3) {
                verify(v.params < highRise.size(), "Matériau miroir générique sur une tour");
                ++highRise[v.params];
                if (v.params == 3)
                    verify(abs(v.p.x + 463.) < 26. && abs(v.p.z - 793.) < 25.,
                           "Panneaux du Novotel hors emprise");
            }
            planted += v.id == 10 && v.params == 5;
            deck += v.id == 10 && v.params == 6;
            if (v.id == 10 && (v.params & 128)) {
                ++surveyed;
                pitched += v.n[1] < 125;
                verify(v.p.x > 2224 && v.p.x < 4511 && v.p.z > -1801 && v.p.z < 66 && v.p.y > 0 &&
                           v.p.y < 130 && v.n[1] >= 0,
                       "Toiture LiDAR hors emprise ou retournée");
                verify((v.uv[0] & 0x7c00) != 0x7c00 && (v.uv[1] & 0x7c00) != 0x7c00,
                       "Coordonnées de zinguerie invalides");
            }
            if (v.id == 26) {
                verify(v.params < seen.size(), "Façade sans photographie");
                ++seen[v.params];
            }
            if (v.id == 15) {
                shops += bool(v.params & 16);
                brick += (v.params & 15) == 3;
            }
            gables += v.id == 27;
            awnings += v.id == 28;
            rails += v.id == 24;
            bulbs += v.id == 7;
        }
    }
    verify(relief[0] && relief[1] && relief[2], "Couche d’architecture absente");
    for (auto count : carvings)
        verify(count > 1000, "Décor manquant sur une face de l’Arc");
    verify(railing && sculpted && ledges && pediment && sculpted + ledges + pediment == relief[2],
           "Ferronneries, Renommées ou fronton manquants");
    std::sort(seams.begin(), seams.end());
    verify(!seams.empty() && seams.size() % 2 == 0, "Raccords de terrain incomplets");
    for (size_t i = 0; i < seams.size(); i += 2)
        verify(seams[i] == seams[i + 1], "Fissure entre deux dalles de terrain");
    std::cout << seams.size() / 2 << " arêtes partagées du terrain vérifiées\n";
    verify(surveyed > 300000 && pitched > surveyed / 3, "Pans de toiture LiDAR absents ou aplatis");
    std::cout << surveyed / 3 << " triangles de toiture LiDAR\n";
    verify(std::all_of(highRise.begin(), highRise.end(), [](auto n) { return n >= 6; }) && planted && deck,
           "Façades, dalles ou toits de Beaugrenelle manquants");
    verify(std::all_of(seen.begin(), seen.end(), [](auto n) { return n == 6; }),
           "Chaque projection doit couvrir un seul pan");
    verify(gables > 0 && brick > 0 && shops > 30000 && awnings > 50000, "Détails de façade absents");
    std::cout << elevations.count << " projections, " << awnings / 12 << " stores, " << gables / 6
              << " pans aveugles\n";
    verify(trees > 100000 && rails > 0, "Détail des rues absent");
    verify(pools && lawns && std::all_of(spray.begin() + 1, spray.end(), [](auto n) { return n > 0; }),
           "Les éléments de la fontaine sont incomplets");
    verify(bulbs == 36 * metro.lampPositions.size(), "Décalage entre lampes et sources lumineuses");
    for (auto p : metro.lampPositions)
        verify(abs(p.x - parisCenter.x) < 4096 && abs(p.z) < 4096 && p.y > 1 && p.y < 155,
               "Position de lampadaire hors carte");
    StreetMap streets;
    AerialMap air;
    streets.open("assets/paris/streets.iks");
    air.open("assets/paris/ortho.ikt");
    size_t roads = 0;
    for (int j = 0; j < air.pitch; ++j)
        for (int i = 0; i < air.pitch; ++i) {
            auto pixels = air.read(i, j);
            auto [lo, hi] = std::minmax_element(pixels, pixels + air.bytes);
            verify(*hi - *lo > 24, "Orthophoto vide");
            auto mask = streets.read(i, j);
            for (int k = 0; k < streets.bytes; k += 4)
                roads += mask[k] > 64;
        }
    verify(roads > 3000000, "Voirie parisienne incomplète");
    std::cout << metro.blocks.size() << " blocs, " << trees << " arbres, " << rails / 6 << " balcons, "
              << bulbs / 36 << " candélabres, " << roads << " points de chaussée, " << air.count
              << " orthophotos\n";
}
