// CPU checks on the actual packed material layers and the numerical shader
// helpers. No window, driver, command buffer or performance measurement.
#include "perth_materials.hpp"
#include <glm/glm.hpp>
#include <iostream>

namespace shader {
using glm::abs;
using glm::cross;
using glm::mix;
using glm::normalize;
using glm::smoothstep;
using glm::vec2;
using glm::vec3;
using glm::vec4;
#include "gpu/district_pbr.glsl"
} // namespace shader

using namespace shader;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void tags() {
    for (int tag = 0; tag < 256; ++tag) {
        check(parisFinish(10, tag) == parisFinish(16, tag & 7), "Skylights changed roof material");
        check(parisFinish(15, tag) == parisFinish(27, tag & 15), "Shop bit changed wall material");
    }
    check(parisFinish(10, 128).x == 14 && parisFinish(10, 129).x == 12 && parisFinish(10, 130).z == 0 &&
              parisFinish(10, 132).z == 0,
          "Surveyed zinc, tiles, slate or concrete misclassified");
    check(parisFinish(15, 3).x == 13 && parisFinish(15, 8).x == 13 &&
              parisFinish(27, 2).w < parisFinish(27, 1).w,
          "Brick or plaster lost its local finish");
    check(perthFinish(3).y == 0 && perthFinish(3).x < perthFinish(13).x &&
              perthFinish(13).y < perthFinish(9).y,
          "Glass, body paint or metal misclassified");
}

static void scans() {
    const ik::SurfaceMaps atlas;
    auto sample = [&](vec4 finish) {
        const unsigned layer = unsigned(finish.x);
        check(layer >= atlas.layers && layer < 2 * atlas.layers, "Albedo sampled as a detail layer");
        const uint8_t *source = atlas.data.data() + 4 * layer * atlas.pixels;
        double roughness = 0.;
        glm::dvec2 slope(0);
        float darkest = 1.f;
        for (int i = 0; i < atlas.pixels; ++i) {
            const auto *p = source + 4 * i;
            vec4 value = districtDetail(vec4(p[0], p[1], p[2], p[3]) / 255.f, finish);
            check(value.z >= .32f && value.z <= .98f && value.w >= .56f && value.w <= 1.f,
                  "Unsafe roughness or cavity");
            slope += glm::dvec2(value) - 128. / 255.;
            roughness += value.z;
            darkest = std::min(darkest, value.w);
        }
        check(glm::length(slope) < .001 * atlas.pixels && darkest < .99f,
              "Packed microgeometry has a directional bias or no cavities");
        return roughness / atlas.pixels;
    };
    const double zinc = sample(parisFinish(10, 128)), clay = sample(parisFinish(10, 129));
    const double slate = sample(parisFinish(10, 130)), terrace = sample(parisFinish(10, 132));
    const double stone = sample(parisFinish(27, 1)), brick = sample(parisFinish(15, 3));
    check(zinc < slate && slate < clay && clay < terrace && brick > stone,
          "Material distinction lost after packing");
    std::cout << "CPU mean roughness • zinc " << zinc << " slate " << slate << " tile " << clay << " slab "
              << terrace << " stone " << stone << " brick " << brick << '\n';
}

static void roofAxes() {
    const vec4 flat(128.f / 255.f, 128.f / 255.f, .5f, 1.f);
    for (int i = 0; i < 360; i += 5) {
        const float a = glm::radians(float(i));
        for (float y : {0.f, .3f, .8f, .99f, 1.f}) {
            float radius = std::sqrt(1.f - y * y);
            vec3 n(radius * std::sin(a), y, radius * std::cos(a));
            const vec3 u = y == 1.f ? vec3(1, 0, 0) : vec3(std::cos(a), 0, -std::sin(a));
            const vec3 v = cross(n, u);
            check(glm::length(pitchNormal(n, flat) - n) < .00001f, "Flat mip changed measured pitch");
            auto dx = pitchNormal(n, flat + vec4(.1f, 0, 0, 0));
            auto dy = pitchNormal(n, flat + vec4(0, .1f, 0, 0));
            check(glm::dot(dx, u) > .10f && glm::dot(dy, v) > .10f && std::abs(glm::dot(dx, v)) < .00001f &&
                      std::abs(glm::dot(dy, u)) < .00001f,
                  "Roof normal not aligned with the surveyed UV axes");
        }
    }
}

static void handoff() {
    float previous = 1.f;
    for (int i = 0; i <= 800; ++i) {
        float d = i * .1f;
        float w = districtWeight(d, false);
        check(w <= previous && previous - w < .005f && districtWeight(d, true) == 0.f,
              "Unstable PBR transition or extra mirror highlight");
        check((d > 42.f || w == 1.f) && (d < 75.f || w == 0.f), "PBR range drift");
        previous = w;
    }
}

int main() {
    tags();
    scans();
    roofAxes();
    handoff();
}
