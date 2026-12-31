// CPU only. Exercise the reflection footprint with the real flight controller
// and lens, independently of the mask implementation and the GPU driver.
#include "gpu/endurance_flight.hpp"
#include "gpu/budget.hpp"
#include "launch_settings.hpp"
#include "gpu/reflection.hpp"
#include <iostream>

using namespace ik;
using namespace ik::gpu;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void sample(const Pilot &p, const Shoreline &coast, int w, int h) {
    const auto vp = p.vpReverse(float(w) / h);
    const F eye = p.eye;
    const auto rays = glm::inverse(glm::translate(vp, eye));
    const auto distance = coast.visibleDistance(eye, vp);
    const auto band = ReflectionBand::visible(rays, eye.y, distance, h, true);
    check(distance > ReflectionBand::waveRange, "The distant-water regression pose moved");
    const DistantWater cone(rays, eye, distance, w, h);
    ReflectionMask mask;
    const bool active = mask.distant(cone, rays, h, band);
    if (std::endian::native == std::endian::little && band.end - band.start > h / 2)
        check(active, "No dry pixels rejected during a bank");
    auto masked = cone;
    const auto mirrorVP = glm::scale(vp, F(1, -1, 1));
    if (active)
        masked.horizon = mask.horizonPlane(rays, mirrorVP, w, h);
    const F camera(eye.x, -eye.y, eye.z);
    const Bounds nearby{eye - F(5), eye + F(5)};
    check(!cone.visible(nearby), "Building above the reflection cone submitted");
    auto direction = [&](int x, int y) {
        return F(rays * glm::vec4((2 * x + 1.f) / w - 1.f, 1.f - (2 * y + 1.f) / h, 0.f, 1.f));
    };
    unsigned probes = 0;
    for (int y = 0; y < h; y += 11)
        for (int x = 0; x < w; x += 13) {
            F ray = direction(x, y);
            if (ray.y >= 0)
                continue;
            const float depth = -eye.y / ray.y;
            if (depth > 5900.f || depth * glm::length(F2(ray.x, ray.z)) < distance)
                continue;
            // Deliberately assume *every* point beyond the nearest possible
            // shore could be water, even when hidden behind real buildings.
            constexpr int pad = ReflectionBand::support;
            for (int dx : {-pad, 0, pad})
                for (int dy : {-pad, 0, pad}) {
                    int i = std::clamp(x + dx, 0, w - 1), j = std::clamp(y + dy, 0, h - 1);
                    check(j >= band.start && j < band.end, "Wet tap outside reflection rows");
                    if (active)
                        check(mask.kept[j * mask.rows / h] & (uint64_t(1) << (i * mask.cols / w)),
                              "Wet tap rejected near a tile edge");
                    F d = direction(i, j);
                    d.y = -d.y;
                    for (float t : {depth, min(5900.f, depth + 350.f)}) {
                        const F q = camera + t * d;
                        if (q.y < -.005f)
                            continue;
                        check(cone.visible({q, q}) && cone.visible({q - F(48, 9, 6), q + F(3, 5, 70)}),
                              "Visible reflection geometry culled");
                        check(masked.reachesMask({q,q}) && masked.reachesMask({q-F(3),q+F(2)}),
                              "Visible reflection geometry below masked horizon");
                        ++probes;
                    }
                }
        }
    check(probes > 20, "No shoreline rays in the regression pose");
    std::cout << w << "x" << h << " • " << probes << " filtered positions, mask " << active << '\n';
}

static void lowBanks(int w, int h) {
    constexpr float alt = 2.61f;
    int clipped = 0;
    const int dx = int(ceilf(ReflectionBand::distortion * w)) + ReflectionBand::support;
    const int dy = int(ceilf(ReflectionBand::distortion * h)) + ReflectionBand::support;
    for (float roll : {-145.f, -90.f, -36.f, -11.f, 0.f, 19.f, 45.f, 73.f, 90.f, 168.f})
        for (float pitch : {-50.f, -12.f, 0.f, 24.f, 52.f}) {
            M rays = glm::rotate(M(1), glm::radians(pitch), F(1, 0, 0)) *
                     glm::rotate(M(1), glm::radians(roll), F(0, 0, 1));
            rays[3] = -rays[2];
            rays[0] *= float(w) / h;
            const auto band = ReflectionBand::visible(rays, alt, 0.f, h, true);
            ReflectionMask mask;
            if (!mask.banked(rays, alt, w, h, band))
                continue;
            check(roll != 0.f, "Unnecessary depth mask in level flight");
            ++clipped;
            for (int y = 0; y < h; y += 7)
                for (int x = 0; x < w; x += 7) {
                    if ((rays * glm::vec4((2*x+1.f)/w-1.f, 1.f-(2*y+1.f)/h, 0, 1)).y >= 0)
                        continue;
                    for (int u : {-dx, 0, dx})
                        for (int v : {-dy, 0, dy}) {
                            int i = std::clamp(x + u, 0, w - 1), j = std::clamp(y + v, 0, h - 1);
                            check(mask.kept[j * mask.rows / h] & (uint64_t(1) << (i * mask.cols / w)),
                                  "Low bank cuts a wave or its filter footprint");
                        }
                }
        }
    if (std::endian::native == std::endian::little)
        check(clipped >= 12, "Banked low-altitude mask not exercised");
}

static void tiltedMask() {
    // The bounds include every point in each set cell, even at grazing
    // angles, regardless of how its bit was classified during a flight.
    ReflectionMask mask;
    DistantWater water;
    const F origin(4250.f, -20.f, 423.f);
    unsigned rejected = 0;
    for (float roll : {-162.f, -90.f, -34.f, 0.f, 41.f, 90.f, 144.f}) {
        const M camera = glm::rotate(M(1), glm::radians(roll), F(0,0,1));
        const M rays = glm::scale(camera, F(1.6f,1,1));
        const M clip = glm::inverse(rays) * glm::translate(M(1), -origin);
        mask.kept.fill(0);
        mask.kept[8] = (uint64_t(1) << 6) | (uint64_t(1) << 53);
        mask.kept[25] = uint64_t(1) << 30;
        water.horizon = mask.horizonPlane(rays, clip, 2112, 1320);
        for (int i=0; i<mask.cols; ++i)
            for (int j=0; j<mask.rows; ++j) {
                for (int u : {i, i+1})
                    for (int v : {j, j+1}) {
                        const F q = origin + F(rays * glm::vec4(2.f*u/mask.cols-1, 1-2.f*v/mask.rows, 0, 1));
                        if (mask.kept[j] & (uint64_t(1) << i))
                            check(water.reachesMask({q,q}), "Protected corner clipped during roll");
                        else
                            rejected += !water.reachesMask({q,q});
                    }
            }
    }
    check(rejected > 0, "Mask rejected no occluded boxes");
}

// The Clignancourt strip is streamed on the building layer. Looking south
// used to bypass the entire shoreline index and render a half-screen mirror.
static void northParis(const Shoreline &coast) {
    const auto &blocks = perthMap(true).metro.blocks;
    check(std::count_if(blocks.begin(), blocks.end(), Metro::northGround) == 216,
          "Unexpected northern terrain coverage");
    const auto tile = *std::find_if(blocks.begin(), blocks.end(), Metro::northGround);
    auto impostor = tile;
    impostor.overlayArea = 0;
    check(!Metro::northGround(impostor), "An unrelated building was treated as ground");
    impostor = tile;
    impostor.hi.z -= 1.f;
    check(!Metro::northGround(impostor), "A partial block was treated as a full terrain tile");
    Pilot p(true, 0, false, false, true, false, true);
    p.dir = F(0, -1, 0);
    p.vertical = F(0, 0, -1);
    p.fov = 76.f;
    for (F at : {F(1535, 28, -4400), F(6144, 28, -4400), F(4000, 30, -4865)}) {
        p.eye = at;
        check(!coast.distance(at) && !coast.visibleDistance(at, p.vpReverse(1.6f)),
              "Extrapolated over the survey edge");
        check(!coast.dryBox(F2(at.x, at.z), F2(at.x, at.z)), "Missing survey cell marked dry");
    }
    check(coast.dryBox({4120, -4104}, {4130, -4088}), "Seam at the old survey edge");
    check(!coast.dryBox({3968, -4608}, {4095, -4481}), "Station stairwell lost its conservative mask");
    check(!coast.visibleDistance(F(4100, 0, -4200), M(1)), "Clipping below the water plane");
    struct Street {
        F eye, target;
    };
    p.vertical = F(up);
    for (auto v : {Street{{4127.006, 30.7, -4198.358}, {4118.864, 27.6, -4175.782}},
                   Street{{3504.049, 33.7, -4190.469}, {3493.424, 30.6, -4168.95}},
                   Street{{4080, 89, -4472}, {4015, 40, -3790}}}) {
        p.eye = v.eye;
        p.dir = glm::normalize(v.target - p.eye);
        const auto vp = p.vpReverse(1.6f);
        const auto rays = glm::inverse(glm::translate(vp, p.eye));
        const auto distance = coast.visibleDistance(p.eye, vp);
        const auto before = ReflectionBand::visible(rays, p.eye.y, 0.f, 1320, true);
        const auto after = ReflectionBand::visible(rays, p.eye.y, distance, 1320, true);
        check(distance > 1500.f && distance < 1980.f, "Inland north ground range");
        check(after.end > after.start && 5 * (after.end - after.start) < before.end - before.start,
              "False river pass in northern Paris");
        std::cout << "North • x=" << p.eye.x << " mirror rows " << before.end - before.start
                  << " -> " << after.end - after.start << " of 1320, clearance " << distance << " m\n";
    }
}

int main() {
    tiltedMask();
    lowBanks(2112, 1320);
    lowBanks(971, 563);
    ReflectionMask mask;
    for (auto off : {DistantWater{}, DistantWater(M(1), F(20), 450, 2112, 1320),
                     DistantWater(M(1), F(3), 980, 2112, 1320), DistantWater(M(1), F(20), 980, 256, 160)})
        check(off.visible({F(0), F(1)}) && !mask.distant(off, M(1), 1320, {0, 1320}),
              "Near, small or unknown view was clipped");
    const Shoreline coast(perthMap(true));
    northParis(coast);
    for (const auto &r : endurance::routes) {
        const bool street = r.site == endurance::RivoliStreet;
        if (!street && r.site != endurance::Parvis)
            continue;
        Pilot p(true, r.pad, false, street, true, false, true);
        long_flight::Runner run(p, r);
        run.advance(p, street ? 30438 : 19517); // 63.4125 s and 40.6604 s, at 480 Hz
        const auto initial = p.vertical;
        for (float roll : {0.f, 60.f, 90.f, 180.f, 270.f}) {
            p.vertical = glm::rotate(M(1), glm::radians(roll), p.dir) * glm::vec4(initial, 0);
            for (auto id : {LaunchSettings::Extreme110, LaunchSettings::Extreme125, LaunchSettings::Extreme150}) {
                LaunchSettings config;
                config.vkQuality = id;
                auto quality = Budget::preset(static_cast<Budget::Profile>(config.cinemaScale()));
                quality.pitchSweep(true, 760.f);
                quality.observe(47.);
                const int scale = quality.scale(true);
                check(quality.cinematic() && scale == config.cinemaScale() && scale == quality.scale(false) &&
                          quality.sweep == 0.f && !quality.waitNs(0, 1),
                      "Extreme profiles must keep a full reflection regardless of frame time");
                const int w = int(Budget::Resolution::extent(1920, scale));
                const int h = int(Budget::Resolution::extent(1200, scale));
                sample(p, coast, w, h);
            }
            sample(p, coast, 971, 563);
        }
    }
}
