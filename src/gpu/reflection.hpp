#pragma once
#include "perth.hpp"
#include <bit>
#include <bitset>

namespace ik::gpu {
// Nearest potentially wet point *in the camera cone*, including the four
// side planes during a roll. The dry tile tests below give no information
// past the survey, so always cap the estimate at its boundary. Distances
// are horizontal lower bounds, never estimates from a handful of rays.
struct WaterCone {
    std::array<glm::vec4, 4> sides;
    F2 origin;
    float nearest2;

    WaterCone(const M &vp, F eye, float radius) : origin(eye.x, eye.z), nearest2(sq(std::max(0.f, radius))) {
        auto rows = glm::transpose(vp);
        for (int i = 0; i < 4; i++)
            sides[i] = 1.003f * rows[3] + (i % 2 ? -1.f : 1.f) * rows[i / 2];
    }
    void include(F2 lo, F2 hi) {
        F2 delta = origin - glm::clamp(origin, lo, hi);
        float d2 = glm::dot(delta, delta);
        if (d2 >= nearest2)
            return;
        for (auto p : sides) {
            // Support vertex of the axis-aligned rectangle on the y=0 plane.
            float x = p.x < 0 ? lo.x : hi.x;
            float z = p.z < 0 ? lo.y : hi.y;
            if (p.x * x + p.z * z + p.w < -.02f)
                return;
        }
        nearest2 = d2;
    }
    float distance() const { return max(0.f, sqrtf(nearest2) - 1.f); }
};

// Paris is triangulated on a continuous 128 m grid. A complete tile whose
// vertices are all above the river is dry. Unknown, incomplete or submerged
// tiles must always be treated as potential water, including at the map edge.
class Shoreline {
    // The Paris terrain generator triangulates each 128 m tile without
    // overlapping interiors. A mixed tile may contain only a few metres
    // of river at one corner. Certify full 8 m dry squares by summing
    // clipped, above-water triangle areas in tile-local double precision.
    // Gaps in the survey and mixed triangles never contribute to dry land.
    static constexpr int side = 16;
    using Mask = std::bitset<side * side>;
    std::vector<Mask> banks;
    static constexpr int x0 = -16, x1 = 80, z0 = -38, z1 = 32;
    static constexpr int cells = (x1 - x0) * (z1 - z0);
    std::array<int, cells> detailed{};
    static Mask certify(const std::vector<QuayVertex> &data, F origin) {
        using Point = glm::dvec2;
        using Polygon = std::array<Point, 8>;
        std::array<double, side * side> cover{};
        auto clip = [](const Polygon &src, int n, Polygon &out, int axis, double boundary, double sign) {
            if (!n)
                return 0;
            int k = 0;
            auto last = src[n - 1];
            double d = (last[axis] - boundary) * sign;
            for (int i = 0; i < n; ++i) {
                auto p = src[i];
                double e = (p[axis] - boundary) * sign;
                if ((e < 0) != (d < 0))
                    out[k++] = last + (p - last) * (d / (d - e));
                if (e >= 0)
                    out[k++] = p;
                last = p;
                d = e;
            }
            return k;
        };
        for (unsigned i = 0; i < data.size(); i += 3) {
            Polygon triangle, a, b;
            auto *v = data.data() + i;
            if (std::min({v[0].p.y, v[1].p.y, v[2].p.y}) <= .01f)
                continue;
            for (int k = 0; k < 3; ++k)
                triangle[k] = (Point(v[k].p.x, v[k].p.z) - Point(origin.x, origin.z)) / 8.;
            auto low = glm::min(triangle[0], glm::min(triangle[1], triangle[2]));
            auto high = glm::max(triangle[0], glm::max(triangle[1], triangle[2]));
            for (int z = std::max(0, int(low.y)); z < std::min(double(side), high.y); ++z)
                for (int x = std::max(0, int(low.x)); x < std::min(double(side), high.x); ++x) {
                    int n = clip(triangle, 3, a, 0, x, 1.);
                    n = clip(a, n, b, 0, x + 1, -1.);
                    n = clip(b, n, a, 1, z, 1.);
                    n = clip(a, n, b, 1, z + 1, -1.);
                    for (int j = 2; j < n; j++) {
                        auto u = b[j - 1] - b[0], w = b[j] - b[0];
                        cover[z * side + x] += .5 * std::abs(u.x * w.y - u.y * w.x);
                    }
                }
        }
        Mask dryLand;
        for (unsigned i = 0; i < cover.size(); ++i)
            dryLand[i] = std::abs(cover[i] - 1.) < 1.e-9;
        return dryLand;
    }
    std::array<bool, cells> dry{};
    float step = 128.f;
    static int index(int x, int z) {
        return x >= x0 && x < x1 && z >= z0 && z < z1 ? (z - z0) * (x1 - x0) + x - x0 : -1;
    }

  public:
    explicit Shoreline(const Metro &metro) {
        if (!metro.paris)
            return;
        for (unsigned id = 0; id < metro.blocks.size(); ++id) {
            const auto &b = metro.blocks[id];
            if (b.layer && !Metro::northGround(b))
                continue;
            // Underwater triangles were discarded when packing the terrain,
            // so a bank may occupy just a fraction of its original tile.
            int x = int(floor((b.lo.x + b.hi.x) / 256.f)), z = int(floor((b.lo.z + b.hi.z) / 256.f));
            int i = index(x, z);
            F corner(x * 128, 0, z * 128);
            if (i < 0 || b.lo.x < corner.x || b.lo.z < corner.z || b.hi.x > corner.x + 128 ||
                b.hi.z > corner.z + 128)
                continue;
            // The extension also has openings for metro stairs. For these
            // overlays the bounding box alone cannot prove full coverage.
            if (!b.layer && b.lo.y > .01f && b.hi.x - b.lo.x == 128 && b.hi.z - b.lo.z == 128)
                dry[i] = true;
            else {
                auto land = certify(metro.load(id), corner);
                if (land.all()) {
                    dry[i] = true;
                    continue;
                }
                banks.push_back(land);
                detailed[i] = int(banks.size());
            }
        }
    }
    // Perth stores its ground in the resident mesh. Certify the native
    // 16.03 m squares in groups of 8 x 8, using only two complementary
    // triangles above water. Clipped river banks and holes stay unknown.
    explicit Shoreline(const Perth &map) : Shoreline(map.metro) {
        if (map.metro.paris)
            return;
        constexpr double pitch = 4200. / 262.;
        step = float(8 * pitch);
        std::vector<uint8_t> faces(dry.size() * 64);
        auto grid = [](float x) {
            int k = int(std::round(x / pitch));
            // The source survey rounds positions to the nearest millimetre.
            return float(std::round(k * pitch * 1000.) / 1000.) == x ? k : 10000;
        };
        for (const auto &s : map.cells) {
            if (!s.surface)
                continue;
            for (unsigned j = s.first; j < s.first + s.levels[0]; j += 3) {
                const auto *v = &map.vertices[j];
                if (min({v[0].p.y, v[1].p.y, v[2].p.y}) <= .01f)
                    continue;
                glm::ivec2 p[3];
                for (int i = 0; i < 3; ++i)
                    p[i] = {grid(v[i].p.x), grid(v[i].p.z)};
                auto lo = glm::min(p[0], glm::min(p[1], p[2]));
                auto hi = glm::max(p[0], glm::max(p[1], p[2]));
                int tile = index(int(floor(lo.x / 8.)), int(floor(lo.y / 8.)));
                if (tile < 0 || hi - lo != glm::ivec2(1))
                    continue;
                // The missing corner identifies which half of the square
                // is covered. Duplicates never complete the other half.
                unsigned corners = 0;
                for (auto vtx : p)
                    corners |= 1u << (vtx.x - lo.x + 2 * (vtx.y - lo.y));
                if (corners == 7 || corners == 11 || corners == 13 || corners == 14)
                    faces[tile * 64 + (lo.y & 7) * 8 + (lo.x & 7)] |= 15 ^ corners;
            }
        }
        for (size_t t = 0; t < dry.size(); ++t) {
            auto begin = faces.begin() + t * 64;
            dry[t] = std::all_of(begin, begin + 64,
                                 [](uint8_t mask) { return (mask & 9) == 9 || (mask & 6) == 6; });
        }
    }
    // The northern strip uses the 1980 m building draw range in the main
    // view. Leave margin for the vertical component and streaming. Keep the
    // original bound everywhere the search cannot intersect that strip.
    float certifiedRadius(F eye) const {
        return step == 128.f && eye.z - 2048.f < -4096.f ? 1920.f : 16.f * step;
    }
    // Cover a projected rectangle with complete dry 128 m tiles or
    // certified dry 8 m squares. Never extrapolate across a survey edge.
    bool dryBox(F2 lo, F2 hi) const {
        if (step != 128.f)
            return false;
        const auto a = glm::ivec2(glm::floor(lo / step)), b = glm::ivec2(glm::floor(hi / step));
        if (index(a.x, a.y) < 0 || index(b.x, b.y) < 0 || b.x - a.x > 6 || b.y - a.y > 6)
            return false;
        for (int z = a.y; z <= b.y; ++z)
            for (int x = a.x; x <= b.x; ++x) {
                int k = index(x, z);
                if (dry[k])
                    continue;
                if (!detailed[k])
                    return false;
                const auto &land = banks[detailed[k] - 1];
                glm::ivec2 tile(x * side, z * side);
                auto start = glm::max(glm::ivec2(0), glm::ivec2(glm::floor(lo / 8.f)) - tile);
                auto end = glm::min(glm::ivec2(side - 1), glm::ivec2(glm::floor(hi / 8.f)) - tile);
                for (int j = start.y; j <= end.y; ++j)
                    for (int i = start.x; i <= end.x; ++i)
                        if (!land[j * side + i])
                            return false;
            }
        return true;
    }
    float visibleDistance(F eye, const M &vp) const {
        if (eye.y <= 0.f)
            return 0.f;
        const int x = int(floor(eye.x / step)), z = int(floor(eye.z / step));
        if (index(x, z) < 0)
            return 0.f;
        // Beyond sixteen cells the radial lower bound alone is sufficient.
        // This is also inside the shortest terrain drawing distance.
        constexpr int radius = 16;
        WaterCone cone(vp, eye, certifiedRadius(eye));
        auto consider = [&](int i, int j) {
            int k = index(i, j);
            if (k >= 0 && dry[k])
                return;
            F2 lo(i * step, j * step);
            F2 hi = lo + F2(step);
            if (k < 0 || !detailed[k]) {
                cone.include(lo, hi);
                return;
            }
            WaterCone coarse = cone;
            coarse.include(lo, hi);
            if (coarse.nearest2 >= cone.nearest2)
                return;
            const auto &land = banks[detailed[k] - 1];
            for (int n = 0; n < side * side; ++n)
                if (!land[n]) {
                    F2 a = lo + 8.f * F2(n % side, n / side);
                    cone.include(a, a + F2(8.f));
                }
        };
        consider(x, z);
        if (cone.nearest2 == 0.f)
            return 0.f;
        for (int j = z - radius; j <= z + radius; ++j)
            for (int i = x - radius; i <= x + radius; ++i)
                consider(i, j);
        return cone.distance();
    }
    float distance(F eye) const {
        const int x = int(floor(eye.x / step)), z = int(floor(eye.z / step));
        if (index(x, z) < 0 || !dry[index(x, z)])
            return 0.f;
        F2 pos(eye.x, eye.z);
        float nearest = 512.f * 512.f;
        for (int j = z - 4; j <= z + 4; ++j)
            for (int i = x - 4; i <= x + 4; ++i) {
                int k = index(i, j);
                if (k >= 0 && dry[k])
                    continue;
                F2 lo(i * step, j * step);
                F2 d = pos - glm::clamp(pos, lo, lo + step);
                nearest = min(nearest, glm::dot(d, d));
            }
        return max(0.f, sqrtf(nearest) - 1.f);
    }
};

struct ReflectionBand {
    int start, end;
    static constexpr unsigned levels = 4;
    static constexpr int support = (1 << levels) + 2;
    static constexpr float distortion = .031f, waveRange = 450.f;

    // At a given row the Y component of a view ray is linear in screen X.
    // Keep every ray that could hit the river beyond the nearest possible
    // shore. Include both edges for banked flight and pad for the maximum
    // refraction in river.frag, bilinear filtering and MSAA sample offsets.
    static ReflectionBand visible(const M &rays, float altitude, float distance, int height,
                                  bool waveFade = false) {
        const float slope = rays[1].y, extent = abs(rays[0].y);
        if (altitude <= 0 || abs(slope) < 1.e-5f)
            return {0, height};
        float longest = 0;
        for (float x : {-1.f, 1.f})
            for (float y : {-1.f, 1.f})
                longest = max(longest, glm::length(F(rays * glm::vec4(x, y, 0, 1))));
        const float limit = distance > 0 ? min(longest, altitude * longest / distance) : longest;
        const float low = (-limit - extent - rays[3].y) / slope;
        const float high = (extent - rays[3].y) / slope;
        // The distorted lookup is bounded to 3.1% of the image. Include
        // bilinear taps and the blit footprint of the coarsest mirror mip.
        const int pad = int(ceilf(distortion * height)) + support;
        auto row = [height](float ndc) { return int(clamp(.5f - .5f * ndc, 0.f, 1.f) * height); };
        const int first = row(max(low, high)), last = row(min(low, high));
        ReflectionBand band{max(0, first - pad), min(height, last + pad)};
        if (!waveFade || altitude < 4.f)
            return band;
        // In river.frag displacement vanishes at 440 m. Keep another
        // 10 m of clearance, plus all taps of the coarsest mirror mip.
        if (distance > waveRange)
            return {max(0, first - support), min(height, last + support)};
        // Near waves cannot reach the horizon. Bound the shortest ray
        // by the distance to the image plane, including during a roll.
        const F normal = glm::cross(F(rays[0]), F(rays[1]));
        if (glm::length(normal) < 1.e-6f)
            return band;
        const float minimum = abs(glm::dot(F(rays[3]), glm::normalize(normal)));
        const int horizon = row(high), nearWater = row(high - altitude * minimum / (slope * waveRange));
        if (slope > 0)
            band.start = max(band.start, min(horizon - support, nearWater - pad));
        else
            band.end = min(band.end, max(horizon + support, nearWater + pad));
        return band;
    }
    M frustum(const M &vp, int height) const {
        // Clip the CPU visibility test to the same rows, without changing
        // the GPU projection or the sampling coordinates of the water.
        M clip(1);
        clip[1][1] = float(height) / (end - start);
        clip[3][1] = float(start + end - height) / (end - start);
        return clip * vp;
    }
};

// A banked camera can put the horizon on a diagonal through *every*
// row. For distant water we can still reject a whole box of directions.
// If the nearest possible shore is D metres away, a ray that hits water
// must satisfy -ray.y <= (eye.y / D) * length(ray.xz). Beyond 450 m the
// wave offset in river.frag has faded completely. Expand the cone for
// MSAA, derivatives and every mip tap before testing it.
struct DistantWater {
    // Extra support plane derived from the exact cells kept by the mirror
    // depth mask. Independent of the far-water approximation below.
    glm::vec4 horizon{0.f};
    bool reachesMask(const Bounds &b) const {
        const F d = glm::max(F(horizon) * b.lo, F(horizon) * b.hi);
        return d.x + d.y + d.z + horizon.w >= 0.f;
    }
    F eye{}, margin{};
    float slope = 0.f;

    DistantWater() = default;
    DistantWater(const M &rays, F camera, float distance, int w, int h) {
        if (camera.y < 4.f || !(distance > ReflectionBand::waveRange) || w < 320 || h < 200)
            return;
        eye = camera;
        slope = camera.y / distance;
        constexpr float support = 2.f * (ReflectionBand::support + 2);
        margin = support * (glm::abs(F(rays[0])) / float(w) + glm::abs(F(rays[1])) / float(h)) + F(.0002f);
    }

    // Test the whole cell, including its corners, before rasterising the
    // depth mask. A ray reaching water past the far plane is irrelevant.
    bool covers(F ray, F half) const {
        const F extent = half + margin;
        if (extent.y - ray.y < eye.y / 6000.f)
            return false;
        const F reach = glm::abs(ray) + extent;
        return -ray.y - extent.y <= slope * glm::length(F2(reach.x, reach.z));
    }

    // In the mirrored view the eye is below the water plane. Convert
    // the screen-space padding to metres using an upper bound on clip W.
    // Keep the original bounds for both streaming and LOD hysteresis.
    bool visible(const Bounds &b) const {
        if (slope == 0.f || b.lo.y + eye.y <= 0.f)
            return true;
        const F origin(eye.x, -eye.y, eye.z);
        const F far = glm::max(glm::abs(b.lo - origin), glm::abs(b.hi - origin));
        const F pad = margin * glm::length(far) + F(.1f);
        return b.lo.y + eye.y - pad.y <= slope * glm::length(F2(far.x + pad.x, far.z + pad.z));
    }
};

// Each bit protects part of the mirror from a depth-only draw. The same
// screen ray hits y=0 in the main view and the reflected projection.
struct ReflectionMask {
    static constexpr int cols = 64, rows = 40;
    using Grid = std::array<uint64_t, rows>;
    Grid kept{};

    // At low altitude a ground intersection close to the horizon is
    // ill-conditioned. Test the sign of the ray instead. It is affine in
    // x and y, so the minimum over a tile enlarged by the entire wave
    // and mip footprint occurs at a corner. Never infer dry land here.
    bool banked(const M &rays, float altitude, int w, int h, ReflectionBand band) {
        using Band = ReflectionBand;
        if (std::endian::native != std::endian::little || !(altitude > 0.f && altitude < 4.f) ||
            w < 320 || h < 200 || band.end - band.start < h / 8 || abs(rays[0].y) < .05f)
            return false;
        const float u = rays[0].y, v = rays[1].y;
        const float ex = 1.f / cols + 2.f * (Band::distortion + float(Band::support + 2) / w);
        const float ey = 1.f / rows + 2.f * (Band::distortion + float(Band::support + 2) / h);
        const float limit = abs(u) * ex + abs(v) * ey + .0002f;
        const int start = band.start * rows / h, end = (band.end * rows + h - 1) / h;
        kept.fill(0);
        int count = 0;
        for (int j = start; j < end; ++j) {
            const float y = rays[3].y + v * (1.f - float(2 * j + 1) / rows);
            for (int i = 0; i < cols; ++i)
                if (y + u * (float(2 * i + 1) / cols - 1.f) <= limit)
                    kept[j] |= uint64_t(1) << i;
            count += std::popcount(kept[j]);
        }
        return count > 0 && count < (end - start) * cols * 7 / 8;
    }

    bool distant(const DistantWater &cone, const M &rays, int h, ReflectionBand band) {
        if (std::endian::native != std::endian::little || cone.slope == 0.f || band.end - band.start < h / 8)
            return false;
        kept.fill(0);
        const int start = band.start * rows / h, end = (band.end * rows + h - 1) / h;
        const F x = F(rays[0]) / float(cols), y = F(rays[1]) / float(rows);
        const F half = glm::abs(x) + glm::abs(y);
        int count = 0;
        for (int j = start; j < end; ++j) {
            const F center = F(rays[3]) + y * float(rows - 1 - 2 * j);
            for (int i = 0; i < cols; ++i)
                if (cone.covers(center + x * float(2 * i + 1 - cols), half))
                    kept[j] |= uint64_t(1) << i;
            count += std::popcount(kept[j]);
        }
        return count > 0 && count < (end - start) * cols * 7 / 8;
    }

    // A banked horizon can span nearly all rows. Clip static geometry to
    // the lowest elevation retained anywhere by the mask, not just to its
    // screen-aligned scissor. For positive W, a*x + b*y >= low in NDC is
    // a*clip.x + b*clip.y - low*clip.w >= 0 in homogeneous coordinates.
    // The extrema of a linear form over a row are at its two outer corners.
    glm::vec4 horizonPlane(const M &rays, const M &mirrorVP, int w, int h) const {
        const float a = rays[0].y, b = rays[1].y;
        float low = abs(a) + abs(b);
        bool any = false;
        for (int j = 0; j < rows; ++j) {
            if (!kept[j])
                continue;
            const int col = a >= 0.f ? std::countr_zero(kept[j]) : cols - std::countl_zero(kept[j]);
            const float x = col * (2.f / cols) - 1.f;
            const float y = 1.f - (j + int(b >= 0.f)) * (2.f / rows);
            low = min(low, a * x + b * y);
            any = true;
        }
        // The coverage mask already includes distortion and mip footprints.
        // Leave two more pixels for rasterisation and 25 cm for survey/FP error.
        low -= 4.f * (abs(a) / w + abs(b) / h);
        if (!any || low <= -abs(a) - abs(b))
            return glm::vec4(0.f);
        glm::vec4 plane = glm::transpose(mirrorVP) * glm::vec4(a, b, 0, -low);
        plane.w += .25f * glm::length(F(plane));
        return plane;
    }

    void protect(const Grid &water, int dx, int dy) {
        for (int y = 0; y < rows; ++y) {
            if (!water[y])
                continue;
            auto span = water[y];
            for (int i = 1; i <= dx; ++i)
                span |= water[y] << i | water[y] >> i;
            for (int j = max(0, y - dy); j <= min(rows - 1, y + dy); ++j)
                kept[j] |= span;
        }
    }
    bool build(const auto &coast, const M &rays, F eye, float distance, int w, int h,
               ReflectionBand band) {
        using Band = ReflectionBand;
        kept.fill(0);
        // reflection_mask.vert reads a pair of rows per uvec4.
        static_assert(sizeof(kept) == 20 * 16);
        if (std::endian::native != std::endian::little || eye.y < 4.f || distance > Band::waveRange ||
            w < 320 || h < 200 || band.end - band.start < h / 8)
            return false;
        const F2 origin(eye.x, eye.z);
        // Both extreme corners of the square must stay inside the
        // certified circle, including the shorter-ranged northern ground.
        float span = 1440.f;
        if constexpr (requires { coast.certifiedRadius(eye); })
            span = min(span, .707f * coast.certifiedRadius(eye));
        Grid nearWater{}, farWater{};
        struct Node {
            F2 hit;
            float y;
        };
        std::array<Node, cols + 1> previous{}, current{};
        const int start = band.start * rows / h, end = (band.end * rows + h - 1) / h;
        for (int y = start; y <= end; ++y) {
            for (int x = 0; x <= cols; ++x) {
                F ray = F(rays[0]) * (x * (2.f / cols) - 1.f) + F(rays[1]) * (1.f - y * (2.f / rows)) +
                        F(rays[3]);
                current[x] = {origin + F2(ray.x, ray.z) * (eye.y / max(.0001f, -ray.y)), ray.y};
            }
            if (y > start)
                for (int x = 0; x < cols; ++x) {
                    const auto &a = previous[x], &b = previous[x + 1], &c = current[x], &d = current[x + 1];
                    float low = min(min(a.y, b.y), min(c.y, d.y));
                    // The far clip is at most 5900 m along the view axis.
                    if (low > -eye.y / 6000.f + .00001f)
                        continue;
                    const uint64_t bit = uint64_t(1) << x;
                    // The forward component of a camera ray is one. A
                    // cell straddling the horizon has no finite ground box.
                    bool near = low <= -eye.y / 460.f;
                    if (max(max(a.y, b.y), max(c.y, d.y)) < -.0001f) {
                        // Four downward rays project to a convex ground
                        // quadrilateral. Add 1 m for floating-point error.
                        F2 lo = glm::min(glm::min(a.hit, b.hit), glm::min(c.hit, d.hit)) - F2(1.f);
                        F2 hi = glm::max(glm::max(a.hit, b.hit), glm::max(c.hit, d.hit)) + F2(1.f);
                        if (glm::all(glm::greaterThanEqual(lo, origin - F2(span))) &&
                            glm::all(glm::lessThanEqual(hi, origin + F2(span))) && coast.dryBox(lo, hi))
                            continue;
                        auto delta = origin - glm::clamp(origin, lo, hi);
                        near &= glm::dot(delta, delta) < sq(Band::waveRange);
                    }
                    (near ? nearWater : farWater)[y - 1] |= bit;
                }
            previous = current;
        }
        const int dx = int(ceilf((Band::distortion + float(Band::support) / w) * cols));
        const int dy = int(ceilf((Band::distortion + float(Band::support) / h) * rows));
        protect(nearWater, dx, dy);
        protect(farWater, (Band::support * cols + w - 1) / w, (Band::support * rows + h - 1) / h);
        // Skip the extra draw when it cannot hide a meaningful area.
        // An empty result also falls back to the full retained band.
        int count = 0;
        for (int y = start; y < end; ++y)
            count += std::popcount(kept[y]);
        return count > 0 && count < (end - start) * cols * 7 / 8;
    }
};
} // namespace ik::gpu
