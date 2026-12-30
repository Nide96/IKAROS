// CPU-only. Check the packed std140 grid against the actual Paris archive.
#include "gpu/lights.hpp"

using namespace ik;
using namespace ik::gpu::illumination;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static const Grid::Tile &at(const Grid &g, F p) {
    F2 uv = (F2(p.x, p.z) - g.anchor) / pitch;
    check(uv.x >= 0 && uv.x < side && uv.y >= 0 && uv.y < side, "Test outside light grid");
    return g.tiles[int(uv.x) + side * int(uv.y)];
}

static std::vector<Uint8> verify(Grid &grid, const Metro &metro, F eye, double t) {
    grid.update(metro, eye, t, 1, .7f);
    check(grid.header.originPower == glm::vec4(grid.anchor, 1.f, .7f), "Frame lighting mismatch");
    std::vector<Uint8> raw(grid.bytes());
    grid.pack(raw.data());
    for (unsigned i = 0; i < cells; ++i) {
        const auto &tile = grid.tiles[i];
        const auto first = grid.header.starts[i];
        check(grid.header.starts[i + 1] == first + tile.lights.size(), "Invalid SSBO tile offsets");
        for (size_t j = 0; j < tile.lights.size(); ++j) {
            const auto &e = tile.lights[j];
            check(!memcmp(raw.data() + sizeof(Header) + sizeof(Entry) * (first + j), &e, sizeof(e)),
                  "Packed grid mismatch");
            check((e.source.w < 0) == (j < tile.fixed), "Stale or misplaced dynamic light");
        }
    }
    unsigned bulbs = 0, vehicles = 0;
    for (auto p : metro.lampPositions) {
        if (glm::distance(eye, p) > 155.f)
            continue;
        ++bulbs;
        for (F q : {p, p + F(11.9, 0, 0), p - F(0, 0, 11.9)}) {
            const auto &lights = at(grid, q).lights;
            check(std::any_of(lights.begin(), lights.end(),
                              [&](const Entry &e) { return e.source == glm::vec4(p, -1.f); }),
                  "Lamp missing at cell boundary");
        }
    }
    roadTraffic(metro.paris).visit(eye, t, 155.f, [&](const auto &car, float) {
        F p = car.position, axis = car.axis;
        const bool hatch = car.variant < 12 && car.variant % 4 == 2;
        for (float along : {-7.f, 0.f, 19.f}) {
            if (car.parked && along != 0.f)
                continue;
            const auto &lights = at(grid, p + axis * along).lights;
            auto hit = std::find_if(lights.begin(), lights.end(),
                                    [&](const Entry &e) { return F(e.source) == p && e.source.w >= 0; });
            check(hit != lights.end(), "Missing vehicle beam or parked shadow");
            check(hit->axis == glm::vec4(axis, (car.parked ? 2.f : 0.f) + (car.deuche ? 4.f : float(hatch))) &&
                      hit->source.w == car.brake,
                  "Pose or brake phase drifted");
        }
        vehicles += !car.parked;
    });
    for (const auto &boat : metro.cars) {
        if (!boat.barge())
            continue;
        F p = boat.motion(t, true).position;
        if (glm::distance(p, eye) < 155.f) {
            const auto &lights = at(grid, p).lights;
            check(std::none_of(lights.begin(), lights.end(),
                               [&](const Entry &e) { return F(e.source) == p && e.source.w >= 0; }),
                  "Barge with car headlights");
        }
    }
    std::cout << bulbs << " réverbères, " << vehicles << " véhicule(s), " << raw.size() << " octets\n";
    return raw;
}

static void verifyFleet(Grid &grid, const Metro &metro, F eye) {
    std::vector<ParisTraffic::Pose> fleet;
    for (int variant : {0, 2, 6, 10, 14, 15, 16}) {
        for (bool parked : {false, true}) {
            auto &pose = fleet.emplace_back();
            pose.position = eye + F(7.f * (variant - 8), 0.f, parked ? 14.f : -14.f);
            pose.axis = F(.6f, .05f, .8f);
            pose.variant = variant;
            pose.parked = parked;
            pose.brake = parked ? -1.f : .625f;
        }
    }
    grid.update(metro, eye, 2.5, 1.f, .7f, &fleet);
    for (const auto &pose : fleet) {
        bool hatch = pose.variant == 2 || pose.variant == 6 || pose.variant == 10;
        float flags = float(hatch) + (pose.parked ? 2.f : 0.f);
        for (float along : {-1.9f, 0.f, 1.9f, 19.f}) {
            const auto &lights = at(grid, pose.position + pose.axis * along).lights;
            auto hit = std::find_if(lights.begin(), lights.end(),
                                    [&](const Entry &e) { return F(e.source) == pose.position; });
            if (pose.parked && along == 19.f) {
                check(hit == lights.end(), "Parked headlights indexed as an active beam");
                continue;
            }
            check(hit != lights.end() && hit->axis == glm::vec4(pose.axis, flags) &&
                      hit->source.w == (pose.parked ? 0.f : pose.brake),
                  "Traffic pose, body or brake flag mismatch");
        }
    }
    // At a fixed pose, clear daylight removes only the light pools and
    // beams. Check moving and parked shadows on both sides of the pivot.
    std::vector<Uint8> dusk(grid.bytes());
    grid.pack(dusk.data());
    grid.update(metro, eye, 2.5, 0.f, 0.f, &fleet);
    check(grid.bytes() < dusk.size(), "Daylight retained the illuminated neighbourhood");
    for (const auto &tile : grid.tiles)
        check(tile.fixed == 0, "Unpowered lamp still present");
    for (const auto &pose : fleet) {
        for (float along : {-2.4f, 0.f, 2.4f, 19.f}) {
            const auto &lights = at(grid, pose.position + pose.axis * along).lights;
            auto hit = std::find_if(lights.begin(), lights.end(),
                                    [&](const Entry &e) { return F(e.source) == pose.position; });
            if (along == 19.f)
                check(hit == lights.end(), "Unlit beam left in daylight");
            else
                check(hit != lights.end() && (hit->axis.w >= 2.f) == pose.parked &&
                          hit->source.w == (pose.parked ? 0.f : pose.brake),
                      "Missing daytime contact shadow or changed vehicle flags");
        }
    }
    grid.update(metro, eye, 2.5, .01f, .7f, &fleet);
    std::vector<Uint8> wet(grid.bytes());
    grid.pack(wet.data());
    check(grid.header.originPower == glm::vec4(grid.anchor, .01f, .7f) &&
              wet.size() == dusk.size() &&
              std::equal(wet.begin() + sizeof(glm::vec4), wet.end(), dusk.begin() + sizeof(glm::vec4)),
          "Lamps or headlights lost when rain starts without a camera move");
    // An empty neighbourhood is authoritative even in a busy IKS3 district.
    fleet.clear();
    grid.update(metro, eye, 2.5, 1.f, .7f, &fleet);
    for (const auto &tile : grid.tiles)
        check(tile.lights.size() == tile.fixed, "Stale fleet or legacy vehicle after empty update");
}

int main() {
    check(!intensity(false, 2, F2(1, 0)) && !intensity(true, 1, F2(0)), "Unexpected daylight or profile");
    check(intensity(true, 2, F2(0)) == 1.f && intensity(true, 1, F2(1, 0)) > 0 &&
              intensity(true, 1, F2(0, 1)) > 0,
          "Missing dusk or weather light");
    const auto &metro = perthMap(true).metro;
    Grid grid;
    const F rivoli(2911, 16, -842);
    const auto now = verify(grid, metro, rivoli, 0);
    verify(grid, metro, rivoli, 38.125);
    check(verify(grid, metro, rivoli, 0) == now, "Replay changed light positions");
    verifyFleet(grid, metro, rivoli);
    check(now == verify(grid, metro, rivoli, 0), "Fleet left stale lights in network mode");
    check(now != verify(grid, metro, rivoli, .25), "Vehicle beam did not move");
    std::vector<ParisTraffic::Pose> empty;
    grid.update(metro, rivoli, 0, 1, 0, &empty, true);
    for (float lateral : {-1.f, 1.f}) {
        F wheel = F(2911.326, 7., -841.765) + F(.44814004, 0, -.89396337) * (-4.68f + lateral * .79f);
        const auto &tile = at(grid, wheel);
        check(std::any_of(tile.lights.begin(), tile.lights.end(),
                          [&](const Entry &e) {
                              if (e.source.w != -2)
                                  return false;
                              F d = wheel - F(e.source), axis(e.axis);
                              float along = d.x * axis.x + d.z * axis.z;
                              return abs(along) <= e.axis.w + .02f &&
                                     abs(d.x * axis.z - d.z * axis.x) < .035f;
                          }),
              "Missing wheel track");
    }
    check(verify(grid, metro, rivoli, 0) == now, "Wheel tracks persisted after thaw");
    verify(grid, metro, F(0, 10, 0), 5.);
    check(verify(grid, metro, rivoli, 0) == now, "Travel left stale lamps");
    auto fir = festival::sapins[0].base;
    for (bool enabled : {false, true, false}) {
        grid.update(metro, fir, 0, 1, 0, &empty, true, enabled);
        auto &list = at(grid, fir).lights;
        check(std::count_if(list.begin(), list.end(), [](auto &e) { return e.source.w == -3; }) ==
                  int(enabled),
              "F6 leaves a glow on the ground");
    }
}
