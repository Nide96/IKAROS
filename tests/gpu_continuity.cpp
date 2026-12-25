// CPU only. Exercise the same visibility choices and numerical shader
// helpers as the Vulkan passes without selecting a graphics device.
#include "gpu/city.hpp"
#include <bit>
#include <iostream>

namespace shader {
using glm::abs;
using glm::clamp;
using glm::dot;
using glm::floor;
using glm::fract;
using glm::max;
using glm::mix;
using glm::smoothstep;
using glm::sqrt;
using glm::step;
using glm::vec2;
using glm::vec3;
#define IK_MASK_ONLY
#include "gpu/transition.glsl"
#undef IK_MASK_ONLY
#include "gpu/water_pixel.glsl"
#include "gpu/window_light.glsl"
} // namespace shader

using namespace ik;
namespace city = ik::gpu::city;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void masks() {
    // At fixed phase each thinner bar is a subset of a thicker one. A
    // uniform distribution of phases reproduces the exact target area.
    for (int step = 0; step <= 256; ++step) {
        float area = step / 256.f;
        int samples = 0;
        for (int i = 0; i < 256; ++i) {
            float phase = (i + .5f) / 256.f;
            for (int rot = 0; rot < 4; ++rot) {
                int mask = shader::areaMask4(area, phase, rot);
                int wider = shader::areaMask4(area + 1.f / 256.f, phase, rot);
                check((mask & wider) == mask && mask <= 15, "Non-nested MSAA masks");
                samples += std::popcount(unsigned(mask));
            }
            if (step) {
                int old = shader::transitionMask4(-area, phase);
                int next = shader::transitionMask4(area, phase);
                check((old & next) == 0 && (old | next) == 15, "Canopy transition gap");
                check(step < 256 || !old, "Tree still present at the culling boundary");
            }
        }
        check(samples == 16 * step, "Biased leaf or ironwork coverage");
    }
    int stacked = 0;
    for (int r = 0; r < 4; ++r)
        stacked |= shader::areaMask4(.25f, .5f, r);
    check(stacked == 15, "Overlapping branches share the same sample");
}

static void sectorEdges(bool mirror) {
    for (bool paris : {false, true}) {
        Sector cell{};
        cell.lo = F(0);
        cell.hi = F(0, 10, 0);
        cell.levels = {3, 6, 9, 12};
        const float reach = paris ? parisSectorReach(10, mirror) : mirror ? 430.f : 680.f;
        int8_t level = -1;
        auto visible = [&](float offset) {
            city::View view(M(1), F(reach + offset, 0, 0), mirror, false);
            view.planes.fill(glm::vec4(0));
            return bool(view.resident(cell, paris, false, &level).count);
        };
        check(!visible(1) && visible(-1) && visible(1) && !visible(17) && !visible(1),
              "Sector exit margin missing or never reset");
    }
}

static void perthClimb(bool mirror) {
    const auto &cells = perthMap().cells;
    std::vector<int8_t> history(cells.size(), -1);
    int previous = 0, jump = 0, first = 0;
    // Isolate residency from frustum clipping. Measure the potential
    // whole-ring reveal on the actual map in 25 cm altitude steps.
    for (int i = 140; i <= 350; ++i) {
        city::View view(M(1), F(0, i * (mirror ? -.25f : .25f), 0), mirror, false);
        view.planes.fill(glm::vec4(0));
        int count = 0;
        for (size_t j = 0; j < cells.size(); ++j) {
            const auto &cell = cells[j];
            if (!cell.surface && cell.hi.y < 15.f && cell.levels[0])
                count += view.resident(cell, false, false, &history[j]).count != 0;
        }
        if (i == 140)
            first = count;
        else
            jump = std::max(jump, std::abs(count - previous));
        previous = count;
    }
    check(first > 100 && previous > first + 300 && jump < 30, "Perth skyline discontinuity");
    check(city::perthResidentReach(10, 0, mirror) == (mirror ? 430.f : 680.f) &&
              city::perthResidentReach(10, 115, mirror) == (mirror ? 1650.f : 2300.f),
          "Changed low or high altitude reach");
    std::cout << "Perth " << (mirror ? "mirror" : "main") << " max sector jump " << jump << '\n';
}

static void water() {
    // Intersect neighbouring camera rays with the lake in double precision.
    // The projected major axis must not change during a complete FPV roll.
    using D = glm::dvec3;
    using D2 = glm::dvec2;
    double worst = 0., oldWorst = 0.;
    for (double h : {.75, 4., 25., 108.}) {
        const D eye(0, h, 0), ray(12, -h, -97);
        const D forward = glm::normalize(D(0, -.25, -1));
        const D u(1, 0, 0), v = glm::cross(u, forward);
        const double metres = glm::dot(ray, forward) * 2. * std::tan(glm::radians(79. / 2.)) / 1200.;
        double reference = 0.;
        for (int angle = 0; angle <= 360; ++angle) {
            const double a = glm::radians(double(angle));
            const D x = u * std::cos(a) + v * std::sin(a), y = v * std::cos(a) - u * std::sin(a);
            auto hit = [&](D pixel) {
                D d = ray + metres * pixel;
                D point = eye - h * d / d.y;
                return D2(point.x, point.z);
            };
            const D2 dx = (hit(.001 * x) - hit(-.001 * x)) / .002;
            const D2 dy = (hit(.001 * y) - hit(-.001 * y)) / .002;
            const double expected = std::sqrt(shader::majorSpan2(F2(dx), F2(dy)));
            if (angle == 0)
                reference = expected;
            oldWorst = std::max(oldWorst, 1. - std::max(glm::length(dx), glm::length(dy)) / reference);
            for (float scale : {1.f, 1.1f, 1.25f, 1.5f}) {
                float actual = shader::waterFootprint(F(x), F(y), F(glm::normalize(-ray)),
                                                      (float(metres) / scale) * scale);
                worst =
                    std::max({worst, std::abs(actual / reference - 1.), std::abs(actual / expected - 1.)});
            }
        }
    }
    check(oldWorst > .25 && worst < .00001, "Roll-dependent water footprint");
    std::cout << "Water relative footprint error " << worst << " (max screen axis " << oldWorst << ")\n";

    // Check the shoreline gradient against the derivative of the actual
    // saturating displacement. Include zero displacement and grazing rays.
    for (double limit : {.00001, .001, .031}) {
        for (double offset : {0., .00001, .003, .05}) {
            D2 p(offset, -.35 * offset), delta(.0004, .0003);
            auto bend = [&](D2 o) { return o / std::sqrt(1. + glm::dot(o, o) / (limit * limit)); };
            double damping = 1. / std::sqrt(1. + glm::dot(p, p) / (limit * limit));
            D2 expected = (bend(p + .00001 * delta) - bend(p - .00001 * delta)) / .00002;
            D2 actual = shader::bendGradient(F2(delta), F2(bend(p) / limit), float(damping));
            check(glm::length(actual - expected) < 1.e-9, "Invalid shoreline differential");
        }
    }
}

static void offices() {
    using namespace shader;
    for (int i = -500; i <= 500; ++i) {
        vec2 cell(i, -i);
        auto suite = windowSuite(cell + .5f);
        for (float x : {.0001f, .31f, .68f, .9999f})
            for (float y : {.0001f, .31f, .68f, .9999f})
                check(windowSuite(cell + vec2(x, y)) == suite, "Suite split a single window");
    }
    for (vec2 pane : {vec2(.446f, .412f), vec2(.371f, .302f)}) {
        for (float dx : {0.f, .024f, .061f, .11f, .2f, .5f, 4.f}) {
            for (float dy : {.012f, .063f, .18f, .31f}) {
                auto lamp = [&](vec2 p, float seed) {
                    return windowLight(p, vec2(dx, dy), pane, seed, seed);
                };
                check(glm::length(lamp(vec2(.5f), 1.f)) > .7f, "Dark centre of lit office");
                check(glm::length(lamp(vec2(.5f), 0.f)) < 1.e-6f, "Light leak in empty room");
                for (int i = 0; i <= 32; ++i) {
                    float t = float(i) / 32.f;
                    constexpr float e = .000001f;
                    // Opposite light states must meet continuously on both shared frame axes.
                    check(glm::distance(lamp({1.f - e, t}, 1.f), lamp({1.f + e, t}, 0.f)) < .0001f,
                          "Horizontal discontinuity in office lighting");
                    check(glm::distance(lamp({t, -e}, 1.f), lamp({t, e}, 0.f)) < .0001f,
                          "Vertical discontinuity in office lighting");
                    for (int j = 0; j <= 32; ++j) {
                        vec2 p(t, float(j) / 32.f);
                        for (float seed : {0.f, .7f, .95f, 1.f}) {
                            vec3 c = lamp(p, seed);
                            check(glm::all(glm::greaterThanEqual(c, vec3(-.000001f))) &&
                                      glm::all(glm::lessThan(c, vec3(1.4f))),
                                  "Glazing produced invalid radiance");
                        }
                    }
                }
            }
        }
    }
}

int main() {
    masks();
    offices();
    for (bool mirror : {false, true}) {
        sectorEdges(mirror);
        perthClimb(mirror);
    }
    water();
}
