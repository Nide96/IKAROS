#pragma once
#include "mesh.hpp"
#include "paris_traffic.hpp"

namespace ik::traffic {
// World-space mesh shared by OpenGL and Vulkan. Signal state comes from
// the same arrival plan as the physics poses, even during replay.
inline void signs(Mesh &mesh, const ParisTraffic &net, F eye, double seconds) {
    constexpr float range = 205.f;
    net.localSites(eye, range, [&](const Site &s) {
        s.signs([&](const Approach &lane) {
            F delta = lane.post - eye;
            float d2 = glm::dot(delta, delta);
            if (d2 > range * range)
                return;
            bool close = d2 < 75.f * 75.f;
            F z = lane.forward, x = glm::cross(U, z);
            glm::mat3 basis(x, U, z);
            F center = lane.post + 2.62f * U;
            mesh.tubeBetween(lane.post - .035f * U, center, .057f, slate, close ? 8 : 4);
            if (close)
                mesh.disk(lane.post + .10f * U, .102f, .23f, ink, 8);
            if (s.lights()) {
                mesh.box(center, {.40f, 1.08f, .30f}, ink, 0, basis);
                int active = int(lane.aspect(seconds, s.pedestrian()));
                constexpr F lens[] = {{1, .044, .017}, {1, .56, .035}, {.035, 1, .41}};
                for (int i = 0; i < 3; ++i) {
                    if (!close && i != active)
                        continue;
                    F p = center + (.336f * (1 - i)) * U - .155f * z;
                    if (close) {
                        mesh.tubeBetween(p, p - .035f * z, .151f, F(.026f), 10);
                        mesh.box(p + .148f * U - .075f * z, {.32f, .028f, .16f}, ink, 0, basis);
                    }
                    F light = i == active ? lens[i] : .095f * lens[i];
                    mesh.tubeBetween(p - .038f * z, p - .054f * z, .122f, light, close ? 12 : 5,
                                     i == active ? 8 : 0);
                }
                if (close && s.path) {
                    // A small pedestrian repeater facing the opposite curb.
                    // Its clearance window is common to the two approaches.
                    const bool go = s.walkSignal(seconds);
                    F color = go ? lens[2] : lens[0];
                    F out = glm::dot(x, s.start + s.end - 2.f * lane.post) > 0 ? x : -x;
                    F p = lane.post + 1.83f * U;
                    mesh.box(p, {.17f, .37f, .29f}, ink, 0, basis);
                    p += .094f * out;
                    mesh.tubeBetween(p + .092f * U, p + .092f * U + .015f * out, .032f, color, 8, 8);
                    mesh.tubeBetween(p + .034f * U, p - .046f * U, .025f, color, 6, 8);
                    for (float sign : {-1.f, 1.f}) {
                        F spread = sign * (go ? .071f : .022f) * z;
                        mesh.tubeBetween(p - .038f * U, p - .12f * U + spread, .015f, color, 5, 8);
                        mesh.tubeBetween(p + .026f * U, p - .036f * U + spread * 1.35f, .012f, color, 5, 8);
                    }
                }
            } else if (s.rule == Rule::GiveWay) {
                auto yield = [&](F p, float h, F color) {
                    mesh.tri(p - x * h + .72f * h * U, p + x * h + .72f * h * U, p - h * U, color);
                };
                yield(center, .36f, red);
                yield(center + .017f * U - .009f * z, .257f, ivory);
            } else {
                // Pedestrian sign at an unsignalled zebra.
                mesh.box(center, {.68f, .68f, .07f}, {.08, .27, .54}, 0, basis);
                F p = center - .043f * z;
                mesh.tri(p - .29f * x - .24f * U, p + .29f * x - .24f * U, p + .28f * U, ivory);
                if (close) {
                    p -= .022f * z;
                    mesh.tubeBetween(p + .07f * U, p + .07f * U - .02f * z, .038f, ink, 8);
                    for (float side : {-1.f, 1.f}) {
                        mesh.tubeBetween(p - .08f * U, p + side * .079f * x - .19f * U, .019f, ink, 5);
                        mesh.tubeBetween(p + .01f * U, p + side * .067f * x - .064f * U, .017f, ink, 5);
                    }
                    mesh.box(p - .035f * U, {.055f, .119f, .035f}, ink, 0, basis);
                }
            }
            // The front bumper stops short of the painted line.
            F line = lane.center + 2.85f * z - .76f * U;
            line.y += 2.85f * lane.grade;
            mesh.quad(line - 1.28f * x - .13f * z, line - 1.28f * x + .13f * z, line + 1.28f * x + .13f * z,
                      line + 1.28f * x - .13f * z, ivory);
        });
        // Rivoli already has the surveyed crosswalk painted in the road shader.
        if (!s.pedestrian() || (net.paris() && s.a.route == 0) || glm::distance(eye, s.start) > 120.f)
            return;
        F half = 1.36f * s.a.forward;
        auto at = [&](float t) { return s.point(t) + .032f * U; };
        for (int i = 1; i < 11; ++i) {
            F a = at(i / 12.f), b = at((i + .54f) / 12.f);
            mesh.quad(a - half, b - half, b + half, a + half, {.82f, .81f, .74f});
        }
    });
}
} // namespace ik::traffic
