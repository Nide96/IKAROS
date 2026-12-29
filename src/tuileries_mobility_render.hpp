#pragma once
#include "tuileries_mobility.hpp"
#include "city_walks_render.hpp"
#include "paris_cycles.hpp"

namespace ik::tuileries_mobility {
// Low, steady beams attached to the front fork and saddle. Their footprints
// use the same translucent pass as the tyre shadows in both renderers.
inline void lamps(Mesh &mesh, F p, F z, F gradient, float d2, unsigned id, double speed) {
    const F x = glm::cross(z, U);
    const F lens = id % 3 == 0 ? F(.79, .91, 1.) : F(1., .876, .55);
    constexpr F tail{1., .049, .021};
    auto mount = [&](F local) {
        return p + local.z * z + U * (local.y + cycles::gradeOffset(local.y, local.z, glm::dot(z, gradient)));
    };
    F front = mount(cycles::stem + .034f * U + .092f * Z), back = mount(cycles::seat - .149f * Z);
    mesh.tubeBetween(front, front + .017f * z, .033f, lens, 6, 8);
    mesh.tubeBetween(back, back - .021f * z, .028f, tail, 6, 8);
    if (d2 > 48.f * 48.f)
        return;
    auto pool = [&](float start, float end, float radius, F dye) {
        // Truncate the cone near the turning circles. The brightest part
        // is the near focus, the broad end fades into the asphalt.
        F axis = end > 0.f ? z : -z;
        const float reach = float(sm(1.9, 4.7, speed));
        float far = std::lerp(1.34f, std::abs(end), reach);
        F road{.116, .124, .14};
        auto at = [&](float lateral, float along) {
            F onRoad = lateral * x + along * axis;
            return p + onRoad + U * (.036f + glm::dot(gradient, onRoad));
        };
        unsigned first = mesh.v.size();
        mesh.add(at(0, std::lerp(start, far, .33f)), U, dye, 5);
        for (int i = 0; i < 12; ++i) {
            float a = float(i * pi / 6), f = .5f + .5f * cosf(a);
            float w = radius * sinf(a) * (.44f + .84f * f);
            mesh.add(at(w, std::lerp(start, far, f)), U, road, 5);
            mesh.face(first, first + 1 + i, first + 1 + (i + 1) % 12);
        }
    };
    pool(.74f, 4.52f, .61f, lens * .83f);
    pool(.77f, -1.84f, .238f, tail * .48f);
}

inline unsigned append(Mesh &mesh, F eye, F view, double seconds, int quality,
                       const paris_walk::Aircraft &aircraft) {
    unsigned count = 0;
    float range = quality == 2 ? 94.f : quality ? 71.f : 46.f;
    auto visible = [&](F p, float d2) { return d2 <= 36.f || glm::dot(p - eye, view) > -.34f * sqrtf(d2); };
    visit(
        eye, seconds, range, aircraft,
        [&](F p, F forward, F gradient, double metres, unsigned id, float d2, double speed) {
            if (!visible(p, d2))
                return;
            cycles::drawBike(mesh, seconds, quality, aircraft, p, forward, gradient, metres, id, d2, speed);
            lamps(mesh, p, forward, gradient, d2, id, speed);
            ++count;
        },
        [&](const city_walks::Person &person) {
            F delta = person.place.point - eye;
            float d2 = glm::dot(delta, delta);
            if (!visible(person.place.point, d2))
                return;
            // Under cover, rain and snow never switch on umbrellas or heavy coats.
            city_walks::draw(mesh, {}, person, 0, paris_walk::figureDetail(quality, d2));
            ++count;
        });
    return count;
}
} // namespace ik::tuileries_mobility
