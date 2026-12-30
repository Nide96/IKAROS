#include "paris_life.hpp"
#include "paris_population.hpp"
#include "camera.hpp"
#include "city_routes.hpp"
#include <chrono>
#include <ctime>
#include <map>

using namespace ik;
using namespace ik::paris_walk;
static void check(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

static void clocks() {
    unsigned stops = 0;
    for (unsigned seed = 0; seed < 100; ++seed) {
        for (double t : {-24., 0., 24., 48.}) {
            Pace p = itinerary(seed, t, 24., 24., 1.);
            check(p.offset == 0. && p.rate == 1., "Perth slot boundary");
        }
        for (bool street : {false, true}) {
            for (int i = -500; i < 500; ++i) {
                double t = i * .063, h = .0001;
                auto plan = [&](double when) {
                    return street ? itinerary(seed, when, 24., 24., 1.)
                                  : itinerary(seed, when, 41., 45., 1.35);
                };
                Pace p = plan(t);
                double change = plan(t + h).offset - plan(t - h).offset;
                check(std::abs(1. + change / (2 * h) - p.rate) < .0001, "Clock and reported speed disagree");
                check(p.rate >= 0. && p.rate < 1.55, "Invalid walking speed");
                if (street) {
                    double u = t - 24 * std::floor(t / 24) + p.offset;
                    check(0. <= u && u < 24., "Outside indexed street bounds");
                }
                stops += p.rate == 0.;
            }
        }
    }
    check(stops > 0 && stops < 30000, "Missing or excessive pauses");
}

static void destinations() {
    // At every planned stop both the destination and stride clock must
    // hold still. A single actor must make different choices over time.
    unsigned choices = 0;
    for (int leg = -12; leg <= 16; ++leg) {
        double start = 45. * leg;
        auto plan = itinerary(8144, start + 1., 41., 45., 1.35);
        choices |= 1u << (plan.destination + 1);
        if (plan.destination < 0)
            continue;
        double target = start + 41. * (.27 + .23 * plan.destination);
        for (double dt : {-.75, 0., .75}) {
            auto clock = itinerary(8144, target + dt, 41., 45., 1.35);
            check(clock.rate == 0. && std::abs(clock.offset + dt) < 1.e-9, "Did not reach chosen stop");
        }
    }
    check(choices == 15, "Fixed itinerary");
    // Two customers with the same preference. A reservation is relevant
    // to the close follower only, and remains stable across the trip.
    unsigned first = 0, second = 1;
    while (preference(first) == 3)
        ++first;
    while (second == first || preference(second) != preference(first))
        ++second;
    std::array<Party, 2> group{};
    group[0].seed = first;
    group[1].seed = second;
    group[1].origin = 1.5;
    plan(group, 3., 1., 41., 45.);
    int alternative = group[0].destination;
    check(alternative >= 0 && alternative != group[1].destination, "Stop already occupied");
    plan(group, 44., 1., 41., 45.);
    check(group[0].destination == alternative, "Changed destination mid-trip");
    group[1].origin = 12.;
    plan(group, 3., 1., 41., 45.);
    check(group[0].destination == preference(first), "Stale reservation");
    // A follower spanning the seam must react to the stationary lead
    // even though it has a larger station. The third walker is unaffected.
    std::array<Party, 3> queue{{{1, false, 0., .1, 0., 0, .1, 0., 0},
                                {2, false, 0., 12., 1., 0, 12., 1., 0},
                                {3, false, 0., 29.9, 1., 0, 29.9, 1., 0}}};
    follow(queue, 30., 1.5);
    check(queue[2].actual == 0 && queue[2].station <= 28.61 && queue[2].yielding == 1.f,
          "Missed queue across seam");
    check(queue[1].actual == 1. && queue[1].station == 12., "Unrelated pedestrian slowed down");
    const std::array<Walker, 2> approaching{
        {{{15, .6f, 1, 0}, 0., 1.3, 1., 1, 0, 0, 0}, {{15, -.6f, -1, 0}, 0., 1.3, 1., 2, 0, 0, 0}}};
    auto a = approaching[0].path, b = approaching[1].path;
    pass(a, approaching[0], approaching, 1.f);
    pass(b, approaching[1], approaching, 1.f);
    check(a.lane > .85f && b.lane < -.85f && a.lane <= 1.f && b.lane >= -1.f, "Passing clearance");
    // Exercise both the inline and overflow workspaces at negative times,
    // map rewinds, turn seams and a full day of simulated uptime.
    for (int count : {8, 26}) {
        auto positions = [&](double t) {
            std::vector<std::pair<F, double>> out;
            circuit(
                F(0), t, 500.f, 100.f, 1.3f, .8f, count, 9, 31, .1, 1.2, false,
                [](Track p) { return Place{{p.along, 0, p.lane}, {p.dx, 0, p.dy}, F(0)}; },
                [&](const Place &p, double walk, unsigned, bool) { out.emplace_back(p.point, walk); });
            return out;
        };
        auto prev = positions(-1.);
        for (int i = 1; i <= 18000; ++i) {
            auto now = positions(-1. + i * .02);
            for (int j = 0; j < count; ++j) {
                double d = now[j].second - prev[j].second;
                check(d >= -1.e-6 && d < .06, "Stride jump at goal or turn");
                check(glm::length(now[j].first - prev[j].first) < .07f, "Pedestrian teleported");
            }
            prev.swap(now);
        }
        check(positions(86400.) == positions(86400.), "Unstable replay");
    }
}

static void flyBy(bool paris) {
    // Use real city pedestrians and both sides of their body frame.
    Flight f;
    if (paris)
        f.launchParis();
    else
        f.launchPerth();
    f.grounded = false;
    f.started = true;
    f.liveWaterfront = !paris;
    int seen = 0;
    auto inspect = [&](const Place &p, double walk, unsigned seed, bool covered) {
        if (seen++ > 6)
            return;
        F side = glm::cross(p.forward, U);
        F above = p.point + F(0, 1.58f, 0);
        Aircraft air{above + F(0, 20, 0), p.forward * 10.f, true};
        auto normal = react(p, air, seed, covered);
        check(normal.gaze == p.manner.gaze && normal.flinch == 0.f, "Reacted to high pass");
        air.position = above + F(0, .8f, 0) + .7f * side;
        air.velocity = F(0);
        auto hover = react(p, air, seed, covered);
        check(hover.lookUp > .35f && hover.flinch == 0, "Hover should only attract attention");
        air.velocity = p.forward * 10.f;
        auto low = react(p, air, seed, covered);
        check(low.flinch > .65f && low.lean < 0.f, "Missing response to low pass");
        auto head = [&](Manner m) { return headAt(hipAt(phaseFor(walk, seed), m), m); };
        check(head(normal).y - head(low).y > .07f, "No ducking");
        air.position -= 1.4f * side;
        check(react(p, air, seed, covered).lean > 0.f, "Leans towards aircraft");
        air.position -= p.forward * 3.f;
        check(react(p, air, seed, covered).flinch > .15f, "No anticipation");
        air.position += p.forward * 6.f;
        check(react(p, air, seed, covered).flinch > .25f, "No recovery");
        air.position += p.forward * 12.f;
        check(react(p, air, seed, covered).flinch == 0.f, "Permanent flinch");
        f.a.p = V(above + .7f * side + F(0, .8f, 0));
        f.a.v = V(p.forward) * 10.;
        check(f.streetDrone().airborne, "Missing aircraft");
        F h = head(react(p, f.streetDrone(), seed, covered));
        V center = V(p.point) + double(scaleFor(seed)) * V(h.x * side + h.y * U + h.z * p.forward);
        auto hit = f.actorAt(center, V(.04), 0.);
        check(hit.cause && std::string_view(hit.cause) == "Impact avec un passant", "Lost head contact");
        auto inactive = f.streetDrone();
        inactive.airborne = false;
        check(react(p, inactive, seed, covered).flinch == 0.f, "Grounded drone response");
    };
    if (paris)
        paris_walk::visit(F(0), 0., 8000, false, inspect);
    else
        perth_life::visit(F(0), 0., 1000, inspect);
    check(seen >= 7, "No actors under test");
}

// A close pass should not prompt an entire crowd to mirror the same arm.
// Check both sides in body coordinates and the hand already holding a canopy.
static void protection() {
    Place p{F(0), F(0, 0, 1), F(0)};
    int guards = 0, ducks = 0;
    for (unsigned seed = 0; seed < 80; ++seed) {
        F side = glm::cross(p.forward, U);
        Aircraft aircraft{1.98f * U + .85f * side, 11.f * p.forward, true};
        auto positive = react(p, aircraft, seed, false);
        check(positive.flinch > .65f, "No duck during close pass");
        if (positive.shield == 0.f)
            ++ducks;
        if (positive.shield < .95f)
            continue;
        ++guards;
        aircraft.position -= 1.7f * side;
        auto negative = react(p, aircraft, seed, false);
        check(negative.shield < -.95f, "Shield did not follow aircraft");
        auto raised = [&](Manner pose, int hand, bool umbrella) {
            F hip = hipAt(.2f, pose);
            return limbs(hand, hip, .2f, .55f, F(0), umbrella, pose).hand.y > hip.y + .6f;
        };
        check(raised(positive, 1, false) && !raised(positive, 0, false) && raised(negative, 0, false) &&
                  !raised(negative, 1, false),
              "Incorrect protective arm");
        check(!raised(positive, 1, true) && raised(positive, 0, true), "Dropped umbrella");
    }
    check(guards > 10 && ducks > 5, "Identical protective gestures across the crowd");
}

static void nextLap() {
    // On a wide straight, the first two walkers travel together. The
    // others must be able to take a different line on their next lap.
    auto sample = [](double t) {
        std::array<F, 5> at{};
        circuit(
            F(0), t, 500.f, 80.f, 1.6f, .8f, 5, 0, 1, 0., 1.2, false,
            [](Track p) { return Place{{p.along, 0, p.lane}, {p.dx, 0, p.dy}, F(0)}; },
            [&](const Place &p, double, unsigned seed, bool) { at[seed] = p.point; });
        return at;
    };
    auto first = sample(0.);
    auto second = sample(2. * (80. + pi * 1.6f) / 1.2);
    check(first == sample(0.), "Replay depends on previous frame");
    check(std::abs(first[0].z - first[1].z) > .7f && glm::length(first[0] - first[1]) < 1.f,
          "Pair does not walk abreast");
    check(std::abs(first[2].z - second[2].z) > .04f || std::abs(first[3].z - second[3].z) > .04f ||
              std::abs(first[4].z - second[4].z) > .04f,
          "Repeated lateral path");
}

static void coatSeam() {
    // At Elizabeth Quay a lifted thigh used to break through the jacket.
    // Check the upper ring against the diamond or octagon of the hem.
    Mesh mesh;
    for (int detail : {0, 1, 2}) {
        Figure figure{mesh, F(0), X, Z, F(0), 1.f, detail};
        for (float hem : {-.088f, -.20f})
            for (float side : {-.118f, .118f})
                for (float step : {-.34f, 0.f, .34f}) {
                    mesh.v.clear();
                    mesh.idx.clear();
                    figure.limb({side, 0, 0}, {side, -.29f, step}, .094f, .074f, F(1), hem);
                    for (int j = 0; j < (detail == 2 ? 8 : 4); ++j) {
                        auto p = mesh.v[j * 2].p;
                        float x = std::abs(p.x) / (detail ? .226f : .212f);
                        float depth = detail ? (hem < -.15f ? .242f : .171f) : .15f;
                        float z = std::abs(p.z - (detail ? .025f : 0.f)) / depth;
                        float edge = detail == 2 ? std::max(x, z) + .414214f * std::min(x, z) : x + z;
                        check(p.y >= hem && p.y < hem + .01f && edge < 1.f, "Exposed trouser seam");
                    }
                }
    }
}

// A ray can hit the thin sides of a deck joint between the feet. Only
// accept this on the footbridge if the whole 1 cm ring is supported and
// level with the expected pavement. The obstacle sweep remains mandatory.
static bool supported(const Perth &map, V o, const Surface &ground, bool paris) {
    if (ground.supports())
        return true;
    if (paris || ground.kind != Site::Obstacle || o.y < 5.8 || o.x < 55 || o.x > 90 ||
        std::abs(o.z + 84.7) > 1.5 || std::abs(o.y - ground.point.y) > .008)
        return false;
    for (int i = 0; i < 8; ++i) {
        double angle = pi * i / 4.;
        auto p = map.below(o + up * 2.7 + V(.01 * cos(angle), 0, .01 * sin(angle)), 3.8);
        if (!p.supports() || std::abs(p.point.y - o.y) > .005)
            return false;
    }
    return true;
}

static void circuits(bool paris, int steps) {
    const auto &map = perthMap(paris);
    int stops = 0, looks = 0, phones = 0, count = 0, yielding = 0, passing = 0, seams = 0;
    double gap = 0., nearest = 1.e5;
    std::map<unsigned, F> previous;
    for (int i = 0; i < steps; ++i) {
        double seconds = steps > 10 ? i * .175 : (i / 2) * 10.37 + (i % 2) * .04;
        std::map<unsigned, F> positions;
        auto inspect = [&](const Place &p, double walk, unsigned seed, bool) {
            check(std::abs(glm::length(p.forward) - 1.f) < .0001f && p.speed >= 0., "Invalid tangent");
            if (i % 2 && steps <= 10)
                check(glm::length(previous.at(seed) - p.point) < .13f, "Discontinuous path");
            for (auto &[other, at] : positions)
                nearest = std::min(nearest, double(glm::length(p.point - at)));
            check(positions.emplace(seed, p.point).second, "Duplicate pedestrian");
            V o(p.point);
            auto ground = map.below(o + up * 2.7, 3.8);
            gap = std::max(gap, std::abs(o.y - ground.point.y));
            seams += !ground.supports();
            check(supported(map, o, ground, paris) && gap < .025, "No pavement under pedestrian");
            yielding += p.yielding > .01f;
            passing += p.passing > .01f;
            check(!map.intersects(o + .235 * up, o + 2.36 * up, V(.54, .17, .54)), "Obstacle on path");
            looks += std::abs(p.manner.gaze) > .25f && p.speed > .5;
            if (p.speed == 0.) {
                ++stops;
                phones += p.manner.phone;
                float phase = phaseFor(walk, seed);
                for (int leg : {0, 1}) {
                    auto pose =
                        limbs(leg, hipAt(phase, p.manner), phase, strideFor(seed), F(0), false, p.manner);
                    check(std::abs(pose.ankle.y - .087f) < .0001f, "Foot lifted while stationary");
                }
            }
            ++count;
        };
        if (paris) {
            paris_walk::visit(F(0), seconds, 8000, false, inspect);
            promenade::visit(F(0), seconds, 8000, inspect);
        } else
            perth_life::visit(F(0), seconds, 1000, inspect);
        previous.swap(positions);
    }
    check(count == steps * (paris ? paris_population::all : 62), "Missing walker");
    check(yielding > 0 && passing > 0, "No pedestrian avoidance on real routes");
    std::cout << yielding << " yielding, " << passing << " passing, " << seams << " deck joints\n";
    check(stops > 0 && phones > 0 && looks > 0 && stops < count / 4, "No diversity in behaviour");
    check(nearest > .6 && nearest < 1.5, "Spacing of companions");
    std::cout << (paris ? "Paris " : "Perth ") << count << " samples, gap " << gap << " m, spacing "
              << nearest << " m, " << stops << " stopped, " << phones << " on phone\n";
}

static void sameScene(const ParisActivity &ref, const ParisActivity &out) {
    auto &mesh = ref.people;
    check(mesh.v.size() == out.vertexCount(), "Vertex count");
    check(mesh.idx.size() == out.indexCount(), "Index count");
    // Match the potentially unaligned byte buffer used by SDL GPU.
    std::vector<unsigned char> vertices(1 + mesh.v.size() * sizeof(Vertex));
    out.writeVertices(vertices.data() + 1);
    check(mesh.v.empty() || !std::memcmp(mesh.v.data(), vertices.data() + 1, vertices.size() - 1),
          "Vertex data");
    std::vector<unsigned char> indices(1 + mesh.idx.size() * sizeof(unsigned));
    out.writeIndices(indices.data() + 1);
    check(mesh.idx.empty() || !std::memcmp(mesh.idx.data(), indices.data() + 1, indices.size() - 1),
          "Relocated indices");
    auto a = ref.stats, b = out.stats;
    check(a.walkers == b.walkers && a.birds == b.birds && a.cars == b.cars && a.vans == b.vans &&
              a.boats == b.boats && a.festive == b.festive && ref.drops == out.drops &&
              a.trains == b.trains && a.furniture == b.furniture && a.locals == b.locals &&
              a.passengers == b.passengers &&
              ref.wakeCount == out.wakeCount && ref.nearby.size() == out.nearby.size(),
          "Activity totals");
    for (int i = 0; i < ref.wakeCount; ++i)
        check(ref.wakes[i] == out.wakes[i], "Wake movement");
    for (size_t i = 0; i < ref.nearby.size(); ++i)
        check(ref.nearby[i].position == out.nearby[i].position && ref.nearby[i].axis == out.nearby[i].axis,
              "Nearby traffic");
    for (size_t j = 0; j < ref.groups.size(); ++j) {
        check(ref.groups[j].size() == out.groups[j].size(), "Vehicle count");
        for (size_t i = 0; i < ref.groups[j].size(); ++i) {
            auto x = ref.groups[j][i], y = out.groups[j][i];
            check(x.pivot == y.pivot && x.axis == y.axis, "Vehicle movement");
        }
    }
}

struct View {
    const char *name;
    F eye, direction;
    bool paris;
    ParisMoment frame() const {
        ParisMoment f{eye,   direction, 0.,    F2(0), 2,
                      false, paris,     false, true,  paris ? &parisTraffic() : nullptr};
        if (paris)
            f.lamps = &perthMap(true).metro.lampPositions;
        return f;
    }
};
constexpr View views[]{{"Rivoli", {2833, 9, -881}, {.894, 0, .448}, true},
                       {"Eiffel", {334, 9, -142}, {1, 0, 0}, true},
                       {"Perth", {76, 8, -85}, {-.85f, 0, -.52f}, false},
                       {"Louvre", {3334, 9, -469}, {-.85, 0, -.52}, true},
                       {"Seine", {191, 5, -284}, {.71f, 0, .71f}, true},
                       {"GareEst", {5127.27, 20.74, -2257.28}, {-.5, -.11, -.86}, true},
                       {"Halles", {3991.09, 9.53, -645.14}, {.18, .03, .98}, true},
                       {"Bastille", {5787.6, 13.15, 502.85}, {-.42, -.04, -.91}, true},
                       {"Quay", {220.43, 3.08, -66.04}, {-.51, .03, -.86}, false},
                       {"Murray", {383.04, 16.15, -935.72}, {-.045, -.085, .995}, false}};

static void workers() {
    check(ParisWorker::budget(0) == 1 && ParisWorker::budget(4) == 2 && ParisWorker::budget(16) == 8,
          "CPU budget");
    ParisWorker serial(false), parallel(true, true, 8), upload(true, false, 8);
    ParisActivity ref;
    const std::vector<Car> empty;
    bool combined = false, platform = false, locals[2]{}, furniture[2]{};
    auto compare = [&](ParisMoment f, const std::vector<Car> &cars) {
        serial.submit(f, cars);
        parallel.submit(f, cars);
        upload.submit(f, cars);
        ref.update(f, cars);
        for (auto *w : {&serial, &parallel, &upload}) {
            w->wait();
            sameScene(ref, w->result);
        }
        if (f.alpine)
            check(upload.activeJobs() == 1, "Unnecessary lake jobs");
        const auto &r = upload.result;
        if (upload.activeJobs() == 8) {
            combined |= !r.people.v.empty() && !r.secondWalk.v.empty() && !r.bikes[0].v.empty()
                     && !r.bikes[1].v.empty() && !r.decor.v.empty() && !r.crossings.v.empty();
        }
        if (f.alpine) {
            check(!r.stats.locals && !r.stats.passengers && !r.stats.furniture, "Stale city data at lake");
        } else {
            platform |= r.stats.passengers && !r.passengers.v.empty();
            locals[f.paris] |= r.stats.locals && !r.local.v.empty();
            furniture[f.paris] |= r.stats.furniture != 0;
        }
    };
    for (auto view : views) {
        auto f = view.frame();
        const auto &cars = perthMap(view.paris).metro.cars;
        for (int i : {0, 1, 2, 0}) {
            f.quality = i;
            f.sky = {float(i == 1), float(i == 2)};
            f.elapsed = i * 19.7;
            f.light = i;
            f.variableWeather = i == 2;
            f.cpuDrops = i == 1;
            f.drone = {f.eye + F(1, 1, 0), F(0, 0, 11), i > 0};
            compare(f, cars);
        }
        f.alpine = true;
        f.paris = false;
        f.eye = {-13, 2.4, -47};
        f.traffic = nullptr;
        f.lamps = nullptr;
        compare(f, empty);
    }
    check(combined, "Missing split Rivoli geometry");
    check(platform && locals[0] && locals[1] && furniture[0] && furniture[1], "Missing district geometry");
    // Two routes converge in front of Notre-Dame. Compare every vertex,
    // relocated index and pose, then leave the square to catch stale batches.
    {
        auto f = views[0].frame();
        f.eye = {4279.1f, 20.66f, 419.37f};
        f.direction = {1, 0, 0};
        f.elapsed = 119.49;
        f.race = true;
        const auto &cars = perthMap(true).metro.cars;
        compare(f, cars);
        if (upload.activeJobs() == 8)
            check(upload.result.thirdWalk.walkers && upload.result.fourthWalk.walkers, "Unsplit plaza");
        f.eye = {3724, 2.6f, 64};
        compare(f, cars);
        check(!upload.result.thirdWalk.walkers && !upload.result.fourthWalk.walkers, "Stale plaza");
    }
    // Exercise every intermediate worker budget, both halves of the cycle
    // track, a race, a disabled traffic layer and the return to a dense view.
    for (unsigned limit = 1; limit <= 8; ++limit) {
        ParisWorker worker(true, false, limit);
        auto f = views[0].frame();
        const auto &cars = perthMap(true).metro.cars;
        for (int i = 0; i < 24; ++i) {
            f.elapsed = i * 19.73;
            f.quality = i % 3;
            f.race = i % 5 == 1;
            f.traffic = i % 7 == 1 ? nullptr : &parisTraffic();
            f.eye = i % 4 ? views[0].eye : cycles::at(i % 8 ? cycles::half : 0.) + U;
            worker.submit(f, cars);
            ref.update(f, cars);
            worker.wait();
            check(worker.activeJobs() <= limit, "Exceeded worker budget");
            sameScene(ref, worker.result);
        }
    }
    // A resubmit drains the previous frame. Destruction drains the last.
    ParisWorker retiring(true);
    for (int i = 0; i < 3; ++i)
        retiring.submit(views[i].frame(), perthMap(views[i].paris).metro.cars);
}

// CPU preparation only. No driver, drawing, swap or frame limiter.
static void benchmark(bool parallel, bool merge = true,
                      unsigned limit = ParisWorker::budget(std::thread::hardware_concurrency())) {
    using Clock = std::chrono::steady_clock;
    ParisWorker worker(parallel, merge, limit);
    auto measure = [&](const char *name, const std::vector<ParisMoment> &frames) {
        const auto &cars = perthMap(frames.front().paris).metro.cars;
        for (size_t i = 0; i < 100; ++i) {
            worker.submit(frames[i], cars);
            worker.wait();
        }
        const size_t count = frames.size();
        std::vector<double> times(count);
        double vertices = 0, jobs = 0;
        auto wallStart = Clock::now();
        auto cpuStart = std::clock();
        for (size_t i = 0; i < count; ++i) {
            auto start = Clock::now();
            worker.submit(frames[i], cars);
            worker.wait();
            auto stop = Clock::now();
            times[i] = std::chrono::duration<double, std::micro>(stop - start).count();
            vertices += worker.result.vertexCount();
            jobs += worker.activeJobs();
        }
        double cpu = double(std::clock() - cpuStart) / CLOCKS_PER_SEC;
        double elapsed = std::chrono::duration<double>(Clock::now() - wallStart).count();
        std::sort(times.begin(), times.end());
        std::cout << name << " " << times[count / 2] << " " << times[count * 95 / 100] << " "
                  << times[count * 99 / 100] << " " << vertices / count;
        if (!merge)
            std::cout << " " << jobs / count << " " << cpu / elapsed;
        std::cout << std::endl;
    };
    for (auto view : views) {
        std::vector<ParisMoment> frames(800, view.frame());
        for (size_t i = 0; i < frames.size(); ++i) {
            frames[i].elapsed = 12. + i * (29. / frames.size());
            frames[i].sky = F2(i >= frames.size() / 2 ? .9f : 0.f, 0.f);
        }
        measure(view.name, frames);
    }
    if (!merge) {
        // Use the benchmark's FPV path and weather at fixed medium detail.
        // Prepare the inputs outside the timer to isolate actor preparation.
        Flight flight;
        flight.launchParis(16);
        CameraRig camera;
        std::vector<ParisMoment> frames(1800, views[0].frame());
        for (size_t i = 0; i < frames.size(); ++i) {
            auto &frame = frames[i];
            frame.elapsed = i / 60.;
            cityRoute(flight, CityRoute::Rivoli, frame.elapsed, true);
            camera.place(flight.a, float(frame.elapsed), 1.f, false, 1, F2(0), {}, true, flight.mode, true,
                         {}, flight.acro);
            frame.eye = camera.eye;
            frame.direction = camera.dir;
            frame.sky = worldForecast(true, false, 3, 6. * frame.elapsed);
            frame.quality = 1;
            frame.drone = flight.streetDrone();
        }
        measure("RivoliFPV", frames);
    }
}

int main(int argc, char **argv) {
    if (argc == 2) {
        std::string_view mode(argv[1]);
        if (mode == "--serial" || mode == "--parallel") {
            benchmark(mode == "--parallel");
            return 0;
        }
        if (mode == "--stream-one" || mode == "--stream-five" || mode == "--stream-eight") {
            benchmark(true, false, mode == "--stream-one" ? 1 : mode == "--stream-five" ? 5 : 8);
            return 0;
        }
        if (mode == "--stream" || mode == "--stream-two") {
            if (mode == "--stream")
                benchmark(true, false);
            else
                benchmark(true, false, 2);
            return 0;
        }
        if (mode != "--sweep")
            return 2;
    }
    clocks();
    destinations();
    flyBy(true);
    flyBy(false);
    protection();
    nextLap();
    coatSeam();
    for (bool paris : {true, false})
        circuits(paris, argc == 2 ? 2000 : 10);
    workers();
    return 0;
}
