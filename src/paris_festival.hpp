#pragma once
#include "mesh.hpp"

namespace ik::festival {
// Search corridors in local Paris coordinates. Always snap both cable ends
// to the actual lamp inventory. IKL1 order may change when the map is rebuilt.
struct Row {
    F first, last;
    float riser = 0.f; // rigid extension above low lanterns
    bool avenue = false;
};
inline constexpr Row rows[]{
    {{2552.3f, 12.3f, -1006.7f}, {3286.4f, 13.1f, -639.5f}}, // Rivoli · Tuileries
    {{3350.6f, 12.6f, -607.3f}, {3416.0f, 12.6f, -574.8f}},
    {{3437.4f, 12.6f, -564.1f}, {3581.4f, 13.0f, -492.0f}},             // Rivoli · Louvre
    {{3019.6f, 14.2f, -1606.5f}, {3084.3f, 14.4f, -1549.9f}},           // Opéra
    {{3084.3f, 14.4f, -1549.9f}, {3106.4f, 13.5f, -1469.4f}},           // Opéra
    {{2550.6f, 12.4f, -450.8f}, {2571.0f, 12.5f, -441.3f}},             // Orsay
    {{2549.3f, 9.0f, -457.9f}, {2584.8f, 8.9f, -442.9f}},               // Orsay
    {{4223.0f, 11.8f, 302.9f}, {4189.7f, 11.8f, 387.9f}, 1.65f},        // Notre-Dame
    {{113.1f, 16.9f, -394.4f}, {96.3f, 16.9f, -377.5f}},                // Iéna · Trocadéro
    {{230.1f, 16.9f, -278.9f}, {213.1f, 16.9f, -261.4f}},               // Iéna · Eiffel
    {{273.3f, 16.5f, -236.3f}, {256.6f, 16.5f, -219.0f}},               // Quai Branly
    {{3793.4f, 15.4f, -162.0f}, {3835.4f, 16.5f, -149.9f}, 1.65f},      // Pont Neuf
    {{3808.1f, 15.3f, -182.5f}, {3848.1f, 16.1f, -167.5f}, 1.65f},      // Pont Neuf
    {{3882.5f, 102.6f, -3316.0f}, {3889.0f, 100.7f, -3231.6f}, 1.65f},  // Sacré-Cœur
    {{4032.3f, 35.8f, 1149.7f}, {4005.0f, 35.5f, 1163.2f}},             // Panthéon
    {{3963.7f, 35.1f, 1175.7f}, {3987.4f, 35.5f, 1183.8f}},             // Panthéon
    {{3987.4f, 35.5f, 1183.8f}, {4014.0f, 36.4f, 1236.2f}},             // Panthéon
    {{2235.4f, 9.5f, -941.8f}, {2229.9f, 9.6f, -931.0f}, 1.65f},        // Concorde
    {{2223.1f, 9.6f, -961.3f}, {2235.4f, 9.5f, -941.8f}, 1.65f},        // Concorde
    {{2336.1f, 9.5f, -892.3f}, {2349.9f, 9.4f, -898.8f}, 1.65f},        // Concorde
    {{3230.2f, 10.5f, -360.8f}, {3195.1f, 10.5f, -373.3f}, 1.65f},      // Louvre
    {{3868.2f, 16.4f, -137.4f}, {3898.9f, 16.1f, -124.7f}, 1.65f},      // Pont Neuf
    {{486.2f, 33.9f, -1852.1f}, {471.8f, 33.8f, -1824.4f}, 3.4f, true}, // Champs-Élysées
    {{513.6f, 33.1f, -1838.6f}, {498.8f, 33.1f, -1811.2f}, 3.4f, true}, // Champs-Élysées
    {{557.6f, 31.9f, -1817.0f}, {546.3f, 31.8f, -1787.8f}, 3.4f, true}, // Champs-Élysées
};

// The north side of Rivoli has no standards opposite the Tuileries. Attach
// transverse lights to the outside of the lower railing. Station, depth
// and elevation are in the same frame as the IKA1 contact mesh. Station
// 174.5 lies outside the surveyed fronts and keeps its masonry anchor.
inline F cornice(F lamp) {
    constexpr F origin(2911.326, 0, -841.765), axis(.89396337, 0, .44814004);
    constexpr F anchors[]{
        {-394.8f, -5.765f, 14.853f}, {-343.8f, -4.871f, 14.897f}, {-293.4f, -4.839f, 14.897f},
        {-241.2f, -4.843f, 14.783f}, {-192.1f, -4.772f, 14.783f}, {-148.f, -4.844f, 14.836f},
        {-97.3f, -4.774f, 14.836f},  {-49.3f, -4.789f, 14.836f},  {-26.7f, -4.803f, 14.836f},
        {-1.5f, -4.739f, 15.023f},   {23.6f, -4.799f, 15.023f},   {75.f, -4.791f, 15.006f},
        {123.9f, -4.780f, 15.006f},  {174.5f, -5.68f, 14.75f},    {245.4f, -5.246f, 15.244f},
        {323.3f, -5.176f, 15.244f}};
    float along = glm::dot(lamp - origin, axis);
    for (auto a : anchors)
        if (abs(along - a.x) < .45f)
            return origin + along * axis + a.y * F(-axis.z, 0, axis.x) + a.z * U;
    return lamp;
}

struct Span {
    F a, b;
    bool crossing;
    float riser = 0.f;
    F at(float u) const {
        float sag = crossing ? (riser > 0.f ? .82f : 1.8f) : .52f;
        return glm::mix(a, b, u) - U * (4.f * sag * u * (1.f - u));
    }
};

template <typename Callback>
inline void spans(F eye, float range, const std::vector<F> &lamps, Callback visit) {
    // At most a few dozen nearby anchors. Never connect adjacent rows,
    // a line across a side street, or a gap left by missing map assets.
    std::vector<F> poles, nearby;
    bool gathered = false;
    for (const Row &row : rows) {
        F delta = row.last - row.first;
        float len = glm::length(delta);
        F axis = delta / len;
        auto station = [&](F p) { return glm::dot(p - row.first, axis); };
        if (glm::length(eye - row.first - clamp(station(eye), 0.f, len) * axis) > range + 32.f)
            continue;
        if (!gathered) {
            for (F p : lamps)
                if (abs(p.x - eye.x) < range + 32 && abs(p.z - eye.z) < range + 32)
                    nearby.push_back(p);
            gathered = true;
        }
        poles.clear();
        for (F p : nearby) {
            F offset = p - row.first;
            if (abs(offset.x) > abs(delta.x) + 2 || abs(offset.z) > abs(delta.z) + 2)
                continue;
            float s = station(p);
            if (s >= -.5f && s <= len + .5f && glm::length(offset - s * axis) < 1.6f)
                poles.push_back(p);
        }
        std::sort(poles.begin(), poles.end(), [&](F a, F b) { return station(a) < station(b); });
        auto submit = [&](Span cable) {
            float d = glm::length(cable.at(.5f) - eye);
            if (d < range)
                visit(cable, d);
        };
        for (size_t i = 0; i < poles.size(); ++i) {
            F p = poles[i];
            if (&row == rows) {
                F wall = cornice(p);
                if (wall != p)
                    submit({p - 1.24f * U, wall, true});
            }
            if (!i)
                continue;
            F q = poles[i - 1];
            float gap = glm::length(p - q);
            if (gap > 6.f && gap < (row.avenue ? 33.f : 31.f) && abs(p.y - q.y) < 1.3f) {
                F offset = U * (row.riser - .36f);
                submit({q + offset, p + offset, row.avenue, row.riser});
            }
        }
    }
}

constexpr float light = 8.f;
constexpr F gold(1.09, .72, .24), pearl(1.05, .935, .73), fir(.05, .29, .17), ruby(.91, .065, .09);

// Octahedral glass lights are visible from above and in the water reflection.
inline void bulb(Mesh &mesh, F p, float r, F color) {
    unsigned base = mesh.v.size();
    for (F axis : {U, -U, X, Z, -X, -Z})
        mesh.add(p + axis * r, axis, color, light);
    for (unsigned i = 0; i < 4; i++) {
        unsigned a = base + 2 + i, b = base + 2 + (i + 1) % 4;
        mesh.face(base, b, a);
        mesh.face(base + 1, a, b);
    }
}

inline void star(Mesh &mesh, F p, F x, float radius, F color) {
    F n = glm::cross(x, U);
    unsigned first = mesh.add(p + .18f * radius * n, n, pearl, light);
    for (unsigned i = 0; i < 10; i++) {
        float alpha = float(pi / 5) * i;
        F direction = x * sinf(alpha) + U * cosf(alpha);
        mesh.add(p + direction * (radius * (i % 2 ? .43f : 1.f)), n, i % 2 ? color * .81f : color, light);
        mesh.face(first, first + 1 + i, first + 1 + (i + 1) % 10);
    }
}

inline void wreath(Mesh &mesh, F p, F x, float r, bool detail) {
    int count = detail ? 20 : 12;
    F n = glm::cross(x, U);
    mesh.band(p, x, U, r * .69f, r, fir, 0, count);
    mesh.band(p, x, U, r, r * 1.1f, gold, light, count);
    for (float side : {-1.f, 1.f}) {
        F ribbon = p + .84f * r * U + .035f * n, tip = ribbon + .43f * r * side * x;
        mesh.tri(ribbon, tip + .22f * r * U, tip - .22f * r * U, ruby);
        if (detail)
            mesh.tri(ribbon, tip - .42f * r * U, ribbon + r * (.12f * side * x - .54f * U), ruby);
    }
    F hook = p + .58f * r * U;
    mesh.quad(hook - .014f * x, hook + .014f * x, hook + .014f * x + .12f * r * U,
              hook - .014f * x + .12f * r * U, gold, light);
    star(mesh, p, x, r * .58f, pearl);
    if (detail)
        for (int i = 1; i < 10; ++i) {
            float a = float(pi / 5) * i;
            bulb(mesh, p + .84f * r * (x * sinf(a) + U * cosf(a)), r * .135f, i % 2 ? gold : ruby);
        }
}

inline void decorate(Mesh &mesh, const Span &span, float distance, double t, int quality) {
    F line = span.b - span.a;
    float length = glm::length(line);
    F x = glm::normalize(F(line.x, 0, line.z)), normal = glm::cross(x, U);
    bool detail = distance < 38 + quality * 18;
    float phase = float(fmod(t * 1.62, 2 * pi)) + float(fmod(span.a.x * .47 + span.a.z * .61, 2 * pi));
    float glow = .93f + .07f * sinf(phase);
    int steps = detail ? 12 : 8;
    // Two perpendicular ribbons keep a nonzero footprint in an overhead dive.
    float halfWidth = clamp(distance * .00064f, .038f, .099f);
    F prev = span.a;
    for (int i = 1; i <= steps; i++) {
        F next = span.at(float(i) / steps);
        for (F offset : {halfWidth * U, halfWidth * normal})
            mesh.quad(prev - offset, next - offset, next + offset, prev + offset, fir);
        prev = next;
    }
    int bulbs = 2 * int(length * .54f);
    float size = clamp(distance * .00145f, .104f, .208f);
    for (int i = 0; i < bulbs; i++) {
        float u = (i + .5f) / bulbs;
        F tint = i % 6 == 0 ? ruby : i % 3 == 0 ? pearl : gold;
        float pulse = .91f + .09f * sinf(phase - 9.f * u);
        bulb(mesh, span.at(u) - U * (.56f * size), size, tint * pulse);
    }
    float radius = span.crossing ? .68f : .41f;
    F center = span.at(.5f) - U * radius;
    if (span.crossing) {
        wreath(mesh, center, x, radius, detail);
        for (float u : {.24f, .76f})
            star(mesh, span.at(u) - U * .45f, x, .45f, gold * glow);
    } else {
        star(mesh, center, x, radius, gold * glow);
    }
}

inline void append(Mesh &mesh, F eye, double seconds, int quality, const std::vector<F> &lamps) {
    float range = quality == 0 ? 82.f : quality == 1 ? 137.f : 193.f;
    std::vector<F> extensions;
    spans(eye, range, lamps, [&](const Span &span, float distance) {
        if (span.riser > 0.f) {
            for (F top : {span.a, span.b}) {
                if (std::find(extensions.begin(), extensions.end(), top) != extensions.end())
                    continue;
                extensions.push_back(top);
                mesh.tubeBetween(top - (span.riser - .55f) * U, top, .048f, fir, 4);
                bulb(mesh, top, .13f, gold);
            }
        }
        decorate(mesh, span, distance, seconds, quality);
    });
}
} // namespace ik::festival
