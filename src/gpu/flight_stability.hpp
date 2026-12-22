#pragma once
#include "gpu/temporal.hpp"

// Untimed comparison only. Follow the SAME visible world point into its two
// neighbouring frames. In particular, do not count a window moving across a
// stationary screen pixel as flicker. The packed depth is approximate.
namespace ik::gpu::stability {
struct Frame {
    TemporalHistory::Frame camera;
    int width{}, height{};
    struct Pixel {
        uint8_t y, depth;
    };
    std::vector<Pixel> pixels;
    void read(const uint8_t *rgba, int w, int h, int red) {
        width = w;
        height = h;
        pixels.resize(size_t(w) * h);
        for (auto &p : pixels) {
            p = {uint8_t((54 * rgba[red] + 183 * rgba[1] + 19 * rgba[2 - red]) >> 8), rgba[3]};
            rgba += 4;
        }
    }
    const Pixel &at(int x, int y) const { return pixels[y * width + x]; }
    static bool geometry(int code) { return code >= 4 && code <= 248; }

    // Reject silhouettes, disocclusions, tracked actors, water and sky.
    bool trace(const M &to, glm::vec4 point, F2 origin, float &luma, float &travel) const {
        auto q = to * point;
        if (!(q.w > .038f))
            return false;
        F2 uv = F2(.5f) + F2(q) / q.w * F2(.5f, -.5f);
        F2 xy = uv * F2(width, height) - F2(.5f);
        if (!(xy.x >= 0 && xy.y >= 0 && xy.x < width - 1 && xy.y < height - 1))
            return false;
        travel = glm::distance(xy, origin);
        if (travel < .25f || travel > 32.f)
            return false;
        int x = int(xy.x), y = int(xy.y);
        float code = (5.f + std::log2(q.w)) * (255.f / 18.f);
        auto &a = at(x, y), &b = at(x + 1, y), &c = at(x, y + 1), &d = at(x + 1, y + 1);
        for (auto k : {a.depth, b.depth, c.depth, d.depth})
            if (!geometry(k) || std::abs(float(k) - code) > 1.35f)
                return false;
        float u = xy.x - x, v = xy.y - y;
        luma = std::lerp(std::lerp(float(a.y), float(b.y), u), std::lerp(float(c.y), float(d.y), u), v);
        return true;
    }
};

struct Measure {
    unsigned samples{}, tails{};
    double residual{}, detail{}, travel{};
};

inline Measure compare(const Frame &a, const Frame &b, const Frame &c, int left, int top, int right,
                       int bottom) {
    if (a.width != b.width || c.width != b.width || a.height != b.height || c.height != b.height ||
        !b.camera.follows(a.camera) || !c.camera.follows(b.camera))
        throw std::runtime_error("Rupture de trajectoire pendant le contrôle temporel");
    TemporalHistory transforms;
    transforms.current = b.camera;
    transforms.previous = a.camera;
    M old = transforms.reprojection();
    transforms.previous = c.camera;
    M next = transforms.reprojection();
    Measure m;
    for (int y = top; y < bottom; y += 4)
        for (int x = left; x < right; x += 4) {
            auto pixel = b.at(x, y);
            if (!Frame::geometry(pixel.depth))
                continue;
            float depth = std::exp2(pixel.depth * (18.f / 255.f) - 5.f);
            F2 origin(x, y);
            F2 ndc = ((origin + .5f) / F2(b.width, b.height) - .5f) * F2(2, -2);
            glm::vec4 point(ndc * depth, depth, 1);
            float prev, future, back, fwd;
            if (!a.trace(old, point, origin, prev, back) || !c.trace(next, point, origin, future, fwd))
                continue;
            float d = std::abs(prev - 2.f * pixel.y + future);
            m.residual += d;
            m.tails += d > 16.f;
            m.travel += .5 * (back + fwd);
            m.detail +=
                .5 * (std::abs(int(b.at(x + 1, y).y) - pixel.y) + std::abs(int(b.at(x, y + 1).y) - pixel.y));
            ++m.samples;
        }
    return m;
}
} // namespace ik::gpu::stability
