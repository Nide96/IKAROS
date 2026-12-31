// CPU-only coverage of the actual SDL GPU visibility and archive paths.
#include "gpu/trees.hpp"
#include "gpu/reflection.hpp"
#include "quais_tuileries.hpp"
#include "cathedrale.hpp"
#include <bit>

using namespace ik;
namespace city = ik::gpu::city;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

// The existing shell is stored with Paris, independently of the murals.
// Test both ramps, the roof and the 13 strips of the east gallery. Every
// page must be in the compulsory set even *before* entering from either
// side. Allow for the entire 32 m motion between streaming recentres.
static void tunnelCoverage(const Metro &metro, const std::vector<city::Page> &pages) {
    unsigned blocks = 0, groups = 0;
    float margin = 1.e6f;
    for (const auto &page : pages) {
        bool hit = false;
        for (const auto &part : page.parts) {
            unsigned k = part.block;
            if (!(k == 54094 || k == 53691 || (k >= 54519 && k <= 54532)))
                continue;
            const auto &b = metro.blocks.at(k);
            check(page.layer == 1 && !page.detail && b.count, "Missing tunnel surface");
            ++blocks;
            hit = true;
            for (int step = 0; step <= 3760; ++step) {
                for (double side : {-3.95, 3.95}) {
                    F eye(tuileries::point(.25 * step, side, side < 0 ? .05 : 4.3));
                    const float radius = page.radius(F(0)); // Minimum at river level.
                    const float gap = glm::length(eye - glm::clamp(eye, page.lo, page.hi)) - radius +
                                      city::Forecast::recenter;
                    check(gap <= city::Forecast::activeGap, "Shell would stream in mid-flight");
                    margin = std::min(margin, radius - float(std::sqrt(b.distance2(eye))));
                }
            }
        }
        groups += hit;
    }
    check(blocks == 16 && margin > city::Forecast::recenter, "Tunnel beyond draw distance");
    std::cout << "Tuileries • " << blocks << " blocs de structure, " << groups
              << " pages dans la zone obligatoire, marge minimale " << margin << " m\n";
}

static void fixedMurals() {
    namespace paint = ik::quais_tuileries;
    for (int i : {2, 3}) {
        const float gate = float(tuileries::locate(cathedrale::mark(i)).u - paint::first);
        const int side = i == 2 ? 1 : -1;
        check(tuileries::stripBias(gate, side) == 1.f &&
                  tuileries::stripBias(gate - 16.f, side) < -.99f &&
                  tuileries::stripBias(gate + 16.f, side) < -.99f, "Missing alternating tunnel lights");
    }
    float previous = 0.f;
    for (int step = 0; step <= 808 * 8; ++step) {
        float u = step * .125f, bias = tuileries::stripBias(u, 1);
        check(std::abs(bias) <= 1.f && std::abs(previous - bias) < .027f &&
                  bias == -tuileries::stripBias(u, -1), "Tunnel lighting step or imbalance");
        if (u <= 236.f || u >= 692.f || (u >= 348.f && u <= 580.f))
            check(bias == 0.f, "Light spill outside Galerie and Méandre");
        previous = bias;
    }
    paint::Gallery gallery;
    Mesh packed;
    packed.tri(F(0), U, Z, ink); // simulate an existing static batch
    gallery.pack(packed);
    check(gallery.firstIndex == 3 && gallery.indexCount + 3 == packed.idx.size(),
          "Missing graffiti or static mesh overlap");
    size_t i = 3, vertex = 3;
    unsigned murals = 0;
    for (int bay = 0; bay < paint::count; ++bay) {
        Mesh full;
        paint::build(full, bay, 2);
        for (auto v : full.idx)
            check(v < full.v.size() && packed.idx.at(i++) == vertex + v, "Gallery index");
        bool left = false, right = false;
        for (auto &v : full.v) {
            const auto &actual = packed.v.at(vertex++);
            check(v.p == actual.p && v.c == actual.c && v.mat == actual.mat && v.n == actual.n,
                  "Incomplete full-detail gallery");
            left |= v.mat == 8 && v.n.z < -1.5f;
            right |= v.mat == 8 && v.n.z > 1.5f;
        }
        check(left && right, "Unpainted bay");
        murals += 2;
    }
    check(i == packed.idx.size() && vertex == packed.v.size(), "Unexpected duplicate graffiti");
    unsigned poses = 0;
    for (int direction : {-1, 1})
        for (int step = 0; step <= 3760; ++step) {
            const double u = direction > 0 ? .25 * step : 940. - .25 * step;
            for (double side : {-3.65, 0., 3.65})
                for (double h : {.22, 2., 4.12}) {
                    check(paint::Gallery::visible(F(tuileries::point(u, side, h))), "Murals disappeared");
                    ++poses;
                }
        }
    check(!paint::Gallery::visible(F(150, 2, -339)), "Gallery at Iena");
    std::cout << "Tuileries • " << murals << " parois, " << poses << " positions, "
              << gallery.indexCount / 3 << " triangles, "
              << (packed.v.size() - 3) * sizeof(Vertex) + gallery.indexCount * sizeof(unsigned)
              << " octets statiques\n";
}

static void prediction() {
    using city::Forecast;
    const F eye(0);
    Forecast still, east{gpu::predictedTravel(F(20, 0, 0)), {}}, west{-east.travel, {}};
    check(east.travel.x == 60.f && glm::length(gpu::predictedTravel(F(1000))) < 193.f,
          "Unbounded prefetch horizon");
    check(east.changed(still) && west.changed(east) && !east.changed(east), "Turn detection");
    auto district = [](float x) {
        city::Page p;
        p.layer = 2;
        p.lo = p.hi = F(x, 0, 0);
        return p;
    };
    auto a = district(790), b = district(-790), rear = district(-670);
    auto score = [&](const Forecast &plan, const city::Page &page) {
        return plan.priority(page, eye, page.gap(eye));
    };
    check(score(still, a) == score(still, b) && score(east, a) < score(east, b) &&
              score(west, a) > score(west, b) && score(east, rear) < score(east, a),
          "Wrong prefetch direction or immediate margin");
    auto far = district(1310);
    Forecast cut{eye, F(780, 0, 0)};
    check(cut.changed(still) && still.changed(cut) && !still.retain(far, far.gap(eye), true) &&
              cut.retain(far, far.gap(eye), true) && score(cut, far) < score(cut, b),
          "Stationary camera failed to anticipate cut");
    far.loaded = true;
    check(!still.retain(far, far.gap(eye), true), "Cancelled cut enlarged the cache");
    std::vector<city::Page> pages{district(12), district(300), district(800)};
    std::vector<city::Page *> selected;
    pages[0].loaded = true;
    check(!city::shadowPages(pages, eye, selected) && selected.empty(), "Incomplete future shadow");
    pages[1].loaded = true;
    check(city::shadowPages(pages, eye, selected) && selected.size() == 2 && selected[0] == &pages[0] &&
              selected[1] == &pages[1],
          "Shadow geometry must match the next active set");
    check(!city::shadowPages(pages, F(310, 0, 0), selected) && selected.empty(),
          "Reused a stale shadow selection after a camera cut");
    auto terrain = district(3440);
    terrain.layer = 0;
    Forecast climb{gpu::predictedTravel(F(0, 12, 0)), {}};
    check(score(climb, terrain) < score(still, terrain), "Missing altitude-dependent prefetch");
}

static void visibility() {
    city::View view(M(1), F(0), false, false);
    check(view.visible({F(-2), F(2)}), "Frustum inside a block");
    check(view.visible({F(-1, -1, 0), F(1, 1, 1)}), "Visible volume");
    check(!view.visible({F(-.5f), F(-.01f)}), "Negative clip depth");
    check(!view.visible({F(0, 0, 1.01f), F(1, 1, 2)}), "Depth beyond W");
    check(!view.visible({F(-2, 0, 0), F(-1.01f, 1, 1)}), "Left of frustum");
    check(!view.visible({F(0, 1.01f, 0), F(1, 2, 1)}), "Above frustum");

    // Compare the support test with all eight vertices of the box. Exercise
    // grazing faces, mirrored Y and the solar pass's non-reversed depth.
    for (M vp : {M(1), glm::perspectiveRH_ZO(1.f, 1.6f, 5900.f, .038f),
                 glm::orthoRH_ZO(-48.f, 48.f, -48.f, 48.f, 0.f, 2600.f)}) {
        for (float side : {1.f, -1.f}) {
            M transform = glm::scale(vp * glm::lookAt(F(5, 6, 9), F(-7, 0, 3), F(0, 1, 0)), F(1, side, 1));
            city::View camera(transform, F(0), side < 0, false);
            for (int i = 0; i < 2048; ++i) {
                F p = F(int(unit(i) * 90), int(unit(i + 1) * 90), int(unit(i + 2) * 90)) - 45.f;
                Bounds b{p, p + F(i % 11, i % 9, i % 4)};
                bool visible = true;
                for (auto plane : camera.planes) {
                    bool touches = false;
                    for (int k = 0; k < 8; ++k) {
                        F corner(k & 1 ? b.hi.x : b.lo.x, k & 2 ? b.hi.y : b.lo.y, k & 4 ? b.hi.z : b.lo.z);
                        touches |= glm::dot(F(plane), corner) + plane.w >= 0.f;
                    }
                    visible &= touches;
                }
                check(camera.visible(b) == visible, "Culling differs from explicit box corners");
            }
        }
    }

    Sector s;
    s.add(F(0));
    s.add(F(1));
    s.first = 60;
    s.proxy = 420;
    s.levels = {6, 48, 48, 48};
    auto near = view.resident(s, true);
    check(near.first == s.first && near.count == 48, "Paris detailed mesh");
    view.eye.x = 700.f;
    check(view.resident(s, true).first == s.first, "Paris camera range");
    view.mirror = true;
    check(view.resident(s, true).first == s.proxy, "Paris mirror range");
    view.mirror = false;
    view.eye.x = 960.f;
    auto far = view.resident(s, true);
    check(far.first == s.proxy && far.count == 6, "Paris distant mesh");
    s.surface = true;
    s.levels = {9, 15, 21, 33};
    far = view.resident(s, false);
    check(far.first == s.first && far.count == 9, "Perth nested mesh");
    view.eye.x = 180.f;
    check(view.resident(s, false).count == 21, "Perth intermediate mesh");
    check(!view.resident(s, false, true).count, "Ground in Perth building prepass");
    s.surface = false;
    s.hi.y = 25.f;
    for (float x : {12.f, 95.f, 180.f}) {
        view.eye.x = x;
        auto visible = view.resident(s, false);
        auto depth = view.resident(s, false, true);
        check(depth.first == visible.first && depth.count == visible.count && depth.count,
              "Perth building depth disagrees with visible LOD");
    }
    view.eye.x = 205.f;
    check(view.resident(s, false).count && !view.resident(s, false, true).count, "Distant building prepass");
    view.eye.x = 3100.f;
    check(!view.resident(s, true).count, "Cull distant Paris monuments");
}

static void reflection() {
    gpu::Shoreline water(perthMap(true));
    gpu::Shoreline swan(perthMap());
    float street = swan.distance(F(102, 22, -747));
    std::cout << "Perth • inland reflection clearance " << street << " m\n";
    check(street > 300 && street <= 512, "Missing dry ground on arrival in the CBD");
    check(!swan.distance(F(76, 8, -75)) && !swan.distance(F(20, 2, 350)) && !swan.distance(F(9900, 25, -500)),
          "Perth mirror clipped at the quay or beyond the map");
    check(water.distance(F(2911, 16, -842)) > 128, "Rivoli dry ground");
    // Keep the patio and access wells in the dry terrain. Adding a lower
    // floor only to the building layer renders a false full-size river pass.
    for (F p : {F(4018.68, 11., -585.91), F(4160., 14., -535.), F(4234., 43., -522.)})
        check(water.distance(p) > 256.f, "False water surface at Les Halles");
    for (F p : {F(7770, 26, 1004), F(8192, 24, 1052), F(9999, 16, 1)})
        check(water.distance(p) > 128.f, "False water surface along the eastern skyline");
    // The old northern edge at z=-1024 is now inland. Probe both new
    // bands and keep a genuinely unknown sample just beyond each apron.
    for (F p : {F(7540, 1, -1040), F(6970, 126, -1540), F(7640, 76, 1810),
                F(7540, 1, -2320), F(7640, 1, 2320)})
        check(water.distance(p) > 128.f, "False water surface in Paris Est");
    check(!water.distance(F(10240, 1, 1)) && !water.distance(F(7540, 1, -4112)) &&
              !water.distance(F(7640, 1, 4112)) &&
              !water.distance(F(0, 1, 0)), "Open water and unknown tiles");
    constexpr int height = 1200;
    for (float roll : {0.f, 17.f, 85.f, 90.f, 135.f, 180.f})
        for (float pitch : {-75.f, -35.f, 0.f, 55.f}) {
            M rays = glm::rotate(M(1), glm::radians(pitch), F(1, 0, 0)) *
                     glm::rotate(M(1), glm::radians(roll), F(0, 0, 1));
            rays[3] = -rays[2];
            rays[0] *= 1.6f;
            for (float shore : {0.f, 5.f, 128.f, 512.f}) {
                auto b = gpu::ReflectionBand::visible(rays, 16, shore, height);
                check(b.start >= 0 && b.start < b.end && b.end <= height, "Empty or invalid mirror");
                if (!pitch && !roll && shore >= 128)
                    check(b.end - b.start < height / 4, "Excessive inland reflection area");
                M crop = b.frustum(M(1), height);
                for (int i = 0; i <= height; ++i) {
                    float y = 1.f - i * 2.f / height;
                    for (float x : {-1.f, -.5f, 0.f, .5f, 1.f}) {
                        F d(rays * glm::vec4(x, y, 0, 1));
                        if (d.y >= 0 || 16 * glm::length(F2(d.x, d.z)) < -d.y * shore)
                            continue;
                        for (int wave : {-43, 43}) {
                            int row = std::clamp(i + wave, 0, height - 1);
                            check(row >= b.start && row < b.end, "Mirror clips wave distortion");
                            float sy = 1.f - (row + .5f) * 2.f / height;
                            check(abs((crop * glm::vec4(x, sy, 0, 1)).y) <= 1.f, "Culling clips reflection");
                        }
                    }
                }
            }
        }
}

// Probe the same triangles as the skids. Include x=4096, where the
// Petit-Pont retaining wall changes tiles, at several points across the lip.
static void checkParisBanks(const Metro &metro) {
    CollisionMesh surface;
    for (unsigned id : {2028u, 2223u, 2224u}) {
        auto tile = metro.load(id);
        const auto &bounds = metro.blocks[id];
        for (auto &v : tile)
            check(bounds.overlaps({v.p, v.p}), "Reprofiled bank outside district bounds");
        surface.vertices.insert(surface.vertices.end(), tile.begin(), tile.end());
    }
    surface.buildIndex();
    for (auto bank : {quais_profils::galant, quais_profils::petitPont}) {
        for (float x = bank.first + 9; x < bank.last - 9; x += .125f) {
            for (float dz : {-.21f, .21f}) {
                Surface ground;
                double bottom = -1.;
                surface.lower({x, bank.level(x) + 1., bank.rim(x) + dz}, bottom, ground);
                if (dz < 0.f)
                    check(ground.supports() && std::abs(bottom - bank.level(x)) < .105,
                          "Uneven or missing coping");
                else
                    check(ground && !ground.supports() && ground.normal.y < .8,
                          "Wall folded or walk extending over water");
            }
        }
    }

    auto lamps = metro.load(47579);
    auto original = lamps;
    quais_terrain::dressLamps(47579, lamps);
    unsigned panes = 0;
    for (size_t j = 0; j < lamps.size(); ++j) {
        const auto &v = lamps[j];
        check(v.p == original[j].p && v.id == original[j].id, "Lantern contact shifted");
        if (v.id == 7) {
            check(v.params == 234 && (v.uv[0] == 0 || v.uv[0] == 0x3c00) &&
                      (v.uv[1] == 0 || v.uv[1] == 0x3c00), "Incorrect glass coordinates");
            ++panes;
        }
    }
    check(panes == 12 * 36, "Missing Vert-Galant lanterns");
}

static void checkParisTrees(const gpu::forest::Forest &f, const Metro &metro) {
    // Both trunks used to grow out of the sloping retaining wall. Confirm
    // the corrected origins reached the instance buffer used by the game.
    for (const F root : {F(4112.9f, 8.24593f, 361.4f), F(4163.1f, 8.67257f, 389.5f)})
        check(std::count_if(f.instances.begin(), f.instances.end(), [&](const auto &tree) {
                  return glm::distance(F(tree.base), root) < .02f;
              }) == 1, "Petit-Pont tree missing from the upper bank");
    // Iéna, Eiffel side. The three trees seen from the barge stand on
    // the towpath. Check the footprint as well as the centre of each bole.
    CollisionMesh towpath;
    for (unsigned id = 0; id < metro.blocks.size(); ++id) {
        const auto &b = metro.blocks[id];
        if (b.layer || !b.overlaps({{78, 0, -161}, {101, 6, -136}}))
            continue;
        auto vertices = metro.load(id);
        towpath.vertices.insert(towpath.vertices.end(), vertices.begin(), vertices.end());
    }
    check(!towpath.vertices.empty(), "Missing Eiffel towpath terrain");
    towpath.buildIndex();
    for (F root : {F(99.0125f, 2.558787f, -159.344f), F(91.625f, 2.532495f, -151.66f),
                   F(79.0125f, 2.558152f, -137.344f)}) {
        check(std::count_if(f.instances.begin(), f.instances.end(), [&](const auto &tree) {
                  return glm::distance(F(tree.base), root) < .002f;
              }) == 1, "Iéna tree missing from towpath");
        for (int k = 0; k <= 12; ++k) {
            double angle = k * pi / 6.;
            V offset = k ? .62 * V(std::cos(angle), 0., std::sin(angle)) : V(0);
            Surface ground;
            double height = 0.;
            towpath.lower(V(root) + offset + up, height, ground);
            check(ground.supports() && std::abs(height - root.y) < (k ? .05 : .001),
                  "Iéna roots do not meet the walkable surface");
        }
    }
    ParisEssences inventory;
    const ParisEssences old("assets/paris/absent.ike");
    check(old.model(F(0), 6) == 6 && old.radius(F(0), .25f) == .25f, "IKS fallback");
    unsigned matched = 0, measured = 0, row = 0;
    std::vector<glm::vec4> roots;
    for (unsigned i = 0; i < metro.blocks.size(); ++i)
        if (metro.blocks[i].layer == 3)
            for (const auto &t : metro.treeInstances(i))
                if (canopy::vertGalant(t.pos))
                    roots.emplace_back(t.pos, t.scale);
    check(roots.size() == 15, "Vert-Galant towpath extent");
    std::array<unsigned, canopy::shapes> matchedByShape{};
    for (unsigned k = 0; k < canopy::shapes; ++k) {
        unsigned begin = k ? f.params.span[k - 1].x : 0;
        const auto span = f.params.span[k];
        for (auto i = begin; i < span.x; ++i) {
            const auto &t = f.instances[i];
            const F p(t.base);
            int kind = inventory.model(p, 0);
            if (kind) {
                ++matched;
                ++matchedByShape[k];
                check(kind == int(canopy::genus(k) + 5) && canopy::shape(kind - 5, p) == k,
                      "Wrong Paris Data genus");
            }
            float radius = inventory.radius(p, 0.f);
            if (radius > 0)
                ++measured;
            float ratio = radius > 0 ? clamp(radius / (.22f * t.base.w), .48f, 1.58f) : 1.f;
            check(abs(abs(t.rotationTint.w) - ratio) < 1.e-5f, "Invalid individual trunk girth");
            check((t.rotationTint.w < 0.f) == canopy::vertGalant(p), "Wrong Paris crown group");
            if (t.rotationTint.w < 0.f) {
                auto it = std::find(roots.begin(), roots.end(), t.base);
                check(it != roots.end(), "Moved or duplicated Vert-Galant trunk");
                roots.erase(it);
                ++row;
            }
        }
        check(span.z == k + canopy::shapes && span.z < f.commands.size(), "Missing distant tree");
        check(f.params.span[span.z].w == span.x - begin, "Paris tree LOD capacity");
        check(canopy::forms[k].mask < 3, "Tree mask outside foliage atlas");
        auto close = f.commands[k], far = f.commands[span.z];
        check(close.num_vertices > far.num_vertices && close.num_vertices <= 826 * 3 &&
                  far.num_vertices <= 338 * 3,
              "Tree mesh budget");
        std::vector<QuayVertex> sprays;
        for (auto draw : {close, far}) {
            std::vector<QuayVertex> foliage;
            float top = 0.f;
            for (unsigned j = 0; j < draw.num_vertices; ++j) {
                auto v = f.vertices.at(draw.first_vertex + j);
                check(glm::length(v.p - F(0, 5, 0)) <= f.radius && v.p.y >= -.5f, "Tree bounds");
                top = max(top, v.p.y);
                if (v.id == canopy::firstSpray + canopy::forms[k].mask) {
                    check((!v.uv[0] || v.uv[0] == 0x3c00) && (!v.uv[1] || v.uv[1] == 0x3c00),
                          "Invalid tree UV");
                    foliage.push_back(v);
                } else
                    check(v.id == canopy::genus(k) && v.params > 0, "Missing branch radius");
            }
            check(top >= 9.5f && top <= 10.6f && foliage.size() >= 180, "Incomplete crown");
            if (sprays.empty())
                sprays = foliage;
            else
                check(sprays.size() == foliage.size() &&
                          !std::memcmp(sprays.data(), foliage.data(), sprays.size() * sizeof(QuayVertex)),
                      "Foliage jumps on LOD change");
        }
    }
    check(roots.empty() && row == 15, "Missing Vert-Galant crowns");
    if (std::filesystem::exists(resource("assets/paris/essences.ike"))) {
        check(matched > 70000 && measured > 100000, "Paris Data coordinates misaligned");
        check(matchedByShape[3] > 8200 && matchedByShape[4] > 6300 && matchedByShape[5] > 4400 &&
                  matchedByShape[6] > 11000,
              "Missing municipal tree families");
        std::cout << matched << " Paris Data trees matched, including " << matchedByShape[3] << " Acer, "
                  << matchedByShape[4] << " Styphnolobium, " << matchedByShape[5] << " Prunus\n";
    }
}

static void checkPerthTrees(const gpu::forest::Forest &f) {
    // The districts outside Elizabeth Quay used to draw the closed 66-triangle
    // collision hull at every range. Both levels now share all exposed sprays.
    for (unsigned k = 0; k < 3; ++k) {
        const auto close = f.commands[k], far = f.commands[8 + k];
        check(f.params.span[k].z == 8 + k && far.num_vertices == 66 * 3 &&
                  close.num_vertices > far.num_vertices && close.num_vertices <= 450 * 3,
              "Perth outer tree LOD or triangle budget");
        auto sprays = [&](const auto &draw, unsigned count) {
            check(draw.num_vertices > 6 * count, "Missing Perth branch geometry");
            const auto *p = f.vertices.data() + draw.first_vertex;
            const auto *s = p + draw.num_vertices - 6 * count;
            for (unsigned i = 0; i < draw.num_vertices; ++i) {
                const auto &v = p[i];
                check(std::isfinite(glm::length(v.p)) && v.p.y >= -1.f && v.p.y < 13.f &&
                          v.id == (&v < s ? 0u : canopy::firstSpray + k),
                      "Invalid Perth limb or opaque foliage");
                if (&v >= s)
                    check(v.params == (count == 54 && ((&v - s) / 6) % 2 ? 255 : 0),
                          "Perth LOD fade changed the silhouette");
            }
            return s;
        };
        auto detailed = sprays(close, 54), distant = sprays(far, 27);
        for (int j = 0; j < 27; ++j)
            check(!std::memcmp(detailed + 12 * j, distant + 6 * j, 6 * sizeof(QuayVertex)),
                  "Perth foliage moved at LOD transition");
    }
    // Horizon Est is more than 270 m from its nearest mapped tree. It needs
    // the cutout silhouette even before the drone reaches the first grove.
    std::array<unsigned, perthSites.size()> visible{};
    for (unsigned i = 0; i < f.params.span[2].x; ++i) {
        const F root(f.instances[i].base);
        for (size_t j = 1; j < perthSites.size(); ++j) {
            F delta = root - F(perthSites[j].probe);
            visible[j] += delta.x * delta.x + delta.z * delta.z < sq(500.f);
        }
    }
    for (size_t j = 1; j < visible.size(); ++j)
        check(visible[j], "Perth departure without district trees");
    for (unsigned k : {3u, 4u, 5u, 6u, 13u, 14u}) {
        auto draw = f.commands[k];
        auto coarse = f.params.span[k].z;
        check(coarse == 8 + k % 3 && f.commands[coarse].num_vertices < draw.num_vertices &&
                  draw.num_vertices <= 3 * 1050,
              "Perth canopy LOD or triangle budget");
        auto begin = f.vertices.begin() + draw.first_vertex;
        auto end = begin + draw.num_vertices;
        auto leaves = std::find_if(begin, end, [](const auto &v) { return v.id != 0; });
        check(leaves > begin && end - leaves >= 6 * 340 && !((end - leaves) % 12),
              "Missing paired sprays or trunk on the promenade");
        for (auto v = leaves; v < end; v += 6) {
            const F base = .5f * (v[0].p + v[1].p);
            check(std::any_of(begin, leaves, [&](const auto &w) { return glm::length(w.p - base) < 1.e-5f; }),
                  "Detached Perth twig");
            for (int j = 0; j < 6; ++j) {
                const auto &q = v[j];
                check(q.id == canopy::firstSpray + k % 3 && (!q.uv[0] || q.uv[0] == 0x3c00) &&
                          (!q.uv[1] || q.uv[1] == 0x3c00),
                      "Solid Perth crown or invalid cutout UV");
            }
        }
    }
    auto palm = f.commands[7];
    check(f.params.span[7].z == 7 && palm.num_vertices == 428 * 3, "Changed native palm mesh");
    auto start = f.vertices.begin() + palm.first_vertex;
    check(std::count_if(start, start + palm.num_vertices, [](const auto &v) { return v.id == 6; }) == 396 * 3,
          "Missing palm fronds");
}

static void alpineVegetation() {
    // Mips must preserve partial needle coverage without bleeding around a
    // repeated atlas edge or between the two distant crown projections.
    constexpr int side = 608;
    std::vector<uint8_t> masks(side * side * 4 * gpu::spruce::needleLayers);
    gpu::spruce::needles(masks.data(), side);
    for (int layer = 0; layer < gpu::spruce::needleLayers; ++layer) {
        unsigned light = 0, needles = 0, wood = 0;
        for (int y = 0; y < side; ++y)
            for (int x = 0; x < side; ++x) {
                auto p = &masks[4 * ((layer * side + y) * side + x)];
                check(p[0] <= p[3] && p[2] <= p[1], "Non-premultiplied spruce texture");
                if (!x || x == side - 1 || !y || y == side - 1 ||
                    (layer == 1 && (x == side / 2 || x == side / 2 - 1)))
                    check(!p[1] && !p[3], "Spruce atlas edge bleed");
                needles += p[3];
                wood += p[1];
                light += p[0];
            }
        constexpr unsigned area = 255 * side * side;
        check(needles > area / 4 && needles < area / 2 && wood > area / 14 && light > needles / 3 &&
                  light < needles * 4 / 5,
              "Missing spruce shoots or opaque mask");
    }
    const auto &fir = trees();
    const gpu::forest::Forest f(fir);
    check(f.instances.size() == fir.size() && fir.size() > 20000 && !f.params.span[2].x &&
              f.slots == 3 * fir.size(),
          "Incomplete alpine forest");
    constexpr unsigned shapes = gpu::spruce::shapes;
    std::array<unsigned, shapes> read{};
    for (unsigned k = 0; k < shapes; ++k)
        read[k] = f.params.span[2 + k].x;
    unsigned lights = 0;
    double radialBias = 0.;
    for (const auto &tree : fir) {
        radialBias += std::cos(tree.yaw - std::atan2(tree.p.z + 80., tree.p.x));
        unsigned k = 0;
        while (k < shapes && (read[k] >= f.params.span[3 + k].x || F(f.instances.at(read[k]).base) != tree.p))
            ++k;
        check(k < shapes, "Alpine tree missing at collision coordinates");
        const auto &t = f.instances.at(read[k]++);
        check(abs(10.f * t.base.w - tree.h) < 1.e-5f && t.rotationTint.x == tree.yaw &&
                  abs(gpu::spruce::baseRadius * t.base.w * t.rotationTint.w - tree.r) < 1.e-5f,
              "Incorrect alpine tree dimensions");
        if (t.rotationTint.y < 0.f) {
            ++lights;
            check(horiz(V(tree.p) - stations[0]) < 15 || horiz(V(tree.p) - stations[1]) < 15,
                  "Decorated tree outside the chalet area");
        }
    }
    check(abs(radialBias / fir.size()) < .05, "Fir crowns aligned to lake centre");
    check(lights && lights < 32, "Unexpected number of decorated trees");

    unsigned offset = 0;
    constexpr unsigned limits[]{960, 260, 48};
    for (unsigned k = 3; k < f.commands.size(); ++k) {
        unsigned lod = (k - 3) / shapes, first = k - lod * shapes;
        const auto span = f.params.span[k];
        const auto draw = f.commands[k];
        check(span.y == offset && span.z == (lod < 2 ? k + shapes : k) &&
                  span.w == f.params.span[first].x - f.params.span[first - 1].x,
              "Incorrect alpine LOD range");
        offset += span.w;
        check(draw.num_vertices && !(draw.num_vertices % 3) && draw.num_vertices <= 3 * limits[lod],
              "Alpine mesh budget");
        float top = 0;
        for (unsigned i = 0; i < draw.num_vertices; ++i) {
            const auto &v = f.vertices.at(draw.first_vertex + i);
            top = max(top, v.p.y);
            check(glm::length(v.p * F(1.29f, 1, 1.29f) - F(0, 5, 0)) <= f.radius, "Alpine mesh bounds");
            if (v.id) {
                check(v.id == (lod == 2 ? 33 : 32), "Wrong spruce texture layer");
                check(glm::length(F2(v.p.x, v.p.z)) <= gpu::spruce::baseRadius * (1.f - v.p.y * .1f) + .001f,
                      "Foliage outside collision cone");
                for (auto uv : v.uv)
                    check(glm::unpackHalf1x16(uv) >= 0.f && glm::unpackHalf1x16(uv) <= 1.f, "Spruce UV");
            }
            if (!lod && v.params == 255) {
                auto mid = f.commands[span.z];
                auto begin = f.vertices.begin() + mid.first_vertex;
                check(std::any_of(begin, begin + mid.num_vertices,
                                  [&](const auto &m) { return m.p == v.p && m.params == v.params; }),
                      "Branch jumps on alpine LOD change");
            }
        }
        check(top == 10.f, "Missing spruce leader");
    }
    check(offset == f.slots, "Incomplete alpine instance table");
    std::cout << "Lac · " << fir.size() << " sapins, " << lights << " près des chalets, " << f.vertices.size()
              << " sommets partagés\n";
}

static void vegetation(bool paris) {
    const auto &metro = perthMap(paris).metro;
    gpu::City cityWithTrees(paris, true);
    for (auto &page : city::layout(metro, true))
        check(page.layer != 3, "Duplicate tree page");
    const gpu::forest::Forest f(metro);
    size_t outer = 0;
    for (const auto &block : metro.blocks)
        if (block.layer == 3)
            outer += block.count;
    check(f.params.span[paris ? canopy::shapes - 1 : 2].x == outer &&
              f.instances.size() == outer + (paris ? 0u : 7045u),
          "Missing tree placements");
    check(f.districts.size() >= outer && f.districts.size() % 4 == 0, "Tree district alignment");
    for (size_t i = 0; i < outer; i++) {
        unsigned index = f.districts.at(i);
        F pos(f.instances[i].base);
        check(glm::all(glm::greaterThanEqual(pos, F(f.bounds.at(index)))) &&
                  glm::all(glm::lessThanEqual(pos, F(f.bounds.at(index + 1)))),
              "Tree outside district");
    }
    std::array<unsigned, gpu::forest::species> capacity{};
    unsigned first = 0, offset = 0;
    for (size_t i = 0; i < capacity.size(); ++i) {
        const auto span = f.params.span[i];
        const auto draw = f.commands[i];
        check(span.x >= first && span.x <= f.instances.size() && span.z < capacity.size(),
              "Invalid instance range or LOD");
        capacity[i] += span.x - first;
        if (span.z != i)
            capacity[span.z] += span.x - first;
        check(draw.first_vertex + draw.num_vertices <= f.vertices.size() &&
                  !(draw.num_vertices % 3 || draw.first_instance || draw.num_instances),
              "Invalid indirect command");
        for (; first < span.x; ++first) {
            const auto &t = f.instances[first];
            check(draw.num_vertices && t.base.w > 0 && std::isfinite(glm::length(t.base)) &&
                      std::isfinite(glm::length(t.rotationTint)),
                  "Invalid instance");
        }
    }
    for (size_t i = 0; i < capacity.size(); ++i) {
        const auto span = f.params.span[i];
        check(span.y == offset && span.w == capacity[i], "Overlapping tree draw ranges");
        offset += capacity[i];
    }
    check(offset == f.slots && first == f.instances.size(), "Incomplete instance table");
    if (paris)
        checkParisTrees(f, metro);
    else
        checkPerthTrees(f);
    std::cout << (paris ? "Paris" : "Perth") << " · " << first << " arbres, " << f.vertices.size()
              << " sommets partagés\n";
}

// Exercise the exact GLSL footprint on the archived shopfronts. The shader
// excludes the other materials and pattern IDs before evaluating this mask.
namespace galleryMask {
using glm::smoothstep;
#define IK_RIVOLI_MASK_TEST
#include "gpu/rivoli.glsl"
#undef IK_RIVOLI_MASK_TEST

static void checkRows(const rivoli_gallery::Galleries &gallery) {
    using namespace rivoli_gallery;
    int shops = 0;
    for (const auto &row : gallery.rows) {
        float facing = glm::dot(glm::normalize(row.step), along);
        for (int i = 0; i <= 2 * row.bays; ++i) {
            auto delta = row.start + (.5f * i) * row.step - F2(2911.326f, -841.765f);
            float x = glm::dot(delta, along), y = glm::dot(delta, inward);
            for (int material : {0, 15})
                check(rvStreetWeight(x, y, 27, material, facing) == 1 &&
                          rvStreetWeight(x, y, 41, material, facing) == .5f &&
                          rvStreetWeight(x, y, 55, material, facing) == 0 &&
                          rvStreetWeight(x, y, 150, material, facing) == 0,
                      "Partial gallery, abrupt fade or distant shop");
        }
        shops += row.bays;
    }
    check(gallery.rows.size() == 32 && shops == 181, "Incomplete gallery coverage");
    check(rvStreetWeight(361.83f, 9.18f, 1, 15, 0) == 0, "Glass projected onto a transverse wall");
    for (float x : {-430.f, 415.f}) {
        for (int material : {5, 8, 26})
            check(rvStreetWeight(x, 9.5f, 1, material, 1) == 0, "Extended another Rivoli material");
        check(rvStreetWeight(x, 7, 1, 15, 1) == 0 && rvStreetWeight(x, 11, 1, 15, 1) == 0,
              "Shop projected outside the gallery");
    }
}
} // namespace galleryMask

static void checkPanel(const QuayVertex *v, float height) {
    float low = std::min({v[0].p.y, v[1].p.y, v[2].p.y});
    float high = std::max({v[0].p.y, v[1].p.y, v[2].p.y});
    check(std::abs(high - low - height) < .003f, "Wrong panel height");
    unsigned corners = 0;
    for (unsigned j = 0; j < 3; ++j) {
        float u = glm::unpackHalf1x16(v[j].uv[0]);
        float t = glm::unpackHalf1x16(v[j].uv[1]);
        check((u == 0.f || u == 1.f) && t == (v[j].p.y == high ? 3.f : 2.f), "Misaligned panel UV");
        corners |= 1u << unsigned(2.f * (t - 2.f) + u);
    }
    check(std::popcount(corners) == 3, "Collapsed panel mapping");
}

static void archive(bool paris) {
    const auto &map = perthMap(paris);
    if (paris)
        for (const auto &v : map.vertices)
            check(v.id != 24 && v.id != 30, "Cutout in opaque resident geometry");
    auto pages = city::layout(map.metro);
    if (paris) {
        checkParisBanks(map.metro);
        tunnelCoverage(map.metro, pages);
    }
    city::Decoder decoder(map.metro);
    std::vector<unsigned char> used(map.metro.blocks.size());
    std::array<bool, 4> decoded{};
    size_t glazed = 0, simplified = 0, wet = 0, plinths = 0, sills = 0, rails = 0;
    size_t mirrorOccluders = 0, bankVertices = 0;
    unsigned tunnelRoad = 0, tunnelSoffit = 0, murals = 0;
    for (auto &page : pages) {
        check(!page.parts.empty(), "Empty page");
        for (auto &part : page.parts) {
            const auto &b = map.metro.blocks.at(part.block);
            check(b.detail == page.detail && (!b.detail || (paris && page.radius(F(0)) == b.detail)),
                  "Mixed architectural drawing distances");
            check(!used.at(part.block)++ && b.layer == page.layer, "Duplicate block or mixed layers");
            check(glm::all(glm::lessThanEqual(page.lo, b.lo)) &&
                      glm::all(glm::greaterThanEqual(page.hi, b.hi)),
                  "Page does not include its block");
        }
        // Check the whole Paris ground layer. One sampled page can miss
        // the river or contain no cells eligible for simplification.
        const bool gallery = paris && page.layer == 1 && !page.detail && rivoli_gallery::candidate(page);
        const bool arcade = paris && page.layer == 1 && std::any_of(page.parts.begin(), page.parts.end(),
            [&](const auto &part) { return Metro::arcade(map.metro.blocks.at(part.block)); });
        const bool tunnel = paris && page.layer == 1 && std::any_of(page.parts.begin(), page.parts.end(),
            [](const auto &part) {
                return part.block == 54094 || (part.block >= 54519 && part.block <= 54531);
            });
        if (decoded[page.layer] && !(paris && page.layer == 0) && !page.detail && !gallery && !arcade && !tunnel)
            continue;
        decoder.submit(page);
        check(decoder.collect(true) == &page && !decoder.busy(), "Wrong prefetched district");
        if (page.detail)
            check(!page.audit.duplicates && !page.audit.conflicts, "Duplicate architectural triangles");
        std::vector<QuayVertex> data;
        if (decoder.cache.indices.empty())
            data = decoder.data;
        else
            for (size_t i = 0; i < page.parts.back().vertices.first + page.parts.back().vertices.count; ++i)
                data.push_back(decoder.data.at(decoder.cache.indices.at(i)));
        check(data.size() <= page.capacity, "Decoded page exceeds storage estimate");
        size_t cursor = 0;
        for (auto &part : page.parts) {
            auto original = map.metro.load(part.block);
            if (page.layer != 3) {
                gpu::surfaces::Filter filter;
                original.resize(filter.triangles(original.data(), unsigned(original.size())));
            }
            // Pont Neuf has one repaired wall on the drawing copy. The global
            // comparison below still checks every emitted vertex. Verify the
            // extent, shared normals and original positions independently.
            if (paris && part.block == 2093) {
                const auto before = original;
                check(quais_terrain::dressNeufWall(map.metro.blocks[part.block], original),
                      "Pont Neuf wall survey changed");
                std::map<std::array<float, 3>, std::array<int, 3>> joints;
                unsigned faces = 0;
                for (size_t j = 0; j < original.size(); j += 3) {
                    if (!std::memcmp(&before[j], &original[j], 3 * sizeof(QuayVertex)))
                        continue;
                    ++faces;
                    for (size_t k = j; k < j + 3; ++k) {
                        const auto &a = before[k], &v = original[k];
                        check(v.p == a.p && v.uv[0] == a.uv[0] && v.uv[1] == a.uv[1] &&
                                  !a.params && v.params == 233 && (a.id == 5 || a.id == 20 || a.id == 21),
                              "Pont Neuf wall moved or changed the towpath");
                        check(v.id == 20 && v.rgb[0] == 175 && v.rgb[1] == 170 && v.rgb[2] == 155 &&
                                  v.n[2] > std::abs(v.n[0]) && v.n[1] <= 79,
                              "Pont Neuf limestone courses changed projection");
                        std::array<int, 3> n{v.n[0], v.n[1], v.n[2]};
                        auto [it, added] = joints.try_emplace({v.p.x, v.p.y, v.p.z}, n);
                        check(added || it->second == n, "Pont Neuf wall has a split normal");
                    }
                }
                check(faces == 177 && joints.size() == 109, "Pont Neuf wall footprint changed");
            }
            // The remaining bank treatment changes only the terrain blend byte.
            if (paris && !page.layer) {
                for (auto &v : original) {
                    if (v.id != 5 || v.params || v.n[1] >= 126)
                        continue;
                    const float slope = 1.f - glm::smoothstep(110.f, 126.f, float(v.n[1]));
                    v.params = uint8_t(192.f * (quais_terrain::mask(v.p) * slope) + .5f);
                    bankVertices += v.params != 0;
                }
            }
            if (paris && page.layer == 2 && !page.detail)
                quais_terrain::dressLamps(part.block, original);
            // Validate the actual indexed copy against the flight path.
            // Account for exactly the permitted byte changes in the full
            // archive comparison below, independently of the UV generator.
            if (tunnel && (part.block == 54094 || (part.block >= 54519 && part.block <= 54531))) {
                for (size_t j = 0; j < original.size(); ++j) {
                    const auto &v = data.at(cursor + j);
                    auto &source = original[j];
                    if (part.block == 54094) {
                        if (v.id == 41 && v.params == 232) {
                            check(!source.id && !source.params && std::abs(source.n[1]) <= 12, "Invalid west mural");
                            source.id = 41;
                            source.params = 232;
                            ++murals;
                        }
                    } else if (source.id == 41 || (!source.id && source.n[1] < -120)) {
                        const bool road = source.id == 41;
                        const double u = glm::unpackHalf1x16(v.uv[1]);
                        const double side = glm::unpackHalf1x16(source.uv[0]) > (road ? 0.f : 4.f) ? 4. : -4.;
                        auto station = tuileries::point(86.18 + u, side);
                        check(u >= 0. && u <= 808. && std::abs(station.x - v.p.x) < .002 &&
                                  std::abs(station.z - v.p.z) < .002, "Tunnel lamp station drift");
                        float bias = tuileries::stripBias(float(u), side > 0. ? 1 : -1);
                        for (int c = 0; c < 3; ++c) {
                            float expected = source.rgb[c] * (1.f + (road ? .28f : .16f) * bias);
                            check(std::abs(v.rgb[c] - expected) <= .501f, "Floor and strip lights diverge");
                            source.rgb[c] = v.rgb[c];
                        }
                        source.uv[1] = v.uv[1];
                        source.id = 41;
                        source.params = road ? 230 : 231;
                        ++(road ? tunnelRoad : tunnelSoffit);
                    }
                }
            }
            if (paris && (gallery || (page.layer == 2 && (page.detail == 132 || page.detail == 58))) &&
                rivoli_gallery::candidate(map.metro.blocks[part.block])) {
                // Only material, sign and newly registered panel UVs may change.
                const auto before = original;
                if (gallery)
                    rivoli_gallery::dressPlinths(original);
                else if (page.detail == 58)
                    city::dressBrass(original);
                else
                    map.metro.rivoliGalleries().dressShops(original);
                for (size_t j = 0; j < before.size(); ++j) {
                    auto v = before[j];
                    if (page.detail == 58 && !v.id && !v.params && original[j].id == storefront::Brass) {
                        check(v.rgb[0] == 183 && v.rgb[1] == 135 && v.rgb[2] == 67, "Wrong brass finish");
                        v.id = storefront::Brass;
                    }
                    if (!gallery && !v.id && !v.params && original[j].params >= 251 &&
                        original[j].params <= 254) {
                        v.params = original[j].params;
                        if (v.params >= 252)
                            std::copy_n(original[j].uv, 2, v.uv);
                        else if (original[j].uv[1] == glm::packHalf1x16(1.f)) {
                            check(!v.uv[1] && !v.n[1], "Rail overwrote existing UVs");
                            if (!(j % 3)) {
                                float a = v.p.y, b = before[j + 1].p.y, c = before[j + 2].p.y;
                                check(std::abs(std::max({a, b, c}) - std::min({a, b, c}) - .082f) < .003f,
                                      "Vertical timber became horizontal");
                                ++rails;
                            }
                            v.uv[1] = original[j].uv[1];
                        }
                    }
                    if ((gallery ? v.id == 8 : !v.id && v.params == 251) &&
                        glm::unpackHalf1x16(original[j].uv[1]) >= 2.f) {
                        check(!v.uv[0] && !v.uv[1] && !v.n[1], "Panel overwrote existing UVs");
                        if (!(j % 3)) {
                            checkPanel(original.data() + j, gallery ? .49f : .67158f);
                            ++(gallery ? plinths : sills);
                        }
                        std::copy_n(original[j].uv, 2, v.uv);
                    }
                    check(!std::memcmp(&v, &original[j], sizeof v), "Shop changed a building vertex");
                }
            }
            auto span = part.vertices;
            check(span.first == cursor && span.count % 3 == 0 && span.count == original.size(),
                  "Block packing changed its triangle count or offset");
            if (paris)
                for (const auto &v : original)
                    check(part.castsShadow == (v.id != 24 && v.id != 30),
                          "Cutout mixed with opaque reflection or shadow geometry");
            if (part.glazed) {
                ++glazed;
                check(arcade && !part.castsShadow && !original.empty(), "Glass pass outside covered arcades");
                for (auto &v : original)
                    check(v.id == 24 && v.params == 242, "Metalwork lost its depth behind an arcade pane");
            }
            for (auto &v : original)
                if (page.layer == 3 && !v.id)
                    v.params = 255;
            check(!span.count ||
                      !std::memcmp(data.data() + cursor, original.data(), span.count * sizeof(QuayVertex)),
                  "Block packing changed vertices");
            cursor += span.count;
            auto fan = part.distant;
            const auto &block = map.metro.blocks[part.block];
            const auto occluder = part.mirrorOccluder;
            if (paris && part.block == 2093)
                check(occluder.first == span.first + 2746 * 3 && occluder.count == 6134 * 3,
                      "Missing or shifted dry wall at Pont Neuf");
            if (occluder.count) {
                ++mirrorOccluders;
                check(paris && page.layer <= 1 && !page.detail && !part.glazed && part.castsShadow &&
                          !original.empty() && page.radius(F(0)) * .62f >= 180.f,
                      "Unsafe reflected depth block");
                check(occluder.first >= span.first && occluder.first % 3 == 0 && occluder.count % 3 == 0 &&
                          occluder.first + occluder.count <= span.first + span.count,
                      "Reflected depth outside the original triangles");
                if (block.lo.y <= .1f)
                    check(page.layer == 0 && occluder.count >= 256 * 3,
                          "Unexpected partial reflection depth block");
                else
                    check(occluder.first == span.first && occluder.count == span.count,
                          "Truncated dry reflection depth block");
                // data is the actual post-pack triangle stream, expanded
                // through the index buffer when the page is indexed.
                for (unsigned j = occluder.first; j < occluder.first + occluder.count; ++j) {
                    const auto &v = data.at(j);
                    const unsigned id = v.id & 63;
                    check(v.p.y > .1f && id != 24 && id != 30 && id != panorama::material &&
                              id != panorama::blockMaterial, "Moving or clipped reflection occluder");
                }
            }
            if (paris && page.layer == 0 && block.lo.y <= .01f) {
                ++wet;
                check(!fan.count, "Changed a riverbank");
            }
            if (fan.count) {
                ++simplified;
                check(paris && page.layer == 0 && block.lo.y > .01f && block.hi.y - block.lo.y <= 16.f &&
                          fan.first >= data.size() && fan.count < span.count && fan.count % 3 == 0,
                      "Invalid terrain proxy");
                auto point = [&](unsigned i) { return decoder.data.at(decoder.cache.indices.at(i)).p; };
                double area = 0.;
                for (unsigned i = fan.first; i < fan.first + fan.count; i += 3) {
                    F a = point(i), b = point(i + 1), c = point(i + 2);
                    double twice = glm::cross(b - a, c - a).y;
                    check(twice > 0 && c == point(i + 3 == fan.first + fan.count ? fan.first + 1 : i + 4),
                          "Distant terrain winding or seam");
                    area += .5 * twice;
                }
                check(abs(area - 128 * 128) < .001, "Incomplete distant terrain");
                for (auto &v : original) {
                    F p = v.p;
                    if (p.x != block.lo.x && p.x != block.hi.x && p.z != block.lo.z && p.z != block.hi.z)
                        continue;
                    bool found = false;
                    for (unsigned i = fan.first + 1; i < fan.first + fan.count; i += 3)
                        found |= point(i) == p;
                    check(found, "Lost ground edge vertex");
                }
            }
        }
        check(cursor == data.size(), "Truncated page");
        decoded[page.layer] = true;
    }
    check(paris == (bankVertices > 0), "Missing or unexpected Seine terrain blend");
    check(paris ? mirrorOccluders > 0 : !mirrorOccluders, "Missing or unexpected mirror occluders");
    check(paris ? glazed >= 28 : !glazed, "Missing arcade panels or glazing leaked outside Paris");
    check(std::find(used.begin(), used.end(), 0) == used.end(), "Missing district");
    check(std::all_of(decoded.begin(), decoded.end(), [](bool ok) { return ok; }), "Missing layer");
    if (paris) {
        check(simplified && wet, "Missing distant terrain or river coverage");
        check(tunnelRoad == 404 * 6 && tunnelSoffit == tunnelRoad && murals > 0, "Incomplete Tuileries strips");
        galleryMask::checkRows(map.metro.rivoliGalleries());
        check(sills == 181 * 2 && plinths == 189 * 8 && rails == 181 * 6,
              "Missing or duplicate Rivoli sill, rail or stone panel");
        std::cout << "Rivoli · " << sills / 2 << " seuils, " << plinths / 2 << " faces de socles\n";
        auto tagged = map.vertices;
        city::markMonuments(tagged);
        unsigned marked = 0;
        for (size_t i = 0; i < tagged.size(); ++i) {
            const auto &v = map.vertices[i];
            check(v.id < 64, "Monument bit already in use");
            const bool material = v.params && v.params <= 198;
            check(tagged[i].id == v.id + (material ? 64 : 0), "Monument tag mismatch");
            marked += material;
        }
        check(marked > 0, "Blank landmark data");
        auto cells = map.cells;
        // Use the very same resident copy as the renderer, before it
        // sets the per-vertex monument bit or trims duplicate faces.
        tagged = map.vertices;
        check(notre_dame::install(tagged, cells), "Notre-Dame carvings absent from the real map");
        const auto extra = tagged.size() - map.vertices.size();
        check(extra > 0 && extra <= notre_dame::capacity && extra % 3 == 0, "Invalid relief size");
        for (size_t i = 0; i < cells.size(); ++i) {
            const auto &old = map.cells[i], &now = cells[i];
            check(old.levels[0] == now.levels[0] && now.proxy + now.levels[0] <= tagged.size() &&
                      !std::memcmp(&tagged[now.proxy], &map.vertices[old.proxy], now.levels[0] * sizeof(QuayVertex)),
                  "Changed distant landmark");
            check(now.first + now.levels[3] <= tagged.size(), "Monument outside graphics copy");
            if (i != 17)
                check(old.levels == now.levels &&
                          !std::memcmp(&tagged[now.first], &map.vertices[old.first], now.levels[3] * sizeof(QuayVertex)),
                      "Neighbouring monument changed");
        }
        check(!notre_dame::install(tagged, cells), "Duplicate sculptures");
        city::markMonuments(tagged);
        gpu::cleanCore(tagged, cells, true);
        unsigned decks = 0, iena = 0;
        for (const auto &s : cells) {
            const auto arch = city::Arch::collect(tagged, s);
            auto verify = [&](unsigned first, unsigned count, unsigned limit) {
                check(!(count % 3) && count <= limit, "Broken stone triangle or wrong LOD");
                for (unsigned j = 0; j < count; ++j) {
                    const auto &v = tagged[first + j];
                    check(v.p.y > .1f && (v.id == 8 || v.id == 72), "Unsafe arch depth");
                }
            };
            verify(s.first, arch.full, s.levels[1]);
            verify(s.proxy, arch.proxy, s.levels[0]);
            if (!arch.full)
                continue;
            ++decks;
            check(!arch.nearby(s, s.hi + F(195.f)), "Proxy used in depth pass");
            if (arch.nearby(s, F(167, 3, -337)) && arch.full > 3 * 15000 && arch.proxy > 3 * 2500) {
                ++iena;
                std::cout << "Iéna · " << arch.full / 3 << "/" << s.levels[1] / 3
                          << " opaque triangles, proxy " << arch.proxy / 3 << "/" << s.levels[0] / 3 << '\n';
            }
        }
        check(iena > 0 && decks >= iena, "No opaque span over the Seine at Iena");
    }
    std::cout << (paris ? "Paris" : "Perth") << " · " << used.size() << " blocs, " << pages.size()
              << " pages\n";
    decoder.submit(pages.front()); // Exit during a prefetch, with no pending GPU work.
}

static void forecastUpload() {
    using Upload = city::ForecastUpload;
    constexpr size_t span = 3 * sizeof(QuayVertex);
    std::array<uint8_t, span> vertices{};
    vertices[0] = 17;
    vertices.back() = 239;
    const uint16_t indices[]{2, 0, 1};
    std::array<uint8_t, span + sizeof indices + 1> bytes;
    bytes.fill(73);
    const Upload indexed{span, sizeof indices};
    check(indexed.fits() && Upload{Upload::capacity, 0}.fits() &&
              !Upload{0, sizeof indices}.fits() && !Upload{Upload::capacity, 2}.fits() &&
              !Upload{Upload::capacity + 1, 0}.fits(), "Forecast buffer size guard");
    indexed.write(bytes.data(), vertices.data(), indices);
    check(!std::memcmp(vertices.data(), bytes.data(), span) &&
              !std::memcmp(indices, bytes.data() + span, sizeof indices) && bytes.back() == 73,
          "Forecast vertex and index offsets");
    bytes.fill(73);
    Upload{span, 0}.write(bytes.data(), vertices.data(), nullptr);
    check(bytes[span - 1] == 239 && bytes[span] == 73, "Unindexed forecast page");
}

int main(int argc, char **argv) {
    forecastUpload();
    if (argc == 2 && std::string_view(argv[1]) == "--vegetation") {
        alpineVegetation();
        vegetation(true);
        vegetation(false);
        return 0;
    }
    fixedMurals();
    prediction();
    visibility();
    alpineVegetation();
    reflection();
    archive(true);
    archive(false);
    vegetation(true);
    vegetation(false);
}
