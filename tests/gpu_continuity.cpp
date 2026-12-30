// CPU only. Exercise the same visibility choices and numerical shader
// helpers as the Vulkan passes without selecting a graphics device.
#include "gpu/city.hpp"
#include <bit>
#include <iostream>

namespace shader {
using glm::abs;
using glm::atan;
using glm::clamp;
using glm::dot;
using glm::floor;
using glm::fract;
using glm::inversesqrt;
using glm::length;
using glm::max;
using glm::min;
using glm::mix;
using glm::sin;
using glm::smoothstep;
using glm::sqrt;
using glm::step;
using glm::vec2;
using glm::vec3;
using glm::vec4;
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

static void reflectionEllipse() {
    // Generate independent mirror and screen rotations of a known stretch.
    // The pair of taps is unordered, so compare it modulo a sign change.
    float worst = 0.f;
    for (float a : {0.f, 1.f, 4.f, 9.f, 128.f}) {
        for (float ratio : {0.f, .2f, .8f, 1.f}) {
            const float b = a * ratio;
            const float split = a * a - b * b;
            const float radius = std::sqrt(split / (3.f + .06f * split));
            const float base = (2.f * a * a + b * b) / 3.f;
            for (int angle = 0; angle < 180; angle += 3) {
                const float t = glm::radians(float(angle));
                const F2 u(std::cos(t), std::sin(t)), v(-u.y, u.x);
                for (int roll = 0; roll < 360; roll += 5) {
                    float c = std::cos(glm::radians(float(roll))), s = std::sin(glm::radians(float(roll)));
                    F kernel = shader::riverEllipse(a * c * u + b * s * v, b * c * v - a * s * u);
                    F2 tap(kernel);
                    check(kernel.z >= base * .99999f && kernel.z <= (base + b * b / 3.f) * 1.00001f &&
                              glm::length(tap) < 4.09f,
                          "Invalid mirror footprint or tap outside filter support");
                    if (a > 0.f && ratio <= .2f)
                        check(kernel.z < .70f * a * a, "Elongated reflection blurred across the crest");
                    worst = std::max(worst, std::min(glm::length(tap - radius * u),
                                                    glm::length(tap + radius * u)));
                }
            }
        }
    }
    check(worst < .0001f, "Reflection taps moved during camera roll");
    std::cout << "River ellipse max tap error " << worst << " texels\n";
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
                const F keep = shader::riverCoherence(.55f * actual * (1200.f * scale) / scale);
                const F base = shader::riverCoherence(float(.55 * reference * 1200.));
                check(std::abs(shader::riverScatter(keep, .8f) - shader::riverScatter(base, .8f)) < .00002f,
                      "Reflection diffusion changes with FPV roll or internal scale");
            }
        }
    }
    check(oldWorst > .25 && worst < .00001, "Roll-dependent water footprint");
    std::cout << "Water relative footprint error " << worst << " (max screen axis " << oldWorst << ")\n";

    // Sample both sides of each temporal cutoff. A moving crest and an
    // observer travelling at the same velocity must retain full contrast.
    for (float k : {6.78f, 9.97f, 13.74f, 19.69f}) {
        float lastSpace = 1.f, lastTime = 1.f;
        for (int j = 0; j <= 4096; ++j) {
            const float phase = j / 1024.f;
            const float spatial = shader::riverBand(k, phase / k, 0.f);
            const float temporal = shader::riverBand(k, .001f, phase);
            check(temporal == shader::riverBand(k, .001f, -phase), "Signed travel bias");
            check(spatial >= 0.f && spatial <= lastSpace && lastSpace - spatial < .001f &&
                      temporal >= 0.f && temporal <= lastTime && lastTime - temporal < .001f,
                  "Discontinuous short-wave attenuation");
            lastSpace = spatial;
            lastTime = temporal;
        }
        check(lastSpace == 0.f && lastTime == 0.f && shader::riverBand(k, .01f, 0.f) == 1.f,
              "Ripple passband or cutoff missing");
    }

    check(shader::riverScatter(shader::riverCoherence(0.f), 1.f) == 0.f,
          "Resolved mirror smeared by wind");
    float previous = 0.f;
    for (int i = 1; i <= 4096; ++i) {
        const F keep = shader::riverCoherence(i * .25f);
        float calm = shader::riverScatter(keep, 0.f), rough = shader::riverScatter(keep, 1.f);
        check(std::abs(calm - (1.62f * (1.f - keep.y) + .72f * (1.f - keep.z))) < .00001f,
              "Calm pockets lost the previous mirror footprint");
        check(calm < rough && rough >= previous && rough - previous < .05f && rough < 4.75f,
              "Abrupt or unbounded wind diffusion");
        previous = rough;
    }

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

static void riverJets() {
    using glm::vec4;
    auto jet = [](F2 at, float t, F2 velocity, F2 right, vec4 loads, float strength = .8f,
                  float pixel = .002f) {
        return shader::riverJet(at, t, pixel, 1.f / 48.f, .33f, strength, velocity, right, .084f, loads);
    };
    const F2 still(0), right(1, 0), speed(5, 0);
    const vec4 all(1.f);
    check(jet(still, 1.f, still, right, all, 0.f) == vec4(0.f) &&
              jet(still, 1.f, still, right, all, .7f, .14f) == vec4(0.f),
          "Stopped or unresolved rotor jets still disturb the river");
    check(jet({-3, 0}, 1.f, speed, right, all).w > 0.f &&
              jet({3, 0}, 1.f, speed, right, all).w == 0.f &&
              jet({-3, 0}, 1.f, still, right, all).w == 0.f,
          "Trailing rotor wash does not follow horizontal velocity");
    const F2 hub(-.03f, -.084f);
    const auto one = jet(hub, 1.f, still, right, vec4(4, 0, 0, 0));
    const auto other = jet(hub, 1.f, still, right, vec4(0, 0, 4, 0));
    check(glm::length(F2(one) - F2(other)) > .08f, "Individual rotor pressure missing");
    float motion = 0.f;
    for (int i = 0; i < 128; ++i) {
        const F2 point(.009f * i, -.005f * i);
        const float t = i / 60.f;
        const auto a = jet(point, t, speed, right, all);
        const auto b = jet({-point.y, point.x}, t, {0, 5}, {0, 1}, all);
        check(glm::length(a - vec4(b.y, -b.x, b.z, b.w)) < 1.e-5f, "Rotor axes lost the aircraft heading");
        check(glm::length(a) < 1.5f && a.z >= 0.f && a.w >= 0.f && a.w <= .8f,
              "Unbounded slope or aeration in the jet");
        motion += glm::length(a - jet(point, t + 1.f / 60.f, speed, right, all));
        check(a == jet(point, t, speed, right, all), "Jet depends on frame history");
        check(glm::length(a - jet(point, t + .00001f, speed, right, all)) < .001f,
              "Rotor wave phase discontinuity");
    }
    check(motion > 1.f, "Stationary ripple pattern");
}

static void riverTracks() {
    // The local interpolation must meet exactly on lattice lines,
    // including negative cells and the wrapped hash coordinates.
    float variation = 0.f;
    for (int i = -610; i <= 610; ++i) {
        const F2 p(float(i), .397f * i);
        const float h = shader::riverFoamPatch(p);
        const float l = shader::riverFoamPatch(p - F2(.0003f, 0.f));
        const float r = shader::riverFoamPatch(p + F2(.0003f, 0.f));
        check(std::abs(h) <= 1.f && std::abs(l - h) + std::abs(r - h) < .00002f,
              "Foam jumps at a cell edge");
        variation += std::abs(h - shader::riverFoamPatch(p + F2(.57f, -.3f)));
    }
    check(variation > 150.f, "Foam field is constant");
    // Test a complete lap including both 14 m turns, a shifted course,
    // negative time and the loop seam. Recover material points left in
    // the water by the same vessel 26 to 60 metres earlier.
    const Car boat{{645.f, 0, -642.f}, {.8f, 0, -.6f}, 23.f, 155.f, -2.5f};
    auto xz = [](F v) { return F2(v.x, v.z); };
    float worst = 0.f;
    for (int i = -10; i <= 1024; ++i) {
        const double t = i * boat.circuit() / (-boat.speed * 1024.);
        const auto current = boat.motion(t, true);
        const auto path = boat.wakePath(current.travel);
        const F2 incoming(path.bend.z, path.bend.w);
        for (float back : {26.f, 41.f, 60.f}) {
            const auto prior = boat.motion(t + back / boat.speed, true);
            const F2 across(prior.axis.z, -prior.axis.x);
            for (float side : {-2.25f, 0.f, 2.25f}) {
                const F2 sample = xz(prior.position) + side * across;
                const auto track = shader::riverTrack(sample - xz(current.position), xz(current.axis),
                                                      sample - F2(path.bend), incoming, path.cruise.x,
                                                      path.cruise.y);
                worst = std::max(worst, glm::distance(F2(track), F2(back, side)));
                check(glm::distance(F2(track.z, track.w), across) < .0001f, "Wake turned with the hull");
            }
        }
    }
    check(worst < .001f, "Barge wake detached from its earlier course");
    auto wake = [](float aft, float side, float speed) {
        return shader::riverBarge({aft, side, 1, 0}, speed, 8.f, .01f, .01f, F2(0));
    };
    check(wake(16, 3.17f, 2.5f).z > .1f && wake(16, -3.17f, 2.5f).z > .1f &&
              wake(16, 0, 2.5f).z > 0.f,
          "Diverging crests or propeller foam missing");
    check(wake(16, 3, 0) == F(0) && wake(61, 2, 2.5f) == F(0) && wake(-16, 2, 2.5f) == F(0),
          "Wake in front of the hull, behind a stopped boat or beyond the decay distance");
    std::cout << "River track maximum error " << worst << " m\n";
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
    riverJets();
    riverTracks();
    reflectionEllipse();
}
