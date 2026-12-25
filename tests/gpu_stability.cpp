#include "gpu/alpine_scene.hpp"
#include "gpu/city.hpp"
#include "gpu/flight_stability.hpp"
#include <map>
using namespace ik;
using namespace ik::gpu;

static void check(bool result, const char *why) {
    if (!result)
        throw std::runtime_error(why);
}

static void triangles() {
    QuayVertex a{}, b{}, c{};
    a.p = F(0);
    b.p = X;
    c.p = Z;
    QuayVertex painted = a;
    painted.uv[1] = 7;
    std::vector<QuayVertex> data{a, b, c, c, a, b, painted, b, c, a, b, c, a, c, b};
    surfaces::Filter filter;
    auto kept = filter.triangles(data.data(), unsigned(data.size()));
    check(kept == 12 && filter.total.duplicates == 1 && filter.total.conflicts == 3,
          "UVs, winding or conflicting finishes misclassified");
    check(data[3].uv[1] == 7 && data[6].uv[1] == 0 && data[10].p == Z, "Surface ordering");
    data = {a, b, c, a, b, c, a, b, c, a, c, b, b, c, a};
    std::vector<Sector> cells(1);
    auto &cell = cells.front();
    cell.levels = {6, 9, 12, 15};
    auto stats = cleanCore(data, cells, false);
    check(stats.duplicates == 1 && cell.levels == std::array<unsigned, 4>{3, 6, 9, 12} && data[6].p == a.p &&
              data[7].p == Z && data[9].p == X,
          "Perth LOD prefixes");
    data = {a, b, c, a, b, c, a, b, c};
    cell.levels = {3, 6, 6, 6};
    cell.proxy = 6;
    stats = cleanCore(data, cells, true);
    check(stats.duplicates == 1 && cell.levels == std::array<unsigned, 4>{3, 3, 3, 3} && cell.proxy == 6,
          "Paris proxy independence");
    cell.lo = cell.hi = F(0);
    int8_t level = -1;
    auto levelAt = [&](float d) {
        city::View view(M(1), F(d, 0, 0), false, false);
        return view.resident(cell, true, false, &level).first;
    };
    check(levelAt(880) == 0 && levelAt(910) == 0 && levelAt(947) == 6 && levelAt(890) == 6 &&
              levelAt(840) == 0,
          "Landmark LOD oscillation");
}

static void checkLakeForecast() {
    alpine::Layout map;
    auto mesh = map.build();
    size_t before = mesh.idx.size();
    auto audit = map.clean(mesh);
    check(audit.checked == before / 3 && before == mesh.idx.size() + 3 * audit.duplicates, "Alpine cleanup");
    std::cout << "Alpine • triangles " << audit.checked << " • removed " << audit.duplicates
              << " • conflicts " << audit.conflicts << '\n';
    F eye(8, 4, -72);
    auto view = [&](F p, float yaw) {
        M projection = glm::perspectiveRH_ZO(1.f, 1.6f, 3100.f, .038f);
        return projection * glm::lookAt(p, p + F(sinf(yaw), .08f, -cosf(yaw)), U);
    };
    for (float side : {-1.f, 1.f}) {
        auto vp = [&](F p, float yaw) { return glm::scale(view(p, yaw), F(1, side, 1)); };
        alpine::Candidates ahead;
        ahead.build(map.terrain, vp(eye, 0), eye * F(1, side, 1), X * 10.f);
        check(ahead.terrain.size() < map.terrain.size() && !ahead.covers(vp(eye, 1.f)) &&
                  !ahead.covers(vp(eye + F(200.f), 0.f)),
              "Missing fallback on unexpected turn");
        unsigned matched = 0;
        for (int step = -20; step <= 20; step++) {
            auto m = vp(eye + X * float(step), .0025f * step);
            if (!ahead.covers(m))
                continue;
            auto visible = [&](const std::vector<Patch> *list) {
                std::vector<std::pair<Uint32, Uint32>> ranges;
                map.visible(
                    m, side > 0, true, [&](Uint32 first, Uint32 count) { ranges.emplace_back(first, count); },
                    list);
                return ranges;
            };
            check(visible(nullptr) == visible(&ahead.terrain), "Predicted list clipped visible terrain");
            ++matched;
        }
        check(matched >= 30, "Inadequate prediction coverage");
    }
    alpine::TerrainPrefetch async(map.terrain);
    auto vp = view(eye, 0);
    auto end = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    do {
        async.prepare(vp, eye, X * 3.f);
        if (async.lookup(vp, false))
            break;
        std::this_thread::yield();
    } while (std::chrono::steady_clock::now() < end);
    check(async.hits && async.lookup(glm::scale(vp, F(1, -1, 1)), true) && !async.lookup(view(eye, 2), false),
          "Publication of direct and mirrored terrain");
}

static void motion() {
    using Frame = stability::Frame;
    constexpr int w = 128, h = 80, code = 128;
    const float z = std::exp2(code * (18.f / 255.f) - 5.f);
    auto frame = [&](int t) {
        Frame f;
        f.width = w;
        f.height = h;
        auto &c = f.camera;
        c.time = 1. + t / 60.;
        c.eye = F(t * z * 2.f / h, 0, 0);
        c.direction = -Z;
        c.vertical = U;
        c.vp =
            glm::perspectiveRH_ZO(glm::radians(90.f), 1.6f, 3000.f, .038f) * glm::lookAt(c.eye, c.eye - Z, U);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                f.pixels.push_back({uint8_t(36 + ((x + t) % 8) * 16), code});
        return f;
    };
    auto a = frame(-1), b = frame(0), c = frame(1);
    auto analyse = [&] { return stability::compare(a, b, c, 8, 8, 120, 72); };
    auto m = analyse();
    check(m.samples == 448 && m.tails == 0 && m.residual / m.samples < .01,
          "A moving grating counted as flicker");
    for (auto &p : b.pixels)
        p.y += 10;
    m = analyse();
    check(m.tails == m.samples && std::abs(m.residual / m.samples - 20.) < .01, "Missed temporal impulse");
    for (auto &p : a.pixels)
        p.depth = 1;
    check(!analyse().samples, "Water was counted as a solid object");
    for (auto &p : a.pixels)
        p.depth = 135;
    check(!analyse().samples, "Occluded pixel retained");
    c.camera.viewId = 2;
    try {
        analyse();
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("Missed view change");
}

// Independent screen-ray check. Look up the actual triangle underneath
// each sampled point on a mixed bank, without using the 8 m dry mask.
struct ParisGround {
    const Metro &metro;
    std::map<std::pair<int, int>, unsigned> tiles;
    std::map<unsigned, std::vector<QuayVertex>> saved;
    explicit ParisGround(const Metro &m) : metro(m) {
        for (unsigned i = 0; i < m.blocks.size(); ++i) {
            const auto &b = m.blocks[i];
            if (!b.layer)
                tiles.emplace(std::pair{int(floor(b.lo.x / 128.f)), int(floor(b.lo.z / 128.f))}, i);
        }
    }
    bool dry(F p) {
        auto tile = tiles.find({int(floor(p.x / 128)), int(floor(p.z / 128))});
        if (tile == tiles.end())
            return false;
        unsigned id = tile->second;
        const auto &block = metro.blocks[id];
        if (block.lo.y > .01f && block.hi.x - block.lo.x == 128 && block.hi.z - block.lo.z == 128)
            return true;
        auto &v = saved[id];
        if (v.empty())
            v = metro.load(id);
        auto relative = [p](F q) { return glm::dvec2(double(q.x) - p.x, double(q.z) - p.z); };
        auto cross = [](glm::dvec2 a, glm::dvec2 b) { return a.x * b.y - a.y * b.x; };
        for (size_t i = 0; i + 2 < v.size(); i += 3) {
            const F a = v[i].p, b = v[i + 1].p, c = v[i + 2].p;
            if (std::min({a.y, b.y, c.y}) <= .01f)
                continue;
            double ab = cross(relative(a), relative(b)), bc = cross(relative(b), relative(c)),
                   ca = cross(relative(c), relative(a));
            if (((ab >= 0 && bc >= 0 && ca >= 0) || (ab <= 0 && bc <= 0 && ca <= 0)) &&
                std::abs(ab + bc + ca) > 1.e-12)
                return true;
        }
        return false;
    }
};

// Inspect the whole filter footprint, including pixels on opposite sides
// of a mask-cell boundary. The oracle uses the archived bank triangles.
static void reflectionMask(const Shoreline &coast, ParisGround &ground) {
    using Mask = ReflectionMask;
    constexpr bool little = std::endian::native == std::endian::little;
    unsigned protectedRays = 0;
    for (bool rivoli : {false, true}) {
        Pilot pilot(true, rivoli ? 16 : 0, true, rivoli, true);
        for (int step = 0; step < 16; ++step) {
            pilot.selectCamera(step < 8 ? 1 : 2);
            pilot.route((rivoli ? 26.32 : 28.73) - .22 * step);
            if (step == 1)
                pilot.eye.y = 3.9f;
            float roll = glm::radians(float(step * 45));
            pilot.vertical = glm::rotate(M(1), roll, pilot.dir) * glm::vec4(pilot.vertical, 0);
            if (step == 4) {
                pilot.dir = -U;
                pilot.vertical = Z;
            }
            const F eye = pilot.eye;
            for (auto [w, h] : {std::pair{1920, 1200}, {1728, 1080}, {1344, 840}, {971, 563}, {256, 160}}) {
                M vp = pilot.vpReverse(float(w) / h);
                M rays = glm::inverse(glm::translate(vp, eye));
                float shore = coast.visibleDistance(eye, vp);
                auto base = ReflectionBand::visible(rays, eye.y, shore, h);
                auto band = ReflectionBand::visible(rays, eye.y, shore, h, true);
                Mask mask;
                bool active = mask.build(coast, rays, eye, shore, w, h, band);
                check(band.start >= base.start && band.start < band.end && band.end <= base.end,
                      "Invalid reflection band");
                if (w < 320 || eye.y < 4 || shore > 450)
                    check(!active, "Unnecessary depth mask");
                if (!step && w == 1920) {
                    if (rivoli)
                        check(band.end - band.start < 70 && !active, "Rivoli needs only the far band");
                    else
                        check(active == little, "No dry bank masked on the Seine");
                }
                for (int y = 0; y < h; y += 37)
                    for (int x = 0; x < w; x += 53) {
                        F ray(rays * glm::vec4((2 * x + 1.f) / w - 1.f, 1.f - (2 * y + 1.f) / h, 0, 1));
                        if (ray.y >= 0 || eye.y <= 0 || -eye.y / ray.y > 5900)
                            continue;
                        F delta = ray * (-eye.y / ray.y);
                        if (ground.dry(eye + delta))
                            continue;
                        bool near = glm::length(delta) < 445.f;
                        int dx = 16 + (near ? int(ceilf(.031f * w)) : 0);
                        int dy = 16 + (near ? int(ceilf(.031f * h)) : 0);
                        int top = max(0, y - dy), bottom = min(h - 1, y + dy);
                        check(top >= band.start && bottom < band.end, "Water filtered outside the band");
                        if (!active)
                            continue;
                        ++protectedRays;
                        int left = max(0, x - dx), right = min(w - 1, x + dx);
                        for (int j = top * Mask::rows / h; j <= bottom * Mask::rows / h; ++j)
                            for (int i = left * Mask::cols / w; i <= right * Mask::cols / w; ++i)
                                check(mask.kept[j] & (uint64_t(1) << i), "Water sample hidden by dry bank");
                    }
            }
        }
    }
    check(!little || protectedRays > 1000, "Insufficient wet pixels tested against the mask");
    std::cout << "Seine • rays protected by the mirror mask: " << protectedRays << '\n';
}

// Independent water test against the actual triangle diagonal, including
// the lookup footprint after waves, temporal reprojection and mip filtering.
static void lakeMask(const alpine::Layout &map, const Mesh &mesh) {
    using Mask = ReflectionMask;
    alpine::LakeBanks banks;
    check(!banks.dryBox(F2(0), F2(1)), "Uninitialised lake banks");
    banks.build(mesh);
    check(!banks.dryBox(F2(-513), F2(-510)) && !banks.dryBox(F2(510), F2(512)) &&
              !banks.dryBox(F2(-512), F2(511)) && !banks.dryBox(F2(8), F2(7)),
          "Out-of-bounds or partially submerged rectangle classified dry");
    Pilot pilot(false, 0, true, false, true, true);
    unsigned protectedRays = 0, masks = 0;
    for (int view : {1, 2}) {
        pilot.selectCamera(view);
        for (int i = 0; i < 60; ++i) {
            pilot.route(view == 2 ? 6. + i / 12. : i * .5);
            if (i % 3)
                pilot.vertical = glm::rotate(M(1), float(i * .49), pilot.dir) * glm::vec4(pilot.vertical, 0);
            const F eye = pilot.eye;
            for (auto [w, h] : {std::pair{1920, 1200}, {1728, 1080}, {1344, 840}, {971, 563}}) {
                const M vp = pilot.vpReverse(float(w) / h);
                const M rays = glm::inverse(glm::translate(vp, eye));
                const float reach = map.visibleDistance(eye, vp);
                const auto band = ReflectionBand::visible(rays, eye.y, reach, h);
                Mask mask;
                if (!mask.build(banks, rays, eye, reach, w, h, band))
                    continue;
                ++masks;
                for (int y = 0; y < h; y += 37)
                    for (int x = 0; x < w; x += 53) {
                        F ray(rays * glm::vec4((2 * x + 1.f) / w - 1.f, 1.f - (2 * y + 1.f) / h, 0, 1));
                        if (ray.y >= 0 || -eye.y / ray.y > 3100)
                            continue;
                        const F delta = ray * (-eye.y / ray.y), p = eye + delta;
                        if (abs(p.x) < 2200 && abs(p.z) < 2100 && grassFloor(mesh, p.x, p.z) > .01f)
                            continue;
                        ++protectedRays;
                        check(!banks.dryBox({p.x, p.z}, {p.x, p.z}), "Dry grid covers lake water");
                        const bool near = glm::length(delta) < 445.f;
                        const int dx = 16 + (near ? int(ceilf(.031f * w)) : 0);
                        const int dy = 16 + (near ? int(ceilf(.031f * h)) : 0);
                        const int top = max(0, y - dy), bottom = min(h - 1, y + dy);
                        const int left = max(0, x - dx), right = min(w - 1, x + dx);
                        for (int j = top * Mask::rows / h; j <= bottom * Mask::rows / h; ++j)
                            for (int k = left * Mask::cols / w; k <= right * Mask::cols / w; ++k)
                                check(mask.kept[j] & (uint64_t(1) << k), "Masked a visible lake reflection");
                    }
            }
        }
    }
    if (std::endian::native == std::endian::little)
        check(masks > 20 && protectedRays > 1000, "Insufficient lake mask coverage");
    std::cout << "Lake • protected rays " << protectedRays << " across " << masks << " masks\n";
}

static void waterFrusta() {
    // At every sampled screen point the first possible water surface must
    // be inside the retained rows, including taps on distorted wave crests.
    alpine::Layout map;
    auto mesh = map.build();
    lakeMask(map, mesh);
    unsigned probes = 0;
    ParisGround paris(perthMap(true).metro);
    for (int place = 0; place < 3; place++) {
        const bool alpineMap = place == 2;
        Pilot pilot(place == 0, 0, true, false, true, alpineMap);
        std::optional<Shoreline> coast;
        if (!alpineMap)
            coast.emplace(perthMap(place == 0));
        for (int mode : {1, 2}) {
            pilot.selectCamera(mode);
            for (int step = 0; step < 60; step++) {
                pilot.route(step * .5);
                pilot.vertical =
                    glm::rotate(M(1), float((step % 7 - 3) * .51), pilot.dir) * glm::vec4(pilot.vertical, 0);
                F eye = pilot.eye;
                M vp = pilot.vpReverse(1.6f);
                M rays = glm::inverse(glm::translate(vp, eye));
                float reach = coast ? coast->visibleDistance(eye, vp) : map.visibleDistance(eye, vp);
                auto rows = ReflectionBand::visible(rays, eye.y, reach, 1200);
                auto wet = [&](F p) {
                    if (place == 0)
                        return !paris.dry(p);
                    if (coast)
                        return coast->distance(p) == 0.f;
                    for (auto &tile : map.terrain) {
                        auto d = glm::abs(tile.center - p);
                        if (d.x < tile.extent.x - .05f && d.z < tile.extent.z - .05f)
                            return tile.center.y - tile.extent.y <= .01f;
                    }
                    return true;
                };
                for (int y = 0; y < 1200; y += 43)
                    for (int x = 0; x < 1920; x += 79) {
                        F ray(rays * glm::vec4((x + .5f) / 960.f - 1.f, 1.f - (y + .5f) / 600.f, 0.f, 1.f));
                        if (ray.y >= 0 || eye.y <= 0)
                            continue;
                        F hit = eye - ray * (eye.y / ray.y);
                        if (!wet(hit))
                            continue;
                        ++probes;
                        check(reach <= glm::distance(F2(eye.x, eye.z), F2(hit.x, hit.z)) + .02f,
                              "Shoreline estimate excludes a visible point");
                        check(rows.start <= std::max(0, y - 54) && rows.end > std::min(1199, y + 54),
                              "Water distortion clipped");
                    }
            }
        }
        if (place == 0) {
            reflectionMask(*coast, paris);
            Pilot cinema(true, 0, true, false, true);
            cinema.selectCamera(2);
            int low = 1200, high = 0;
            for (int i = -10; i < 300; ++i) {
                cinema.route(22. + (10 + i) / 60.);
                if (i < 0)
                    continue;
                auto vp = cinema.vpReverse(1.6f);
                auto rays = glm::inverse(glm::translate(vp, cinema.eye));
                auto rows =
                    ReflectionBand::visible(rays, cinema.eye.y, coast->visibleDistance(cinema.eye, vp), 1200);
                low = std::min(low, rows.end - rows.start);
                high = std::max(high, rows.end - rows.start);
            }
            check(high < 300 && low > 0, "Unexpected mirror area on the Seine skyline");
            std::cout << "Seine • mirror range over 300 frames: " << low << " to " << high << " rows\n";
        }
    }
    check(probes > 5000, "Insufficient shoreline coverage");
    std::cout << "Water • visible rays checked: " << probes << '\n';
}

static void districts(bool paris) {
    const auto &map = perthMap(paris);
    auto pages = city::layout(map.metro, true);
    city::Decoder a(map.metro), b(map.metro);
    for (unsigned i = 0; i < 16; i += 2) {
        a.submit(pages[i]);
        b.submit(pages[i + 1]);
        check(a.collect(true) == &pages[i] && b.collect(true) == &pages[i + 1], "Parallel decoder ownership");
        for (unsigned j = i; j <= i + 1; ++j) {
            city::Page reference = pages[j];
            city::IndexCache cache;
            std::vector<QuayVertex> data;
            reference.decode(map.metro, data);
            reference.pack(map.metro, data, cache);
            auto &worker = j == i ? a : b;
            check(data.size() == worker.data.size() &&
                      (data.empty() ||
                       !std::memcmp(data.data(), worker.data.data(), sizeof(QuayVertex) * data.size())) &&
                      cache.indices == worker.cache.indices,
                  "Parallel geometry differs");
        }
    }
}

int main() {
    triangles();
    motion();
    checkLakeForecast();
    waterFrusta();
    districts(true);
    districts(false);
    std::cout << "Stability • geometry, TAA probe, trajectory and two decoders OK\n";
}
