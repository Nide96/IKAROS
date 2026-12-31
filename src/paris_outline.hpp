#pragma once
#include "perth.hpp"

namespace ik {
// The disk, canal and rounded eastern and northern districts all contain the seed.
// The old Nation corridor is entirely covered by the disk and the east.
// Each ray therefore exits the union once. Cache the outer contour only,
// so there is no internal border across République, Bastille or Nation.
inline const std::vector<F2> &parisOutline() {
    static const auto contour = [] {
        constexpr V seed(5500., 0., -1324.);
        auto rim = [&](double angle) {
            const V direction(std::cos(angle), 0., std::sin(angle));
            double lo = 0., hi = 10000.;
            for (int i = 0; i < 25; ++i) {
                const double r = (lo + hi) * .5;
                if (parisBoundary(seed + r * direction).gap >= 0.)
                    lo = r;
                else
                    hi = r;
            }
            return seed + lo * direction;
        };
        std::vector<F2> line;
        // Adapt at tight turns and joins. At the maximum street-planner
        // magnification a 3 cm chord error is less than half a logical pixel.
        auto arc = [&](auto &self, double a, V p, double b, V q, int depth) -> void {
            if (depth && (horiz(p - q) > 120. || std::abs(parisBoundary((p + q) * .5).gap) > .03)) {
                const double c = (a + b) * .5;
                const V m = rim(c);
                self(self, a, p, c, m, depth - 1);
                self(self, c, m, b, q, depth - 1);
            } else {
                line.emplace_back(q.x, q.z);
            }
        };
        const V first = rim(0.);
        line.emplace_back(first.x, first.z);
        V previous = first;
        constexpr double step = glm::two_pi<double>() / 64;
        for (int i = 0; i < 64; ++i) {
            const V next = i == 63 ? first : rim((i + 1) * step);
            arc(arc, i * step, previous, (i + 1) * step, next, 16);
            previous = next;
        }
        return line;
    }();
    return contour;
}

// Screen-space strokes relative to the centre of either map. The HUD
// and the launcher's CPU canvas use identical clipping at every zoom.
template <class Visit> void parisBorder(F2 centre, F2 half, float metres, Visit draw) {
    const auto &line = parisOutline();
    const F2 extent = half * metres;
    for (size_t i = 1; i < line.size(); ++i) {
        const F2 a = line[i - 1] - centre, b = line[i] - centre;
        if (glm::any(glm::greaterThan(glm::min(a, b), extent)) ||
            glm::any(glm::lessThan(glm::max(a, b), -extent)))
            continue;
        const F2 d = b - a;
        float lo = 0, hi = 1;
        for (int axis = 0; axis < 2; ++axis) {
            if (std::abs(d[axis]) < 1.e-6f)
                continue;
            const float l = (-extent[axis] - a[axis]) / d[axis], r = (extent[axis] - a[axis]) / d[axis];
            lo = std::max(lo, std::min(l, r));
            hi = std::min(hi, std::max(l, r));
        }
        if (lo < hi)
            draw((a + lo * d) / metres, (a + hi * d) / metres);
    }
}
} // namespace ik
