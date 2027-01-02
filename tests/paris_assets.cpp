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
    // At Arletty two streetlights now use the bridge's own four-sided
    // lanterns (warm glass, material 14) instead of generic closed bulbs.
    const std::array<F, 2> arletty = {F(5430.5342f, 15.9092f, -1768.3025f),
                                      F(5449.1890f, 15.9092f, -1777.7551f)};
    // A conical lantern and two bowls in the 14th also replace stock bulbs.
    const std::array<F, 3> custom = {F(2267.0188f, 40.9975f, 2519.0743f),
                                     F(2028.56f, 41.8505f, 2252.58f),
                                     F(2024.26f, 41.8505f, 2248.90f)};
    std::array<size_t, 3> shades{};
    std::array<size_t, 2> glass{};
    std::array<size_t, 5> spray{};
    std::array<size_t, 10> highRise{};
    size_t planted = 0, deck = 0;
    std::vector<std::array<float, 6>> seams;
    size_t surveyed = 0, pitched = 0, rooflights = 0, rivoli = 0;
    // Sixteen 2 km cells across the original square and both new eastern strips.
    std::array<size_t, 18> roofs{}, slopes{};
    size_t pools = 0, lawns = 0;
    std::array<size_t, 4> relief{};
    std::array<std::map<unsigned, size_t>, 6> eighteenth{{
        {{58,0}, {132,0}}, {{48,0}, {58,0}, {67,0}, {132,0}},
        {{52,0}, {57,0}, {95,0}, {133,0}, {164,0}, {189,0}}, {{52,0}, {65,0}, {95,0}, {115,0}, {164,0}}, {{132,0}}, {{132,0}},
    }};
    // The five XII overlays have separate, metric draw distances. Check
    // both directions: reject unexpected distances and missing levels.
    std::array<std::map<unsigned, size_t>, 4> twentieth{{
        {{58,0}, {132,0}}, {{132,0}}, {{41,0}, {49,0}, {53,0}, {82,0}, {132,0}},
        {{52,0}, {57,0}, {95,0}, {133,0}, {164,0}, {189,0}},
    }};
    std::array<std::map<unsigned, size_t>, 5> twelfth{{
        {{58, 0}, {118, 0}, {132, 0}, {195, 0}},             // Lyon
        {{73, 0}, {82, 0}, {143, 0}},                         // Bercy
        {{39, 0}, {48, 0}, {58, 0}, {88, 0}, {96, 0}, {132, 0}}, // Aligre
        {{52, 0}, {95, 0}, {164, 0}},                        // Daumesnil
        {{57, 0}, {133, 0}, {189, 0}},                       // Reuilly
    }};
    // Aiguilles has separate LOD bands for ties, buffers, rails and wires.
    std::map<unsigned, size_t> aiguilles{{95, 0}, {100, 0}, {120, 0}, {138, 0}, {140, 0}};
    const auto passageArea = metro.blocks.at(54334).overlayArea;
    verify(passageArea && passageArea != metro.blocks.at(4107).overlayArea, "Traversées du sixième absentes");
    std::array<size_t, 3> passages{};
    size_t cardinet = 0;
    // The first legacy crossing is replaced in place by ponts.ikh.
    const auto bridgeArea = metro.blocks.at(4107).overlayArea;
    verify(bridgeArea != 0, "Secteur des ponts absent");
    // paris_quais.bed baked 8 window posts on each side of each coach,
    // two triangles per post. Only these five CLOSE blocks lose that
    // geometry when the 14 static trains are replaced by instances.
    std::map<unsigned, unsigned> oldCoaches{
        {49931, 15}, {49943, 20}, {49951, 14}, {49956, 10}, {49981, 10}};
    std::array<size_t, 12> carvings{};
    size_t railing = 0, sculpted = 0, ledges = 0, pediment = 0;
    for (unsigned i = 0; i < metro.blocks.size(); ++i) {
        auto &b = metro.blocks[i];
        if (b.layer == 3)
            trees += b.count;
        auto vertices = metro.load(i);
        verify(!vertices.empty() && vertices.size() % 3 == 0, "Bloc invalide");
        if (b.detail) {
            unsigned retired = 0;
            if (auto coach = oldCoaches.find(i); coach != oldCoaches.end()) {
                verify(b.detail == 132, "Portée des anciens trains");
                retired = 8 * 2 * 2 * coach->second;
                oldCoaches.erase(coach);
            }
            verify(b.layer == 2 && b.count <= 7000 && b.count * 3 == vertices.size() + 3 * retired,
                   "Taille du relief architectural");
            const bool bridge = b.detail == 90 && b.overlayArea == bridgeArea;
            if (b.overlayArea == passageArea && i >= 54334 && i <= 54356) {
                verify(b.detail == 68 || b.detail == 95 || b.detail == 122, "Portée des traversées");
                passages[b.detail == 68 ? 0 : b.detail == 95 ? 1 : 2] += vertices.size() / 3;
            } else if (b.overlayArea == 142) { // Spectacles
                verify(b.detail == 58 || b.detail == 132 || b.detail == 180, "Portée des salles");
            } else if (b.overlayArea == 143) { // Oberkampf
                verify(b.detail == 52 || b.detail == 95 || b.detail == 164, "Portée des commerces");
            } else if (b.overlayArea == 144) { // Voltaire
                verify(b.detail == 57 || b.detail == 133 || b.detail == 189, "Portée des étages");
            } else if (b.overlayArea == 160) {
                verify(aiguilles.contains(b.detail), "Portée du relief des voies ferrées");
                aiguilles.at(b.detail) += vertices.size() / 3;
            } else if (b.overlayArea >= 154 && b.overlayArea <= 159) {
                auto &distances = eighteenth.at(b.overlayArea - 154);
                verify(distances.contains(b.detail), "Portée du relief dans le dix-huitième");
                distances.at(b.detail) += vertices.size() / 3;
            } else if (b.overlayArea >= 150 && b.overlayArea <= 153) {
                auto &distances = twentieth.at(b.overlayArea - 150);
                verify(distances.contains(b.detail), "Portée du relief dans le vingtième");
                distances.at(b.detail) += vertices.size() / 3;
            } else if (b.overlayArea >= 145 && b.overlayArea <= 149) {
                auto &distances = twelfth.at(b.overlayArea - 145);
                verify(distances.contains(b.detail), "Portée du relief dans le douzième");
                distances.at(b.detail) += vertices.size() / 3;
            } else {
                verify(b.detail == 58 || b.detail == 132 || b.detail == 232 || bridge, "Portée du relief");
                relief[b.detail == 58 ? 0 : b.detail == 132 ? 1 : bridge ? 3 : 2] += vertices.size() / 3;
            }
            for (size_t j = 0; j < vertices.size(); j += 3) {
                auto v = &vertices[j];
                F normal(v->n[0], v->n[1], v->n[2]);
                F area = glm::cross(v[1].p - v->p, v[2].p - v->p);
                verify(glm::length(area) > 1.e-7f && glm::length(normal) > 125.f,
                       "Triangle de relief dégénéré");
                if (bridge)
                    verify(v->id == 43 || v->id == 21 || v->id == 4, "Matériau de proximité des ponts");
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
        if (i == 16761 || i == 16762) {
            for (size_t t = i == 16761 ? 1492 : 1104; t <= (i == 16761 ? 1497u : 1104u); ++t) {
                const auto &v = vertices.at(3 * t);
                auto n = glm::cross(vertices.at(3 * t + 1).p - v.p, vertices.at(3 * t + 2).p - v.p);
                verify(v.id == 10 && (v.params & 128) && v.n[1] > 125 && n.y > 0,
                       "Couverture de Pont-Cardinet retournée");
                ++cardinet;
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
                    bool x = a.x == c.x && a.x > -2048 && a.x < 10240 && fmod(a.x, 128.) == 0.;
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
                verify(v.p.x > -2180 && v.p.x <= 10240 && (abs(v.p.z) < 4240 || ((b.overlayArea == 157 || b.overlayArea == 158) &&
                            v.p.z >= -4864 && v.p.z < -4096 &&
                            v.p.x >= 1536 && v.p.x <= 6144)) && v.p.y > 0 &&
                           v.p.y < 150 && v.n[1] >= 0,
                       "Toiture LiDAR hors emprise ou retournée");
                rivoli += v.p.x > 2224 && v.p.x < 4511 && v.p.z > -1801 && v.p.z < 66;
                const auto col = std::clamp(int((v.p.x + 2048) / 2048), 0, 3);
                const auto row = std::clamp(int((v.p.z + 4096) / 2048), 0, 3);
                const auto sector = v.p.x >= 8192 ? 17 : v.p.x >= 6144 ? 16 : row * 4 + col;
                ++roofs[sector];
                slopes[sector] += v.n[1] < 125;
                rooflights += (v.params & 112) != 0;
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
            if (i == 54406 && v.id == 14)
                shades[0] += glm::distance(v.p, custom[0]) < .38f;
            if (i == 54414 && v.id == 0)
                for (int j : {1, 2})
                    shades[j] += glm::distance(v.p, custom[j]) < .38f;
            if (v.id == 14)
                for (size_t j = 0; j < arletty.size(); ++j)
                    glass[j] += glm::distance(v.p, arletty[j]) < .34f;
        }
    }
    verify(cardinet == 7, "Couverture de Pont-Cardinet manquante");
    verify(passages == std::array<size_t, 3>{3238, 672, 21360}, "Détails des traversées incomplets");
    verify(oldCoaches.empty(), "Bloc de gare absent");
    for (const auto &level : aiguilles)
        verify(level.second != 0, "Niveau de détail ferroviaire absent");
    for (const auto &distances : eighteenth)
        for (const auto &level : distances)
            verify(level.second != 0, "Niveau de détail absent dans le dix-huitième");
    for (const auto &distances : twentieth)
        for (const auto &level : distances)
            verify(level.second != 0, "Niveau de détail absent dans le vingtième");
    for (const auto &distances : twelfth)
        for (const auto &level : distances)
            verify(level.second != 0, "Niveau de détail absent dans le douzième");
    verify(relief[0] && relief[1] && relief[2] && relief[3], "Couche d’architecture absente");
    for (auto count : carvings)
        verify(count > 1000, "Décor manquant sur une face de l’Arc");
    verify(railing && sculpted && ledges && pediment && sculpted + ledges + pediment == relief[2],
           "Ferronneries, Renommées ou fronton manquants");
    std::sort(seams.begin(), seams.end());
    verify(!seams.empty() && seams.size() % 2 == 0, "Raccords de terrain incomplets");
    for (size_t i = 0; i < seams.size(); i += 2)
        verify(seams[i] == seams[i + 1], "Fissure entre deux dalles de terrain");
    std::cout << seams.size() / 2 << " arêtes partagées du terrain vérifiées\n";
    verify(surveyed > 11000000 && pitched > surveyed / 3 && rooflights > 1800000,
           "Pans de toiture LiDAR absents ou aplatis");
    verify(rivoli > 300000, "Relevé de Rivoli perdu");
    for (size_t i = 0; i < roofs.size(); ++i)
        verify(roofs[i] > 220000 && slopes[i] > roofs[i] / 4, "Toitures absentes d’un secteur parisien");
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
    for (size_t j = 0; j < arletty.size(); ++j) {
        auto centered = [&](auto p) { return glm::distance(F(p), arletty[j]) < .002f; };
        verify(glass[j] == 4 * 6 &&
                   std::count_if(metro.lampPositions.begin(), metro.lampPositions.end(), centered) == 1,
               "Lanterne de la passerelle Arletty incomplète ou désaxée");
    }
    for (size_t j = 0; j < custom.size(); ++j) {
        auto centered = [&](auto p) { return glm::distance(F(p), custom[j]) < .01f; };
        verify(shades[j] == (j ? 90u : 72u) &&
                   std::count_if(metro.lampPositions.begin(), metro.lampPositions.end(), centered) == 1,
               "Lanterne du quatorzième incomplète ou désaxée");
    }
    verify(bulbs == 36 * (metro.lampPositions.size() - arletty.size() - custom.size()),
           "Décalage entre lampes et sources lumineuses");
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
    size_t faubourg = 0;
    for (int j = 12; j < 24; ++j)
        for (int i = 32; i < 40; ++i) {
            auto pixels = air.read(i, j);
            auto [lo, hi] = std::minmax_element(pixels, pixels + air.bytes);
            verify(*hi - *lo > 24, "Orthophoto vide à l’est");
            auto mask = streets.read(i, j);
            for (int k = 0; k < streets.bytes; k += 4)
                faubourg += mask[k] > 64;
        }
    verify(faubourg > 500000, "Voirie incomplète vers Nation");
    roads += faubourg;
    size_t cells = 0, eastRoads = 0;
    for (int j = 7; j < 25; ++j)
        for (int i = 32; i < 42; ++i) {
            if (faubourgTile(i, j))
                continue;
            verify(cityTile(i, j, true) && !cityTile(i, j, false) &&
                       bellevilleTile(i, j) == int(cells++),
                   "Index du complément Est");
            auto pixels = air.read(i, j);
            auto [lo, hi] = std::minmax_element(pixels, pixels + air.bytes);
            verify(*hi - *lo > 24, "Texture vide dans le complément Est");
            auto mask = streets.read(i, j);
            for (int k = 0; k < streets.bytes; k += 4)
                eastRoads += mask[k] > 64;
        }
    verify(cells == 84 && eastRoads > 350000 && !cityTile(42, 16, true) &&
               !cityTile(32, 6, true) && !cityTile(32, 25, true),
           "Couverture des surfaces à l’est");
    roads += eastRoads;
    std::cout << metro.blocks.size() << " blocs, " << trees << " arbres, " << rails / 6 << " balcons, "
              << bulbs / 36 << " candélabres, " << roads << " points de chaussée, " << air.count + air.extension.size() - 1 + cells
              << " textures de sol\n";
}
