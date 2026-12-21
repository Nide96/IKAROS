// Optional CPU check. Build separately against the dual-licensed libfpv
// collision module. Neither it nor a flight controller ships in IKAROS.
#include "sim.hpp"
#include "world/collision.h"

using namespace ik;

int main() {
    fpv::CollisionWorld world;
    // Tessellate the lake pad for independent ray tests across the rim.
    const float h = float(start.y);
    std::vector<fpv::Triangle> tris;
    auto rim = [&](int i) {
        double angle = 2. * pi * i / 1024.;
        return fpv::Vec3{float(pad * cos(angle)), h, float(pad * sin(angle))};
    };
    for (int i = 0; i < 1024; ++i)
        tris.push_back({{0, h, 0}, rim(i + 1), rim(i)});
    world.loadStatic(std::move(tris));
    const Flight f;
    int count = 0, hits = 0, misses = 0;
    double worst = 0;
    const auto vec = [](V v) { return fpv::Vec3{float(v.x), float(v.y), float(-v.z)}; };
    for (double x : {0., pad - .06, pad + .06, pad + .18})
        for (double gap : {.10, .15, .20, .30, .40, .65})
            for (int roll = -180; roll <= 180; roll += 15)
                for (int pitch : {-35, 0, 35}) {
                    const auto q = glm::angleAxis(glm::radians(double(roll)), ahead) *
                                   glm::angleAxis(glm::radians(double(pitch)), right);
                    const auto normal = q * up;
                    for (int i = 0; i < 4; ++i) {
                        const V p = start + x * right + gap * up + q * (acro_air::hub(i, f.c.arm) + .02 * up);
                        if (p.y <= h + .001)
                            continue; // would already be inside the platform
                        float t = 0;
                        fpv::Vec3 n;
                        uint8_t material = 0;
                        uint32_t object = 0;
                        const bool hit = world.raycast(vec(p), vec(-normal), float(acro_air::range), 0., t, n,
                                                       material, object);
                        // The intersection is libfpv's. The gain curve is IKAROS's own.
                        const double expected = hit ? acro_air::groundGain(t * normal.y, normal.y) : 1.;
                        const double measured = f.rotorGround(p, normal);
                        worst = max(worst, abs(expected - measured));
                        ++count;
                        hit ? ++hits : ++misses;
                    }
                }
    std::cout << "libfpv  " << count << " rays, " << hits << " hits, " << misses
              << " misses, maximum gain difference " << worst << '\n';
    return !(hits && misses && worst < 2e-6);
}
