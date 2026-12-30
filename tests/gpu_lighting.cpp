// CPU only. Exercise the bake, the installed file format and the shadow transform.
#include "gpu/bake.hpp"
#include "gpu/lighting.hpp"
#include "gpu/rail_visibility.hpp"

using namespace ik;
using namespace ik::gpu;
namespace gi = ik::gpu::indirect;
static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void probeTest() {
    gi::Grid grid(F2(0), float(gi::side));
    const int mid = gi::side / 2;
    check(grid.irradiance(mid, mid) == F(1), "Empty sky must be neutral");
    grid.triangle({-3, 6, -3}, {5, 6, -3}, {-3, 6, 5}, F(.2), true);
    grid.triangle({1, 21, -2}, {7, 21, -2}, {1, 21, 5}, {.75, .1, .02}, false);
    auto &wall = grid.columns[mid * gi::side + mid + 1];
    check(wall.top == 21 && wall.ground == 6, "Roof overwrote ground altitude");
    auto rgb = grid.irradiance(mid, mid);
    check(rgb.r < 1.f && rgb.r > rgb.g && rgb.g > rgb.b && rgb.b > 0, "Missing coloured bounce");
    grid.crown({-8.5f, 0, .5f}, 12, 3);
    check(grid.irradiance(mid - 8, mid).g > grid.irradiance(mid - 8, mid).r, "Tree bounce");
    std::vector<uint8_t> one(gi::plane), many(gi::plane);
    grid.integrate(one.data(), 3.f, 1);
    grid.integrate(many.data(), 3.f, 6);
    check(one == many && one[4 * (mid * gi::side + mid) + 3] == 2, "Unstable bake or height scaling");
}

static void shadowTest() {
    check(32.f + sharedFrameDistance + .20f < nearRadius, "Cascade seam outside coverage");
    check(!updateNearShadow(14.5f, false, true) && updateNearShadow(14.5f, false, false),
          "Stagger overlapping static passes for one frame");
    check(updateNearShadow(15.1f, false, true) && updateNearShadow(0.f, true, true) &&
          !updateNearShadow(14.f, false, false), "Never defer cuts, coverage loss or sunlight changes");
    const auto sun = glm::normalize(F(-.93, .48, .64));
    auto map = [&](F eye) { return solarMatrix(eye, sun, nearRadius, nearSide); };
    check(map(F(0)) == map(F(.001f)), "Subtexel shimmer");
    F eye(2249, 14, -785);
    auto uv = [&](F e) { return F(map(e) * glm::vec4(eye, 1)); };
    F centre = uv(eye);
    check(std::abs(centre.x) < .001f && std::abs(centre.y) < .001f && std::abs(centre.z - .5f) < .001f,
          "Incorrect Vulkan shadow depth");
    F2 cells = F2(uv(eye + F(16, 0, 0)) - centre) * (.5f * nearSide);
    check(glm::length(cells - glm::round(cells)) < .01f, "Recenter shifted texel phase");
}

static void movingShadowTest() {
    const F eye(3717.f, 2.5f, 59.f);
    for (int side : {nearSide, 3072})
        for (auto sun : {glm::normalize(F(-.93, .48, .64)), glm::normalize(F(-.685, .291, -1.))}) {
            const F u = glm::normalize(glm::cross(U, sun)), v = glm::cross(sun, u);
            for (F shift : {F(0), u, -u, v, -v}) {
                const M vp = solarMatrix(eye + shift * sharedFrameDistance, sun, nearRadius, side);
                const MovingShadowArea area(vp, eye, side);
                const auto view = railView(area.culling);
                check(glm::all(glm::greaterThanEqual(area.lo, glm::ivec2(0))) &&
                          glm::all(glm::lessThanEqual(area.hi, glm::ivec2(side))) &&
                          glm::all(glm::lessThan(area.hi - area.lo, glm::ivec2(side * 3 / 4))),
                      "Invalid moving shadow scissor");
                auto sampled = [&](F receiver) {
                    // Bound three whole texels in both directions, including
                    // the outer ring and bilinear neighbours.
                    const F2 q(vp * glm::vec4(receiver, 1));
                    const F2 pixel = (F2(.5f) + q * F2(.5f, -.5f)) * float(side);
                    check(glm::all(glm::greaterThan(pixel - F2(3), F2(area.lo))) &&
                              glm::all(glm::lessThan(pixel + F2(3), F2(area.hi))),
                          "Receiver taps clipped by the moving shadow scissor");
                };
                for (F dir : {u, -u, v, -v}) {
                    sampled(eye + 32.055f * dir);
                    // The hull can be visible from under the water plane.
                    F hull = F(eye.x, -.01f, eye.z) + 31.9f * dir;
                    if (hull.y >= -.01f)
                        sampled(hull);
                    // An off-camera caster can extend into the sampled
                    // area while its centre is far outside the rectangle.
                    const F pivot = eye + 38.f * dir + 90.f * sun;
                    check(!view.intersects({pivot, F(.1f), 0, 0}) && view.intersects({pivot, F(7), 0, 0}),
                          "Caster crossing the edge rejected by its centre");
                }
                const auto below = MovingShadowArea(vp, F(eye.x, -1, eye.z), side);
                check(below.lo == glm::ivec2(0) && below.hi == glm::ivec2(side) && below.culling == vp,
                      "Submerged camera must retain the full moving shadow map");
            }
        }
}

// lighting.glsl combines the two visibility maps with min(). Check
// the shortcut on a grid and on either side of the rounding margin.
static void shadowMinimumTest() {
    for (int i = 0; i <= 128; ++i) {
        float inner = float(i) / 128.f;
        for (int j = 0; j <= 128; ++j) {
            float outer = float(j) / 128.f;
            const float moving = glm::mix(inner, outer, .35f);
            auto compare = [&](float fixed) {
                const float shortcut = fixed == 0.f || fixed < .64999f * inner
                                           ? fixed : std::min(fixed, moving);
                check(shortcut == std::min(fixed, moving), "Shadow minimum changed");
            };
            for (int k = 0; k <= 128; ++k)
                compare(float(k) / 128.f);
            compare(.649989f * inner);
            compare(.649991f * inner);
        }
    }
}

int main(int, char **argv) {
    probeTest();
    shadowTest();
    movingShadowTest();
    shadowMinimumTest();
    auto dir = std::filesystem::absolute(argv[0]).parent_path() / "gpu";
    for (auto d : {gi::paris, gi::perth, gi::lake}) {
        LightField f;
        f.configure(d);
        check(F2(f.grid) == d.center && std::abs(f.grid.z * d.inner - 1.f) < 1.e-5f &&
                  std::abs(f.grid.w * d.outer - 1.f) < 1.e-5f && f.params.x == d.heightStep * 255.f,
              "Probe extent or height mismatch");
        auto data = gi::read(dir / (std::string(d.name) + ".ikb"), d);
        for (size_t layer = 0; layer < 2; ++layer) {
            unsigned colour = 0, height = 0, blocked = 0;
            for (size_t i = layer * gi::plane; i < (layer + 1) * gi::plane; i += 4) {
                colour += data[i] != data[i + 1];
                height += data[i + 3] != 0;
                blocked += data[i] < 250;
            }
            check(colour > 10000 && height > 10000 && blocked > 10000, "Blank static light field");
            std::cout << d.name << " layer " << layer << " coloured probes " << colour << '\n';
        }
    }
    bool rejected = false;
    try {
        gi::read(dir / "perth.ikb", gi::paris);
    } catch (const std::runtime_error &) {
        rejected = true;
    }
    check(rejected, "Swapped light maps accepted");
}
