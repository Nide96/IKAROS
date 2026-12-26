// CPU only. Exercise the Embree integrator independently of any graphics device.
#include "../tools/arcade_light.hpp"
#include "gpu/lighting.hpp"
#include "water_motion.hpp"
#include <string_view>

using namespace ik;
namespace local = ik::gpu::local;
namespace bake = local::bake;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void sampling() {
    const bake::Directions rays;
    for (F n : {F(0, 1, 0), F(1, 0, 0), F(0, 0, -1), F(.6f, .8f, 0), F(0, -.8f, .6f)}) {
        F mean{};
        for (const auto &path : rays.paths) {
            F d = bake::skyDirection(n, path.disc);
            check(std::abs(glm::length(d) - 1.f) < 1.e-5f && d.y >= -1.e-5f && glm::dot(n, d) >= -1.e-5f,
                  "Secondary ray escaped the visible sky hemisphere");
            mean += d;
        }
        mean /= float(rays.paths.size());
        if (n.y == 1.f)
            check(std::abs(mean.y - 2.f / 3.f) < .02f, "Cosine-weighted sky sampling");
        if (n.y == 0.f)
            check(std::abs(mean.y - 4.f / float(3 * pi)) < .025f, "Clipped cosine-weighted sky sampling");
    }
}

static void arcadeLights() {
    const local::Volume v{"test", 1, {0, 0, 0}, {.6f, .8f}, F(.4f), 5, 5, 5};
    bake::Scene open({});
    const F a(-8, 1, -8), b(-8, 1, 8), c(8, 1, 8), d(8, 1, -8);
    bake::Scene shelter({{a, b, c, F(0)}, {a, c, d, F(0)}});
    bake::ArcadeLights fixture, roof;
    fixture.add({-.3, 2, -.3}, {.3, 2, -.3}, {0, 2, .6}, F(1, .8, .5), false);
    roof.add({-3, 3, -3}, {3, 3, -3}, {0, 3, 6}, F(1), true);
    auto run = [&](const auto &sources, const auto &scene, unsigned workers) {
        std::vector<uint8_t> data(v.bytes());
        sources.apply(scene, v, data, workers);
        return data;
    };
    auto warm = run(fixture, open, 1), sky = run(roof, open, 1);
    auto k = v.index(2, 2, 2, 2);
    check(warm[k] > warm[k + 1] && warm[k + 1] > warm[k + 2] && !warm[k + 3],
          "Fitting tint or sky visibility");
    check(sky[k] > 0 && sky[k + 2] >= sky[k] && !sky[k + 3], "Glazed roof diffuse light");
    check(run(fixture, open, 8) == warm && run(roof, open, 8) == sky, "Arcade lighting varies with workers");
    check(!run(fixture, shelter, 2)[k] && !run(roof, shelter, 2)[k], "Arcade light crossed an opaque slab");
    check(open.clear({}, F(0, 2, 0)) && shelter.clear({}, F(0, .5, 0)), "Finite shadow rays");
}

static void planes() {
    // At y=+/-0.1 all sampled rays crossing the sheet reach it within 64 m.
    const local::Volume v{"test", 1, {0, 0, 0}, {.6f, .8f}, {.2f, .2f, .2f}, 5, 2, 4};
    const auto empty = bake::integrate(bake::Scene({}), v, 1);
    for (unsigned face = 0; face < 6; ++face) {
        size_t k = v.index(face, 2, 1, 2);
        int expected = face == 2 ? 255 : face == 3 ? 0 : 128;
        check(!empty[k] && !empty[k + 1] && !empty[k + 2] && std::abs(int(empty[k + 3]) - expected) <= 1,
              "Open sky transfer");
    }

    F tint(.6f, .4f, .2f);
    F a(-80, 0, -80), b(80, 0, -80), c(80, 0, 80), d(-80, 0, 80);
    // Opposite winding on either side of the shared edge.
    const bake::Scene floor({{a, b, c, tint}, {a, d, c, tint}});
    const auto one = bake::integrate(floor, v, 1);
    check(one == bake::integrate(floor, v, 6), "Local illumination depends on thread count");
    for (unsigned x = 0; x < v.nx; ++x)
        for (unsigned z = 0; z < v.nz; ++z) {
            auto up = v.index(2, x, 1, z), down = v.index(3, x, 1, z), below = v.index(2, x, 0, z);
            check(one[up + 3] == 255 && !one[down + 3] && !one[below + 3], "Sky leaked through thin sheet");
            for (int channel = 0; channel < 3; ++channel)
                check(!one[up + channel] && !one[below + channel] &&
                          std::abs(one[down + channel] - 255.f * tint[channel]) < 1.f,
                      "Incorrect colour, normalization or underside bounce");
        }
    // A tall wall faces the probe along -X. Grid X is rotated in world space.
    const F offset(.1f, 0, 0);
    auto wall = [&](F p) { return offset + F(p.y, p.x, p.z); };
    const bake::Scene side({{wall(a), wall(b), wall(c), tint}, {wall(a), wall(d), wall(c), tint}});
    const local::Volume origin{"wall", 1, {0, 0, 0}, {0, 1}, F(.25f), 1, 1, 1};
    const auto transfer = bake::integrate(side, origin, 1);
    check(transfer[3] < 2 && std::abs(transfer[0] - 127.5f * tint.r) < 1.f && transfer[4] == 0 &&
              std::abs(transfer[7] - 128) <= 1,
          "Grid rotation changed world-space lobes");
    // Surround the probe with a light floor and a close opaque ceiling.
    // Rays must check the second segment before adding the floor colour.
    const F shift(0.f, .2f, 0.f);
    const bake::Scene covered({{a, b, c, tint},
                               {a, d, c, tint},
                               {a + shift, b + shift, c + shift, tint},
                               {a + shift, d + shift, c + shift, tint}});
    const auto dark = bake::integrate(covered, v, 2);
    size_t i = v.index(3, 0, 1, 0);
    check(dark[i] < 2 && dark[i + 1] < 2 && dark[i + 2] < 2, "Unoccluded secondary path");
}

// Trilinear readback at fixed world-space landmarks independent of grid spacing.
static void landmarks(const std::filesystem::path &dir) {
    for (const auto &v : local::volumes) {
        auto data = local::read(dir / (std::string(v.name) + ".ikz"), v);
        check(data.size() == v.bytes(), "Missing or stale local light");
        auto at = [&](F p, unsigned face) {
            F q = (v.coordinates(p) + v.halfSize()) / v.pitch;
            F f = glm::fract(q);
            check(glm::all(glm::greaterThanEqual(q, F(0))) &&
                      glm::all(glm::lessThan(q, v.dimensions() - 1.f)),
                  "Test surface outside local volume");
            glm::vec4 value{};
            for (unsigned i = 0; i < 8; ++i) {
                unsigned dx = i & 1, dy = i >> 1 & 1, dz = i >> 2;
                size_t k = v.index(face, unsigned(q.x) + dx, unsigned(q.y) + dy, unsigned(q.z) + dz);
                float w = (dx ? f.x : 1 - f.x) * (dy ? f.y : 1 - f.y) * (dz ? f.z : 1 - f.z);
                value += w * glm::vec4(data[k], data[k + 1], data[k + 2], data[k + 3]);
            }
            return value / 255.f;
        };
        // Follow the same two-lane circuits as the walking actors, including
        // both half-turns. Apply the in-game normal offset before filtering.
        auto walk = [&](double length, auto position, bool covered) {
            gpu::LightField field;
            check(field.select(v, v.center), "Local receiver volume");
            float previous = 0.f;
            for (unsigned i = 0; .02 * i < length; ++i) {
                F feet = position(.02 * i).point;
                float foot = at(feet + F(0, .07f + field.origin.w, 0), 2).a;
                float head = at(feet + F(0, 1.66f + field.origin.w, 0), 2).a;
                check(covered ? std::max(foot, head) < .3f : std::min(foot, head) > .8f,
                      "Walk sampled opposite side of arcade or bridge");
                check(!i || std::abs(head - previous) < .01f, "Discontinuous light on pedestrian path");
                previous = head;
            }
        };
        // A low receiver inside the opening and one on the adjacent
        // paving. Both must be in the full-strength region of the grid.
        auto contrast = [&](F shade, F open, float minimum, const char *why) {
            for (auto point : {shade, open}) {
                F margin = v.halfSize() - glm::abs(v.coordinates(point));
                check(glm::all(glm::greaterThanEqual(margin, F(1.2f))), "Faded contrast landmark");
            }
            auto sheltered = at(shade, 2), exposed = at(open, 2);
            check(sheltered.a + minimum < exposed.a && exposed.r > .01f, why);
        };
        std::string_view name(v.name);
        if (name == "rivoli") {
            auto station = [&](float distance, float y, float side, unsigned face = 2) {
                F p = F(2895.365f, y, -858.602f) + distance * F(-.89396337f, 0, -.44814004f) +
                      side * F(.44814004f, 0, -.89396337f);
                return at(p, face);
            };
            auto road = station(36, 6.8f, -6), floor = station(36, 6.8f, 0), sill = station(36, 6.8f, 1);
            auto vault = station(36, 12.6f, 0, 3);
            check(road.a > floor.a + .25f && floor.a > .04f && sill.a < .2f, "Rivoli threshold");
            check(!vault.a && vault.r > .01f && vault.r > vault.b, "Missing vault bounce");
            check(station(35.2f, 7, -1.1f).a + .08f < station(36.8f, 7, -1.1f).a, "Rivoli pillar");
            const auto &arcades = paris_walk::courses[0];
            walk(
                2 * (arcades.length + pi * arcades.radius),
                [&](double s) { return paris_walk::locate(arcades, float(s)); }, true);
        } else if (name == "halles") {
            auto terrace = [&](float d) {
                return at(F(4026.666f, 9.1f, -445.524f) + d * F(-.19383282f, 0, .98103458f), 2);
            };
            check(terrace(.45f).a + .12f < terrace(3).a, "Missing shop awning");
        } else if (name == "bretagne") {
            auto stall = at({5298.343f, 10.25f, -643.709f}, 2);
            auto street = at({5300.18f, 10.25f, -646.08f}, 2);
            check(stall.a + .25f < street.a, "Missing market awning");
        } else if (name == "thorigny") {
            check(at({5329.561f, 10.f, -262.349f}, 2).a + .23f < at({5324.132f, 10.f, -266.786f}, 2).a,
                  "Picasso entrance and forecourt have the same exposure");
        } else if (name == "sevigne") {
            check(at({5348.704f, 8.35f, 17.696f}, 2).a + .20f < at({5342.41f, 8.35f, 14.634f}, 2).a,
                  "Carnavalet passage should shield the paving");
        } else if (name == "rosiers") {
            auto paving = at({5056.17f, 9.30f, -29.42f}, 2);
            check(paving.a > .04f && paving.a < .34f && paving.r > .01f, "Narrow street or diffuse bounce missing");
        } else if (name == "sully") {
            auto court = at({5418.062f, 8.79f, 299.624f}, 2);
            check(at({5411.305f, 8.79f, 314.127f}, 2).a + .21f < court.a &&
                      at({5427.775f, 8.79f, 278.776f}, 2).a + .21f < court.a,
                  "Sully carriage openings need independent sky occlusion");
        } else if (name == "sens") {
            contrast({5075.670f, 8.48f, 422.470f}, {5066.400f, 8.48f, 417.800f}, .14f,
                     "Sens vaulted gate and court");
        } else if (name == "beauvais") {
            contrast({5021.637f, 10.46f, 209.445f}, {5020.210f, 10.46f, 221.360f}, .16f,
                     "Beauvais vestibule and court");
        } else if (name == "village") {
            contrast({5198.893f, 9.33f, 413.596f}, {5206.714f, 9.33f, 418.051f}, .22f,
                     "Timber passage from Jardins-Saint-Paul");
            contrast({5236.829f, 8.31f, 435.896f}, {5228.139f, 8.31f, 430.946f}, .17f,
                     "Central passage to Saint-Paul");
            contrast({5177.921f, 9.07f, 446.372f}, {5186.610f, 9.07f, 451.322f}, .2f,
                     "Rabelais entrance arch");
            contrast({5215.623f, 8.23f, 465.040f}, {5208.456f, 8.23f, 459.439f}, .2f,
                     "Rabelais east passage");
        } else if (name == "eginhard") {
            F porch(5284.002f, 8.78f, 364.099f);
            contrast(porch, {5291.291f, 8.78f, 367.397f}, .23f, "Éginhard street entrance");
            contrast(porch, {5274.891f, 8.78f, 359.977f}, .09f, "Éginhard inner lane");
        } else if (name == "morland") {
            contrast({5369.112f, 8.37f, 810.908f}, {5375.283f, 8.37f, 805.817f}, .26f,
                     "Morland boulevard colonnade");
            contrast({5338.257f, 8.37f, 836.363f}, {5356.770f, 8.37f, 821.090f}, .2f,
                     "Morland tower and garden");
            contrast({5298.145f, 8.37f, 869.455f}, {5285.803f, 8.37f, 879.637f}, .34f,
                     "Morland river portal");
        } else if (name == "megisserie") {
            contrast({4059.146f, 9.27f, -78.737f}, {4057.981f, 9.27f, -75.918f}, .27f,
                     "Quai de la Mégisserie awning");
        } else if (name == "forum") {
            // The Canopée already cuts out most sky. The new ceilings further
            // shade each checkout compared with the aisle on the same axis.
            const F u(.94215286f, 0, .33518351f), side(-u.z, 0, u.x);
            for (int i = 0; i < 7; ++i) {
                F p = F(4146.f, 2.2f, -545.5f) + (-12.7f + (i + .5f) * 37.4f / 7) * side;
                auto till = at(p + 65.2f * u, 2), aisle = at(p + 53.f * u, 2);
                check(till.a < .025f && aisle.a > till.a + .003f, "Forum checkout sky visibility");
            }
        } else if (name == "quay") {
            check(at({61, 4.7f, -84}, 2).a < .1f && at({61, 6.2f, -84}, 2).a > .75f,
                  "Bridge deck and underpass mixed");
            const auto &bridge = perth_life::walks[0];
            walk(bridge.path.length(), [&](double s) { return bridge.at(s); }, false);
        } else if (name == "chalet") {
            auto end = at({21.5f, 1.7f, -87.5f}, 2), eave = at({24.f, 1.7f, -87.5f}, 2);
            check(end.a > eave.a + .2f && eave.r > eave.b, "Chalet eave and wood bounce");
        }
        std::cout << name << " • " << data.size() << " bytes checked\n";
    }
}

int main(int argc, char **argv) {
    sampling();
    planes();
    arcadeLights();
    if (argc > 1)
        landmarks(argv[1]);
}
