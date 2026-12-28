#pragma once
#include "furniture_signs.hpp"

namespace ik::furniture {
// The static poses use the same local-to-world matrix as the traffic. The
// negative brake channel is the stationary-object depth tag, never a wheel.
template <class Actor>
inline unsigned draw(bool paris, F eye, F view, int quality, std::vector<Actor> *groups,
                     Mesh *signage = nullptr) {
    unsigned count = 0;
    struct Board {
        const Item *item = nullptr;
        float distance = 34.f;
    };
    std::array<Board, 4> visible{};
    visit(paris, eye, 250.f, [&](const Item &i) {
        F d = i.position - eye;
        const float distance = glm::length(d);
        const bool tall = i.extent().y > 2.f;
        const float end = tall ? 250.f : 139.f;
        if (distance >= end || glm::dot(view, d) < -.72f * distance - 4.f)
            return;
        const bool fine = distance < (tall ? 41.f : 27.f) + quality * (tall ? 16.f : 9.f);
        const auto fade = -float(sm(end * .77f, end, distance));
        groups[2 * int(i.modelKind()) + int(fine)].push_back({glm::vec4(i.position, fade), glm::vec4(i.axis, -1.f)});
        if (signage && i.stop && distance < visible.back().distance && glm::dot(i.axis, d) < -.15f) {
            Board next{&i, distance};
            for (auto &b : visible)
                if (b.distance > next.distance)
                    std::swap(b, next);
        }
        ++count;
    });
    for (const auto &b : visible)
        if (b.item)
            detail::board(*signage, *b.item, b.distance);
    return count;
}

namespace detail {
inline bool touches(const Item &item, ActorProbe &b) {
    using enum Kind;
    auto box = [&](V c, V s) { return b.box(c, s * .5); };
    auto line = [&](V a, V d, double r) { return b.capsule(a, d, r); };
    switch (item.kind) {
    case Bench:
    case QuayBench:
    case Short:
    case Seat: {
        const bool bare = item.kind == Seat;
        const double w = item.kind == Short ? .714 : .966;
        if (box({0, .429, .012}, {2 * w, .062, .494}))
            return true;
        if (!bare && box({0, .765, -.232}, {2 * w, .394, .122}))
            return true;
        for (double x : {-w + .168, w - .168}) {
            if (box({x, .374, 0}, {.084, .064, .527}))
                return true;
            for (double s : {-.182, .182})
                if (line({x, -.027, s}, {x, .371, .63 * s}, .039))
                    return true;
            if (!bare && (line({x, .314, -.147}, {x, .972, -.281}, .03) ||
                          line({x, .444, .174}, {x, .656, .143}, .026) ||
                          line({x, .66, .145}, {x, .652, -.212}, .024)))
                return true;
        }
        return false;
    }
    case Bollard:
    case Steel:
        return line({0, .015, 0}, {0, .898, 0}, item.kind == Steel ? .105 : .084) ||
               line({0, 0, 0}, {0, .091, 0}, .129);
    case Tulipe:
    case Bin:
        if (item.modelKind() == Tulipe)
            return line({0, .202, 0}, {0, .725, 0}, .198) ||
                   box({0, .915, 0}, {.414, .059, .414});
        return line({0, 0, -.214}, {0, 1.173, -.214}, .039) || line({0, .329, .024}, {0, .766, .024}, .19) ||
               box({0, 1.067, -.18}, {.176, .181, .019});
    case Recycle:
        return box({0, .523, 0}, {.566, 1.069, .495});
    case Rack:
    case Courier:
    case Cycle:
        for (double x : {-.789, 0., .789}) {
            for (double s : {-.366, .366})
                if (line({x, 0, s}, {x, .787, s}, .026))
                    return true;
            if (line({x, .809, -.33}, {x, .809, .33}, .026) || line({x, .348, -.362}, {x, .348, .362}, .014))
                return true;
        }
        if (item.kind == Cycle || item.kind == Courier) {
            if (item.modelKind() == Courier && box({.124, .875, .572}, {.37, .231, .316}))
                return true;
            for (double z : {-.544, .544}) {
                V hub(.124, .337, z), d = b.point - hub;
                d.x = 0;
                V p = hub + d * std::min(1., .317 / std::max(.0001, glm::length(d)));
                if (line(p, p, .021))
                    return true;
            }
            return line({.124, .337, .544}, {.123, 1.025, .295}, .022) ||
                   line({-.141, 1.026, .295}, {.387, 1.026, .295}, .017) ||
                   line({.124, .337, -.544}, {.123, .928, -.201}, .026) ||
                   line({.123, .801, -.169}, {.123, .765, .364}, .024) ||
                   line({.123, .765, .364}, {.122, .293, -.06}, .024) ||
                   line({.123, .801, -.169}, {.122, .293, -.06}, .024) ||
                   box({.123, .936, -.196}, {.122, .044, .211});
        }
        return false;
    case Shelter:
    case Stop: {
        for (double x : {-1.602, 1.602})
            if (box({x, 1.188, -.591}, {.104, 2.50, .118}) || box({x, 2.348, 0}, {.097, .153, 1.54}) ||
                line({x, 1.947, -.58}, {x, 2.348, .236}, .033))
                return true;
        for (double x : {-1.071, .475})
            if (box({x, .193, -.299}, {.084, .49, .249}))
                return true;
        for (double y : {.819, .952, 1.142, 2.295})
            if (line({-1.60, y, -.6}, {y < .83 || y > 2. ? 1.6 : .845, y, -.6},
                     y < .83 || y > 2. ? .05 : .018))
                return true;
        const double roof =
            item.kind == Stop ? 2.54 - .146 * std::min(.82, std::abs(b.point.z)) + .045 : 2.483;
        return box({0, roof, 0}, {3.766, .164, 1.643}) || box({0, 2.393, .796}, {3.769, .248, .071}) ||
               box({-1.255, 2.797, .608}, {.833, .41, .109}) ||
               box({-.374, .477, -.599}, {2.331, .586, .038}) ||
               box({1.198, 1.23, -.522}, {.733, 2.049, .196}) ||
               box({-1.128, 1.62, -.51}, {.747, 1.18, .168}) ||
               box({-.294, .432, -.299}, {1.879, .095, .405});
    }
    case Kiosk: {
        const double t =
            std::clamp(std::max(std::abs(b.point.x) / 1.47, std::abs(b.point.z) / 1.086), 0., 1.);
        const double roof = 3.407 - t * .667;
        return box({0, 1.311, 0}, {2.467, 2.617, 1.715}) || box({0, 1.029, .571}, {2.502, .087, .711}) ||
               box({0, 2.67, 0}, {2.989, .166, 2.222}) ||
               box({0, (2.74 + roof) * .5, 0}, {2.94, roof - 2.74, 2.172}) ||
               line({0, 3.349, 0}, {0, 3.481, 0}, .086);
    }
    default:
        return false;
    }
}
} // namespace detail
inline ActorHit contact(bool paris, V point, V radius) {
    ActorHit result;
    visit(paris, F(point), 4.3f + float(glm::length(radius)), [&](const Item &i) {
        if (result.cause)
            return;
        const V p = i.local(point), e(i.extent());
        if (p.y < -.12 - radius.y || p.y > e.y + radius.y || std::abs(p.x) > e.x + radius.x ||
            std::abs(p.z) > e.z + radius.z)
            return;
        ActorProbe b{p, radius};
        if (detail::touches(i, b)) {
            V n = b.normal;
            result = {"Impact avec le mobilier urbain",
                      glm::normalize(n.x * V(i.right()) + n.y * up + n.z * V(i.axis))};
        }
    });
    return result;
}
} // namespace ik::furniture
