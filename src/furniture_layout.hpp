#pragma once
#include "actor_probe.hpp"
#include <algorithm>
#include <span>
#include <string_view>

namespace ik::furniture {
// +Z faces the street (the passenger on a bench looks along this axis).
// Footprints include overhangs. Clearance for actors is deliberately wider
// than the actual contact regions of the legs, seats and open shelters.
enum class Kind : unsigned char {
    Bench,
    QuayBench,
    Short,
    Seat,
    Shelter,
    Stop,
    Kiosk,
    Bin,
    Recycle,
    Bollard,
    Steel,
    Rack,
    Cycle,
    Courier,
    Tulipe,
    Count
};
constexpr int models = int(Kind::Count);
enum class Finish : unsigned char { Standard, Courier, Tulipe };
struct Item {
    F position, axis;
    Kind kind;
    unsigned char stop = 0;
    Finish finish = Finish::Standard;
    constexpr Kind modelKind() const {
        if (finish == Finish::Courier && kind == Kind::Cycle)
            return Kind::Courier;
        if (finish == Finish::Tulipe && kind == Kind::Bin)
            return Kind::Tulipe;
        return kind;
    }
    bool bench() const { return kind <= Kind::Seat; }
    F right() const { return {axis.z, 0, -axis.x}; }
    F at(float x, float y, float z) const { return position + right() * x + F(0, y, 0) + axis * z; }
    V local(V p) const {
        V d = p - V(position);
        return {glm::dot(d, V(right())), d.y, glm::dot(d, V(axis))};
    }
    // Half-width, total height, half-depth (m). Shared by the offline
    // siting probe, the map regression test and each local physics query.
    constexpr F extent() const {
        using enum Kind;
        switch (modelKind()) {
        case Bench:
        case QuayBench:
            return {1.01, 1.01, .315};
        case Short:
            return {.735, 1.01, .315};
        case Seat:
            return {.98, .47, .28};
        case Shelter:
        case Stop:
            return {1.895, 3.03, .84};
        case Kiosk:
            return {1.51, 3.56, 1.135};
        case Tulipe:
            return {.225, .94, .225};
        case Bin:
            return {.232, 1.205, .26};
        case Recycle:
            return {.291, 1.11, .26};
        case Bollard:
        case Steel:
            return {.15, 1.01, .15};
        case Rack:
            return {.89, .854, .422};
        case Courier:
        case Cycle:
            return {.89, 1.17, .951};
        default:
            return {};
        }
    }
    double planDistance(V p) const {
        V d = glm::abs(local(p)) - V(extent());
        return std::hypot(max(0., d.x), max(0., d.z));
    }
};
struct Cell {
    unsigned first, count;
    float x, z;
};
struct Destination {
    std::u32string_view name, ref;
};
constexpr float halfCell = 48.f;
#include "furniture_data.inc"

inline void visit(bool paris, F pos, float range, auto callback) {
    const std::span<const Cell> cells = paris ? std::span<const Cell>(parisCells) : perthCells;
    const std::span<const Item> items = paris ? std::span<const Item>(parisItems) : perthItems;
    // Columns are sorted in the generated layer. The physics step, in
    // particular, typically visits zero or one cells even in a dense area.
    const float extent = range + halfCell;
    if (pos.x + extent < cells.front().x || pos.x - extent > cells.back().x)
        return;
    auto it = std::lower_bound(cells.begin(), cells.end(), pos.x - extent,
                               [](const Cell &c, float x) { return c.x < x; });
    for (; it != cells.end() && it->x <= pos.x + extent; ++it) {
        const Cell &cell = *it;
        if (std::abs(cell.z - pos.z) > extent)
            continue;
        for (const Item &i : items.subspan(cell.first, cell.count)) {
            F d = i.position - pos;
            if (glm::dot(d, d) <= range * range)
                callback(i);
        }
    }
}
inline bool blocked(bool paris, V point, double radius) {
    bool hit = false;
    visit(paris, F(point), 4.f + float(radius), [&](const Item &item) {
        const double y = point.y - item.position.y;
        if (y >= -1. && y <= item.extent().y + .5 && item.planDistance(point) <= radius)
            hit = true;
    });
    return hit;
}
} // namespace ik::furniture
