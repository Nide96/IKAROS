// CPU-only authoring tool. Recast and DetourCrowd are never linked to IKAROS.
#include "furniture_layout.hpp"
#include "perth.hpp"
#include "terrace.hpp"
#include <DetourCrowd.h>
#include <DetourNavMeshBuilder.h>
#include <Recast.h>
#include <fstream>
#include <iomanip>
#include <iostream>

using namespace ik;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

float planar(F a, F b) {
    return std::hypot(a.x - b.x, a.z - b.z);
}

// Metres relative to the centre table. Keep the 4 km Paris offset out of the
// rasterisation and the crowd solver. Only emit world coordinates at the end.
struct Zone {
    bool paris;
    const Perth &map;
    std::span<const cafe::Table> row;
    F origin, across, along;
    dtNavMesh nav;
    dtNavMeshQuery query;

    explicit Zone(bool french)
        : paris(french), map(perthMap(paris)), row(paris ? cafe::coeur : cafe::quay, 3),
          origin(row[1].center), across(row[1].basis()[0]), along(row[1].axis) {
        build();
    }
    F world(F p) const { return origin + across * p.x + along * p.z; }
    F ground(F p) const {
        auto floor = map.below(V(p) + 2.7 * up, 3.8);
        if (!floor.supports() || floor.kind == Site::Roof || std::abs(floor.point.y - origin.y) > .25)
            return {};
        p.y = float(floor.point.y);
        return p;
    }
    bool open(F p, float clearance = .12f) const {
        if (p.y == 0.f || furniture::blocked(paris, V(p), clearance))
            return false;
        // Reserve all six chairs, including their occupants. The animation
        // controls the final side-step onto the selected chair.
        for (const auto &t : row)
            if (planar(p, t.center) < cafe::radius + clearance ||
                planar(p, t.center - cafe::seat * t.axis) < .32f + clearance ||
                planar(p, t.center + cafe::seat * t.axis) < .32f + clearance)
                return false;
        return !map.intersects(V(p) + .23 * up, V(p) + 1.94 * up, V(clearance, .17, clearance));
    }
    void build() {
        // Add only supported, unobstructed ground to Recast's heightfield.
        // Cell step 8 cm, vertical quantisation 1 cm. No off-mesh jumps.
        constexpr float cell = .08f, layer = .01f;
        constexpr float lo[]{-5.f, -.5f, -11.f}, hi[]{5.f, 3.f, 7.f};
        constexpr int width = 125, depth = 225, height = 205, climb = 5, margin = 5;
        rcContext ctx;
        rcHeightfield field;
        require(rcCreateHeightfield(&ctx, field, width, depth, lo, hi, cell, layer), "heightfield");
        int accepted = 0;
        for (int z = 0; z < depth; ++z)
            for (int x = 0; x < width; ++x) {
                F p = ground(world({lo[0] + (x + .5f) * cell, 0, lo[2] + (z + .5f) * cell}));
                if (!open(p))
                    continue;
                auto top = static_cast<unsigned short>(std::lround((p.y - origin.y - lo[1]) / layer));
                require(rcAddSpan(&ctx, field, x, z, 0, top, RC_WALKABLE_AREA, climb), "ground span");
                ++accepted;
            }
        rcCompactHeightfield compact;
        rcContourSet contours;
        rcPolyMesh mesh;
        require(rcBuildCompactHeightfield(&ctx, height, climb, field, compact), "compact heightfield");
        require(rcErodeWalkableArea(&ctx, margin, compact), "pedestrian clearance");
        require(rcBuildDistanceField(&ctx, compact) && rcBuildRegions(&ctx, compact, 0, 40, 100),
                "walkable regions");
        require(rcBuildContours(&ctx, compact, .75f, 35, contours), "contours");
        require(rcBuildPolyMesh(&ctx, contours, DT_VERTS_PER_POLYGON, mesh) && mesh.npolys, "polygons");
        std::fill_n(mesh.flags, mesh.npolys, 1);
        dtNavMeshCreateParams params{};
        params.verts = mesh.verts;
        params.vertCount = mesh.nverts;
        params.polys = mesh.polys;
        params.polyAreas = mesh.areas;
        params.polyFlags = mesh.flags;
        params.polyCount = mesh.npolys;
        params.nvp = mesh.nvp;
        params.cs = cell;
        params.ch = layer;
        params.walkableHeight = height * layer;
        params.walkableRadius = margin * cell;
        params.walkableClimb = climb * layer;
        rcVcopy(params.bmin, mesh.bmin);
        rcVcopy(params.bmax, mesh.bmax);
        unsigned char *data = nullptr;
        int bytes = 0;
        require(dtCreateNavMeshData(&params, &data, &bytes), "Detour tile");
        if (dtStatusFailed(nav.init(data, bytes, DT_TILE_FREE_DATA))) {
            dtFree(data);
            throw std::runtime_error("Detour navigation mesh");
        }
        require(dtStatusSucceed(query.init(&nav, 512)), "Detour query");
        std::cout << (paris ? "Paris" : "Perth") << " cells " << accepted << '/' << width * depth
                  << " polygons " << mesh.npolys << '\n';
    }

    dtPolyRef snap(F &p) const {
        const float extents[]{.20f, .40f, .20f};
        dtPolyRef ref = 0;
        F nearest{};
        dtQueryFilter filter;
        require(dtStatusSucceed(query.findNearestPoly(&p.x, extents, &filter, &ref, &nearest.x)) && ref &&
                    planar(p, nearest) < .002f,
                "anchor outside pedestrian mesh");
        p = nearest;
        return ref;
    }
    // Opposed trials are regression checks. Only the solo trace is exported,
    // so the guest never swerves around an invisible opponent in flight.
    std::vector<F> simulate(F start, F end, float returnSpeed) {
        const bool encounter = returnSpeed > 0.f;
        auto from = snap(start), to = snap(end);
        dtCrowd crowd;
        require(crowd.init(2, .4f, &nav), "DetourCrowd");
        dtCrowdAgentParams agent{};
        agent.radius = .34f;
        agent.height = 1.9f;
        agent.maxAcceleration = 2.4f;
        agent.maxSpeed = 1.31f;
        agent.collisionQueryRange = 2.7f;
        agent.pathOptimizationRange = 8.f;
        agent.separationWeight = 1.8f;
        agent.updateFlags = DT_CROWD_ANTICIPATE_TURNS | DT_CROWD_OBSTACLE_AVOIDANCE | DT_CROWD_OPTIMIZE_VIS |
                            DT_CROWD_OPTIMIZE_TOPO | DT_CROWD_SEPARATION;
        auto add = [&](F a, dtPolyRef ref, F b) {
            int id = crowd.addAgent(&a.x, &agent);
            require(id >= 0 && crowd.requestMoveTarget(id, ref, &b.x), "crowd destination");
            return id;
        };
        int id = add(start, to, end);
        agent.maxSpeed = returnSpeed;
        int other = encounter ? add(end, from, start) : -1;
        auto position = [&](int i) {
            const auto &a = *crowd.getAgent(i);
            require(a.state == DT_CROWDAGENT_STATE_WALKING && !a.partial &&
                        a.targetState != DT_CROWDAGENT_TARGET_FAILED,
                    "partial or invalid path");
            F point(a.npos[0], a.npos[1], a.npos[2]);
            F p = ground(world(point));
            require(open(p, agent.radius), "crowd left unobstructed ground");
            return point;
        };
        float closest = 1e6f, previous = 1e6f;
        bool yielding = false, yielded = false;
        std::vector<F> trace{start};
        F previousIn = start, previousOut = end;
        for (int tick = 0; tick < 600; ++tick) {
            crowd.update(.05f, nullptr);
            F p = position(id);
            require(planar(previousIn, p) < .08f, "inbound discontinuity");
            previousIn = p;
            if (planar(trace.back(), p) > .24f)
                trace.push_back(p);
            if (encounter) {
                F q = position(other);
                require(planar(previousOut, q) < .08f, "outbound discontinuity");
                previousOut = q;
                closest = std::min(closest, planar(p, q));
                // Two walkers with identical parameters can stop face to face
                // beside the fountain. The outward walker steps to the clear
                // side, then resumes from that same position once passed.
                if (yielding && p.z > q.z + .7f) {
                    require(crowd.requestMoveTarget(other, from, &start.x), "resume after yielding");
                    yielding = false;
                }
                if ((tick + 1) % 20 == 0) {
                    float remaining = planar(q, start) + planar(p, end);
                    if (!yielded && remaining > 2.f && previous - remaining < .12f && planar(p, q) < 1.9f) {
                        F hold = q + F(paris ? -1.05f : 1.05f, 0, 0);
                        auto ref = snap(hold);
                        require(crowd.requestMoveTarget(other, ref, &hold.x), "yielding target");
                        yielded = yielding = true;
                    }
                    previous = remaining;
                }
                if (planar(q, start) > .08f)
                    continue;
            }
            if (planar(p, end) <= .08f) {
                require(closest >= 2 * agent.radius - .002f, "crowd overlap");
                std::cout << (encounter ? " opposed " : " solo ") << tick + 1 << " ticks";
                if (encounter)
                    std::cout << " at " << returnSpeed << " m/s closest " << closest << " m yields "
                              << yielded;
                return trace;
            }
        }
        F final = position(id);
        std::cerr << " stuck " << final.x << ", " << final.z << " goal " << end.x << ", " << end.z
                  << " closest " << closest;
        if (encounter)
            std::cerr << " second " << position(other).x << ", " << position(other).z << " goal " << start.x
                      << ", " << start.z;
        std::cerr << "\n";
        throw std::runtime_error("crowd timed out");
    }

    void emit(unsigned option, std::ostream &out) {
        const auto &t = row[2 * option];
        F seat = t.center - cafe::seat * (option ? -t.axis : t.axis);
        float side = paris ? -1.f : 1.f;
        F start = paris ? F(.75f, 0, -9.35f) : F(.12f, 0, -6.75f);
        F corner(1.68f * side, 0, glm::dot(seat - origin, along));
        std::cout << "  option " << option << std::flush;
        auto trace = simulate(start, corner, 0.f);
        simulate(start, corner, 1.31f);
        simulate(start, corner, 1.08f);

        // Round the last turn towards the side of the seat. The final 84 cm
        // are reserved for the game's transfer from standing to seated.
        while (trace.size() > 1 && planar(trace.back(), corner) < .8f)
            trace.pop_back();
        F entry = trace.back(), last(.84f * side, 0, corner.z);
        for (int i = 1; i <= 16; ++i) {
            float u = i / 16.f;
            trace.push_back(glm::mix(glm::mix(entry, corner, u), glm::mix(corner, last, u), u));
        }
        std::vector<F> points;
        for (size_t i = 0; i < trace.size(); ++i) {
            F q = ground(i + 1 == trace.size() ? seat + .84f * side * across : world(trace[i]));
            require(open(q), "obstructed waypoint");
            points.push_back(q);
        }
        points.push_back(seat);
        out << "inline constexpr ApproachPoint " << (paris ? "innocents" : "elizabeth") << option << "[]{\n";
        float distance = 0;
        F previous = points.front();
        for (F p : points) {
            distance += glm::distance(previous, p);
            out << "    {{" << p.x << "f, " << p.y << "f, " << p.z << "f}, " << distance << "f},\n";
            previous = p;
        }
        out << "};\n";
        std::cout << " points " << points.size() << " length " << distance << " m\n";
    }
};
} // namespace

int main(int argc, char **argv) try {
    require(argc == 2, "phase5_navigation output.inc");
    std::ofstream out(argv[1]);
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out << "// Generated by tools/phase5_navigation.cpp. See docs/v68/navigation.md.\n"
        << std::fixed << std::setprecision(7);
    for (bool paris : {true, false}) {
        Zone zone(paris);
        for (unsigned option : {0, 1})
            zone.emit(option, out);
    }
    out.close();
    return 0;
} catch (const std::exception &error) {
    std::cerr << "Navigation failed: " << error.what() << '\n';
    return 1;
}
