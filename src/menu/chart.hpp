#pragma once
#include "canvas.hpp"
#include "model.hpp"

namespace ik::menu {
// launch_charts.py bakes the same north-up extent as the core and east road tiles.
// World X points east, Z south. Never use probe.y (ray origin) as altitude.
struct Chart {
    Rect frame;
    float x, z, metres;
    std::vector<Rect> pins;
    // With the Faubourg in the overview, 2x would merge adjacent Louvre pins.
    static constexpr int magnification(int map, int zoom) {
        return !map && zoom ? 3 * zoom : (1 << zoom);
    }
    Chart(Rect r, int map, int focus, int zoom) : frame(r) {
        const auto pads = sites(map);
        V lo = pads.front().probe, hi = lo;
        for (auto &pad : pads) {
            lo = glm::min(lo, pad.probe);
            hi = glm::max(hi, pad.probe);
        }
        auto centre = zoom ? pads[focus].probe : (lo + hi) * .5;
        x = centre.x;
        z = centre.z;
        metres = std::max((hi.x - lo.x) / (r.w - 108), (hi.z - lo.z) / (r.h - 94)) / magnification(map, zoom);
        // A close view near the edge should not expose empty space beyond the atlas.
        const float half = map ? 7800 : 5120, origin = map ? 0 : 3072;
        const float mx = std::max(0.f, half - frame.w * metres / 2);
        const float mz = std::max(0.f, (map ? 7800 : 4096) - frame.h * metres / 2);
        x = std::clamp(x, origin - mx, origin + mx);
        z = std::clamp(z, -mz, mz);
        for (auto &site : pads) {
            pins.push_back({frame.x + frame.w * .5f + float(site.probe.x - x) / metres - 15,
                            frame.y + frame.h * .5f + float(site.probe.z - z) / metres - 15, 30, 30});
        }
        // The two views of the Sacré-Cœur start only 12 metres apart.
        // Keep the focused point at its exact zoomed coordinates, moving
        // neighbouring labels out of the selected hit area.
        for (size_t pass = 0; pass < pins.size(); ++pass) {
            bool moved = false;
            for (size_t i = 0; i < pins.size(); ++i)
                for (size_t j = 0; j < i; ++j) {
                    auto &a = pins[i], &b = pins[j];
                    const float dx = a.x - b.x, dy = a.y - b.y;
                    const float overlap = 34.f - std::max(std::abs(dx), std::abs(dy));
                    if (overlap < .25f)
                        continue;
                    moved = true;
                    const float weight = zoom && int(i) == focus ? 0.f :
                                         zoom && int(j) == focus ? 1.f : .5f;
                    if (std::abs(dx) > std::abs(dy)) {
                        float shift = std::copysign(overlap, dx);
                        a.x += weight * shift;
                        b.x -= (1.f - weight) * shift;
                    } else {
                        float shift = std::copysign(overlap, dy);
                        a.y += weight * shift;
                        b.y -= (1.f - weight) * shift;
                    }
                }
            if (!moved)
                break;
        }
    }
    bool shown(Rect pin) const {
        return pin.x >= frame.x && pin.y >= frame.y && pin.x + pin.w <= frame.x + frame.w &&
               pin.y + pin.h <= frame.y + frame.h;
    }
    void paint(Canvas &c, int map) const {
        const auto &pic = c.art.chart(map);
        if (pic.rgb.empty()) {
            c.box(frame, 0x1a3245);
            c.label(tr("Fond de carte indisponible", "Map background unavailable"), frame.x + frame.w / 2,
                    frame.y + 25, 14, muted, Regular, .5);
            return;
        }
        const float span = map ? 15600 : 10240, origin = map ? 0 : 3072;
        const float verticalSpan = map ? 15600 : 8192;
        const float dx = metres / c.scale * pic.w / span;
        const float u = ((x - origin - frame.w * metres / 2) / span + .5f) * pic.w;
        const float v = ((z - frame.h * metres / 2) / verticalSpan + .5f) * pic.h;
        int left = c.px(frame.x), top = c.px(frame.y);
        for (int j = top; j < c.px(frame.y + frame.h); j++) {
            float t = v + (j - top) * dx;
            for (int i = left; i < c.px(frame.x + frame.w); i++) {
                float s = u + (i - left) * dx;
                const unsigned a = unsigned((s - std::floor(s)) * 256),
                               b = unsigned((t - std::floor(t)) * 256);
                Color upper = blend(pic.at(s + 1, t), pic.at(s, t), a);
                Color lower = blend(pic.at(s + 1, t + 1), pic.at(s, t + 1), a);
                c.point(i, j, blend(lower, upper, b));
            }
        }
    }
};

inline void beacon(Canvas &c, Rect r, int index, bool active, bool chosen) {
    const float x = r.x + 15, y = r.y + 15;
    auto disk = [&](float radius, Color color, float a = 1.f) {
        c.box({x - radius, y - radius, 2 * radius, 2 * radius}, color, a, radius);
    };
    Color tone = active ? mint : chosen ? amber : text;
    if (active)
        disk(23, mint, .27f);
    disk(15, ink);
    disk(13, tone);
    if (!active && !chosen)
        disk(11.5f, 0x112131);
    c.label(std::to_string(index + 1), x, y + 5, 14, active || chosen ? ink : text, Bold, .5);
}
} // namespace ik::menu
