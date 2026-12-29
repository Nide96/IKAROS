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
        const float half = map ? 7800 : 5120, origin = map ? 0 : 3072;
        const float mx = std::max(0.f, half - frame.w * metres / 2);
        const float mz = std::max(0.f, (map ? 7800 : 4096) - frame.h * metres / 2);
        x = std::clamp(x, origin - mx, origin + mx);
        z = std::clamp(z, -mz, mz);
    }
    Rect project(V p) const {
        return {frame.x + frame.w * .5f + float(p.x - x) / metres - 15,
                frame.y + frame.h * .5f + float(p.z - z) / metres - 15, 30, 30};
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
        const float span = map ? 15600 : 10240, origin = map ? 0 : 3072;
        const float verticalSpan = map ? 15600 : 8192;
        const float dx = metres / c.scale * pic.w / span;
        const float u = ((x - origin + (bounds.x - frame.x - frame.w / 2) * metres) / span + .5f) * pic.w;
        const float v = ((z + (bounds.y - frame.y - frame.h / 2) * metres) / verticalSpan + .5f) * pic.h;
        const int left = c.px(bounds.x), top = c.px(bounds.y);
        const int right = c.px(bounds.x + bounds.w), bottom = c.px(bounds.y + bounds.h);
        for (int j = top; j < bottom; j++) {
            float t = v + (j - top) * dx;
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
