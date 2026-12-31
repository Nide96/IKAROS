#pragma once
#include "canvas.hpp"
#include "model.hpp"
#include "paris_outline.hpp"

namespace ik::menu {
// launch_charts.py bakes the same north-up extent as the core and east road tiles.
// World X points east, Z south. Never use probe.y (ray origin) as altitude.
// An independent north strip preserves the core chart's coordinates and
// the original 32 × 32 aerial tile numbering. Its source is a street plan,
// not an orthophoto. Decode it lazily only for frames containing the strip.
struct NeyChart {
    static constexpr int x0 = 1536, z0 = -4864, width = 4608, height = 768;
    Photo plan, overview;
    NeyChart() {
        plan.readShot(resource("assets/paris/ney.png").string());
        if (plan.w != width || plan.h != height) {
            plan = {};
            return;
        }
        // Match the existing launch atlas's four-metre pitch and contrast.
        overview.w = width / 4;
        overview.h = height / 4;
        overview.rgb.resize(overview.w * overview.h * 3);
        constexpr int bg[] = {24, 42, 59};
        for (int j = 0; j < overview.h; ++j)
            for (int i = 0; i < overview.w; ++i) {
                int sum[3]{};
                for (int v = 0; v < 4; ++v) {
                    const auto *p = plan.rgb.data() + ((j * 4 + v) * width + i * 4) * 3;
                    for (int u = 0; u < 12; ++u)
                        sum[u % 3] += p[u];
                }
                for (int k = 0; k < 3; ++k) {
                    const int value = (sum[k] + 8) / 16;
                    overview.rgb[(j * overview.w + i) * 3 + k] =
                        uint8_t(std::clamp(value + (value - bg[k]) / 2, 0, 255));
                }
            }
    }
    static const NeyChart &get() {
        static const NeyChart chart;
        return chart;
    }
    static Color sample(const Photo &p, float x, float z) {
        const auto fx = unsigned((x - std::floor(x)) * 256), fz = unsigned((z - std::floor(z)) * 256);
        Color upper = blend(p.at(x + 1, z), p.at(x, z), fx);
        Color lower = blend(p.at(x + 1, z + 1), p.at(x, z + 1), fx);
        return blend(lower, upper, fz);
    }
};
struct Chart {
    Rect frame;
    float x, z, metres;
    std::vector<Rect> pins;
    // 32 core columns plus 10 eastern columns of 256 metres.
    static constexpr float parisSpan = 42.f * 256, parisOrigin = parisSpan * .5f - 2048;
    // With the Faubourg in the overview, 2x would merge adjacent Louvre pins.
    static constexpr int magnification(int map, int zoom) {
        return !map && zoom ? 3 << (zoom - 1) : (1 << zoom);
    }
    // Route and thumbnails must include intermediate bends, even when they
    // extend past the first/last timing gate or a sector restart.
    template<class Visit>
    static void routePoints(const CityTrial &trial, int sector, Visit visit) {
        const int first = trial.markForGate(sector);
        auto follow = [&](const auto &nodes, const auto &marks) {
            for (int i = marks.at(first); i < int(nodes.size()); ++i)
                visit(nodes[i]);
        };
        if (trial.cathedral())
            follow(cathedrale::nodes, cathedrale::marks);
        else if (trial.tunnel())
            follow(tuileries_trial::nodes, tuileries_trial::marks);
        else if (trial.sentier())
            follow(sentier::nodes, sentier::marks);
        else if (trial.ventre())
            follow(ventre::nodes, ventre::marks);
        else if (trial.circuit())
            follow(verrieres::nodes, verrieres::marks);
        else
            for (int i = first; i < trial.markCount(); ++i)
                visit(trial.mark(i));
    }
    static std::pair<V, V> routeBounds(const CityTrial &trial, int sector) {
        V lo = trial.startPosition(sector), hi = lo;
        routePoints(trial, sector, [&](V p) {
            lo = glm::min(lo, p);
            hi = glm::max(hi, p);
        });
        return {lo, hi};
    }
    Chart(Rect r, int map, int focus, int zoom, const Model *plan = nullptr) : frame(r) {
        auto position = [&](int i) {
            if (plan && plan->filter == Model::Timed) {
                int id = plan->chartCourse(i);
                if (id >= 0)
                    return cityTrials[id].startPosition(i == plan->popup ? plan->sector : 0);
            }
            return sites(map)[plan ? plan->chartPad(i) : i].probe;
        };
        const auto pads = sites(map);
        V lo = pads.front().probe, hi = lo;
        for (auto &pad : pads) {
            lo = glm::min(lo, pad.probe);
            hi = glm::max(hi, pad.probe);
        }
        // Include the playable district beyond the last numbered pad.
        if (!map && !zoom) {
            lo = glm::min(lo, V(-1952, 0, -4610));
            hi = glm::max(hi, V(8350, 0, 4000));
        }
        auto centre = zoom ? position(focus) : (lo + hi) * .5;
        float fit = 0;
        if (zoom && plan && plan->filter == Model::Timed) {
            const int id = plan->chartCourse(focus);
            if (id >= 0 && cityTrials[id].circuit()) {
                auto [a, b] = routeBounds(cityTrials[id], focus == plan->popup ? plan->sector : 0);
                centre = (a + b) * .5;
                fit = std::max(float(b.x - a.x) / (r.w - 150), float(b.z - a.z) / (r.h - 136));
            }
        }
        x = centre.x;
        z = centre.z;
        // Perth's northern roof sits directly below the command hints.
        const float padding = map ? 134.f : 94.f;
        metres =
            std::max((hi.x - lo.x) / (r.w - 108), (hi.z - lo.z) / (r.h - padding)) / magnification(map, zoom);
        metres = std::max(metres, fit);
        if (plan && zoom) {
            x += plan->panX * metres;
            z += plan->panY * metres;
        }
        constrain(map);
        for (int i = 0; i < int(pads.size()); ++i)
            pins.push_back(project(position(i)));
        if (plan)
            for (int item : plan->matches)
                if (item >= int(pads.size())) {
                    if (item >= int(pins.size()))
                        pins.resize(item + 1);
                    pins[item] = project(position(item));
                }
        std::vector<bool> visible(pins.size(), !plan);
        if (plan)
            for (int i : plan->matches)
                visible[i] = true;
        // The two views of the Sacré-Cœur start only 12 metres apart.
        // Keep the focused point at its exact zoomed coordinates, moving
        // neighbouring labels out of the selected hit area.
        for (size_t pass = 0; pass < pins.size(); ++pass) {
            bool moved = false;
            for (size_t i = 0; i < pins.size(); ++i)
                for (size_t j = 0; j < i; ++j) {
                    if (!visible[i] || !visible[j])
                        continue;
                    auto &a = pins[i], &b = pins[j];
                    const float dx = a.x - b.x, dy = a.y - b.y;
                    const float overlap = 34.f - std::max(std::abs(dx), std::abs(dy));
                    if (overlap < .25f)
                        continue;
                    moved = true;
                    const float weight = zoom && int(i) == focus ? 0.f : zoom && int(j) == focus ? 1.f : .5f;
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
            // A dense cluster at the edge can push a neighbour off the
            // overview. Keep its hit box inside, then resolve the remaining
            // overlap on the next pass. Zoomed views may pan past a marker.
            if (!zoom) {
                for (size_t i = 0; i < pins.size(); ++i) {
                    if (!visible[i])
                        continue;
                    auto &p = pins[i];
                    float px = std::clamp(p.x, frame.x, frame.x + std::max(0.f, frame.w - p.w));
                    float py = std::clamp(p.y, frame.y, frame.y + std::max(0.f, frame.h - p.h));
                    moved |= px != p.x || py != p.y;
                    p.x = px;
                    p.y = py;
                }
            }
            if (!moved)
                break;
        }
    }
    // Previews use geographic positions directly, without laying out a second set of hit targets.
    Chart(Rect r, V centre, float scale) : frame(r), x(centre.x), z(centre.z), metres(scale) {}
    void constrain(int map) {
        // A close view near the edge should not expose empty space beyond the atlas.
        const float half = map ? 7800 : parisSpan * .5f, origin = map ? 0 : parisOrigin;
        const float mx = std::max(0.f, half - frame.w * metres / 2);
        const float mz = std::max(0.f, (map ? 7800 : 4096) - frame.h * metres / 2);
        x = std::clamp(x, origin - mx, origin + mx);
        // The northern strip is above the original centred atlas.
        const float north = map ? -mz : std::min(-305.f, -4864.f + frame.h * metres / 2);
        z = std::clamp(z, north, mz);
    }
    Rect project(V p) const {
        return {frame.x + frame.w * .5f + float(p.x - x) / metres - 15,
                frame.y + frame.h * .5f + float(p.z - z) / metres - 15, 30, 30};
    }
    V unproject(float px, float py) const {
        return {x + (px - frame.x - frame.w * .5f) * metres, 0., z + (py - frame.y - frame.h * .5f) * metres};
    }
    // Hide the square cut-outs at the ends of the offline raster. Intersect
    // each pixel row with the same outer curve the pilot sees in flight.
    void maskExterior(Canvas &c) const {
        const int top = std::max(0, c.px(frame.y)), bottom = std::min(c.height, c.px(frame.y + frame.h));
        const int left = std::max(0, c.px(frame.x)), right = std::min(c.width, c.px(frame.x + frame.w));
        if (top >= bottom || left >= right)
            return;
        std::vector<std::vector<int>> cuts(bottom - top);
        const auto &outline = parisOutline();
        const F2 origin(frame.x + frame.w * .5f - x / metres, frame.y + frame.h * .5f - z / metres);
        F2 a = (origin + outline.front() / metres) * c.scale;
        for (size_t i = 1; i < outline.size(); ++i) {
            const F2 b = (origin + outline[i] / metres) * c.scale;
            const int start = std::max(top, int(std::ceil(std::min(a.y, b.y) - .5f)));
            const int end = std::min(bottom, int(std::ceil(std::max(a.y, b.y) - .5f)));
            for (int j = start; j < end; ++j) {
                const float u = a.x + (b.x - a.x) * ((j + .5f - a.y) / (b.y - a.y));
                cuts[j - top].push_back(std::clamp(int(std::round(u)), left, right));
            }
            a = b;
        }
        for (int j = top; j < bottom; ++j) {
            const auto row = c.pixels.begin() + size_t(j) * c.width;
            auto &xs = cuts[j - top];
            std::sort(xs.begin(), xs.end());
            int start = left;
            for (size_t i = 1; i < xs.size(); i += 2) {
                std::fill(row + start, row + xs[i - 1], 0x182a3b);
                start = xs[i];
            }
            std::fill(row + start, row + right, 0x182a3b);
        }
    }
    void border(Canvas &c) const {
        const F2 half(frame.w * .5f - 2, frame.h * .5f - 2);
        const F2 mid(frame.x + frame.w * .5f, frame.y + frame.h * .5f);
        parisBorder({x, z}, half, metres, [&](F2 a, F2 b) {
            const int n = std::max(1, int(glm::length(b - a) / 24.f));
            for (int i = 0; i < n; ++i) {
                const auto p = mid + glm::mix(a, b, float(i) / n);
                const auto q = mid + glm::mix(a, b, float(i + 1) / n);
                c.line(p.x, p.y, q.x, q.y, 2, 0xff9986);
            }
        });
    }
    void route(Canvas &c, const CityTrial &trial, int sector) const {
        const int first = trial.markForGate(sector);
        // Draw the whole outline before the coloured line so short segments
        // in the patio never cover the preceding segment's centre.
        for (bool outline : {true, false}) {
            auto previous = project(trial.startPosition(sector));
            routePoints(trial, sector, [&](V point) {
                const auto next = project(point);
                if (shown(next) && shown(previous))
                    c.line(previous.x + 15, previous.y + 15, next.x + 15, next.y + 15,
                           outline ? 5 : 2, outline ? ink : amber);
                previous = next;
            });
        }
        for (int i = first; i < trial.markCount(); ++i) {
            const auto gate = project(trial.mark(i));
            if (!shown(gate))
                continue;
            if (trial.timedGate(i) < 0) {
                c.box({gate.x + 12, gate.y + 12, 6, 6}, text, 1, 3);
            } else {
                c.box({gate.x + 10, gate.y + 10, 10, 10}, amber, 1, 5);
                c.box({gate.x + 12, gate.y + 12, 6, 6}, ink, 1, 3);
            }
        }
    }
    bool shown(Rect pin) const {
        return pin.x >= frame.x && pin.y >= frame.y && pin.x + pin.w <= frame.x + frame.w &&
               pin.y + pin.h <= frame.y + frame.h;
    }
    void paint(Canvas &c, int map) const { paint(c, map, frame); }
    // The full-window chart continues underneath the floating list. Only frame can contain pins.
    void paint(Canvas &c, int map, Rect bounds) const {
        const auto &pic = c.art.chart(map);
        if (pic.rgb.empty()) {
            c.box(bounds, 0x1a3245);
            c.label(tr("Fond de carte indisponible", "Map background unavailable"), frame.x + frame.w / 2,
                    frame.y + 65, 14, muted, Regular, .5);
            return;
        }
        const float span = map ? 15600 : parisSpan, origin = map ? 0 : parisOrigin;
        const float verticalSpan = map ? 15600 : 8192;
        const float dx = metres / c.scale * pic.w / span;
        const float u = ((x - origin + (bounds.x - frame.x - frame.w / 2) * metres) / span + .5f) * pic.w;
        const float v = ((z + (bounds.y - frame.y - frame.h / 2) * metres) / verticalSpan + .5f) * pic.h;
        const int left = c.px(bounds.x), top = c.px(bounds.y);
        const int right = c.px(bounds.x + bounds.w), bottom = c.px(bounds.y + bounds.h);
        const Photo *north = !map && v < 0.f ? &NeyChart::get().overview : nullptr;
        for (int j = top; j < bottom; j++) {
            float t = v + (j - top) * dx;
            if (t < 0.f && north && t >= -north->h) {
                for (int i = left; i < right; ++i) {
                    const float nx = u + (i - left) * dx - (NeyChart::x0 + 2048) / 4;
                    c.point(i, j, nx >= 0.f && nx < north->w
                                      ? NeyChart::sample(*north, nx, t + north->h) : 0x182a3b);
                }
                continue;
            }
            for (int i = left; i < right; i++) {
                float s = u + (i - left) * dx;
                // Do not stretch the last streets across unused space on wide screens.
                if (s < 0 || s >= pic.w || t < 0 || t >= pic.h) {
                    c.point(i, j, 0x182a3b);
                    continue;
                }
                const unsigned a = unsigned((s - std::floor(s)) * 256),
                               b = unsigned((t - std::floor(t)) * 256);
                Color upper = blend(pic.at(s + 1, t), pic.at(s, t), a);
                Color lower = blend(pic.at(s + 1, t + 1), pic.at(s, t + 1), a);
                c.point(i, j, blend(lower, upper, b));
            }
        }
    }
};

inline void beacon(Canvas &c, Rect r, int index, bool active, bool chosen, bool timed = false) {
    const float x = r.x + 15, y = r.y + 15;
    auto disk = [&](float radius, Color color, float a = 1.f) {
        c.box({x - radius, y - radius, 2 * radius, 2 * radius}, color, a, radius);
    };
    Color tone = timed ? amber : active || chosen ? mint : 0x80caff;
    if (active)
        disk(21, tone, .32f);
    disk(15, ink);
    disk(13, tone);
    if (!active && !chosen)
        disk(11.f, 0x112131);
    c.label(std::to_string(index + 1), x, y + 5, 14, active || chosen ? ink : timed ? amber : text, Bold, .5);
}
} // namespace ik::menu
