#pragma once
#include "paris_birds.hpp"
#include "weather.hpp"
#include "paris_transport.hpp"
#include "paris_walk.hpp"
#include "paris_traffic.hpp"
#include "paris_vans.hpp"
#include "paris_cycles.hpp"
#include "paris_promeneurs.hpp"
#include "paris_illuminations.hpp"
#include "paris_sapins.hpp"
#include "alpine_life.hpp"
#include "perth_life.hpp"
#include "perth_walk.hpp"
#include "traffic_signs.hpp"
#include "terrace_render.hpp"
#include <exception>
#include <semaphore>
#include <system_error>
#include <thread>

namespace ik {
struct ParisMoment {
    F eye, direction;
    double elapsed;
    F2 sky;
    int quality;
    bool race;
    bool paris = true;
    bool cpuDrops = true;
    bool dynamic = false;
    const ParisTraffic *traffic = nullptr;
    const std::vector<F> *lamps = nullptr;
    bool alpine = false, christmas = false;
    World env{};
    paris_walk::Aircraft drone{};
};

struct ParisActivity {
    static constexpr float fadeStart = 520.f, roadRange = 650.f;
    struct Actor {
        glm::vec4 pivot; // xyz origin, wheel angle
        glm::vec4 axis;  // forward, braking
    };
    static constexpr int paints = 12, vehicles = paints + 2 + 3, models = vehicles + 2;
    static constexpr int maxDrops = 7500;
    static int dropBudget(F2 sky, int quality) {
        return sky.x + sky.y <= 0.f ? 0 : (sky.y > 0.f ? 4600 : maxDrops) * (clamp(quality, 0, 2) + 2) / 4;
    }
    static Mesh model(int index) {
        constexpr F palette[paints] = {{.64, .075, .05}, {.075, .095, .15}, {.24, .43, .58},
                                       {.86, .846, .78}, {.11, .15, .19},   {.94, .925, .857},
                                       {.95, .705, .19}, {.16, .33, .41},   {.47, .49, .5},
                                       {.07, .2, .17},   {.76, .74, .66},   {.575, .61, .68}};
        int id = index / 2;
        if (id >= vehicles)
            return festival::fixture(index - 2 * vehicles);
        if (id >= paints + 2)
            return parisVan(id - paints - 2, index % 2);
        return id < paints ? parisCar(id % 4, palette[id], index % 2) : parisCruise(id % 2, index % 2);
    }
    std::array<std::vector<Actor>, models * 2> groups;
    std::vector<glm::vec4> drops;
    // On the Ryzen each job repeatedly updates its own vector end pointers.
    // Keep these headers off the cache lines being written by other jobs.
    struct alignas(64) Layer : Mesh {};
    Layer people;
    std::array<glm::vec4, 4> wakes{};
    int wakeCount = 0;
    struct Stats {
        unsigned cars = 0, vans = 0, festive = 0, walkers = 0, birds = 0, boats = 0;
    } stats;
    std::vector<ParisTraffic::Pose> nearby;
    // Independent outputs in the original draw order. Only the town job
    // writes groups, nearby, wakes, drops and stats. Reduce counts at join.
    Layer secondWalk, extra, bikes[2], decor;
    unsigned streetCount[2]{};
    auto parts() const {
        return std::array<const Mesh *, 6>{&people, &secondWalk, &extra, &bikes[0], &bikes[1], &decor};
    }
    void resetMeshes() {
        for (auto *m : {&people, &secondWalk, &extra, &bikes[0], &bikes[1], &decor}) {
            m->v.clear();
            m->idx.clear();
        }
        streetCount[0] = streetCount[1] = 0;
    }
    void streets(const ParisMoment &frame, unsigned part = 0, ActorRange routes = {}) {
        if (frame.alpine)
            return;
        auto &mesh = part ? secondWalk : people;
        const F eye = frame.eye, view = frame.direction;
        const int quality = frame.quality;
        if (frame.paris) {
            const int weather = frame.sky.x > .33f ? 1 : frame.sky.y > .33f ? 2 : 0;
            streetCount[part] =
                walkers(mesh, eye, frame.elapsed, weather, quality, frame.race, view, frame.drone, routes);
        } else if (frame.dynamic) {
            streetCount[part] =
                perth_life::walkers(mesh, eye, view, frame.elapsed, frame.sky, quality, frame.drone, routes);
        }
    }

    void surroundings(const ParisMoment &frame, const std::vector<Car> &cars, bool separateBikes = false) {
        Mesh &mesh = extra;
        auto [eye, view, t, sky, quality, race, paris, cpuDrops, dynamic, traffic, lamps, alpine, christmas,
              env, drone] = frame;
        for (auto &g : groups)
            g.clear();
        wakeCount = 0;
        stats = {};
        nearby.clear();
        // Keep the road horizon fixed during adaptive detail changes and
        // FPV rolls. Only the mesh, never the roadside population, changes.
        if (!alpine) {
            const auto &roads = traffic ? *traffic : roadTraffic(paris);
            roads.visit(eye, t, roadRange, [&](const ParisTraffic::Pose &q, float d2) {
                if (d2 <= sq(200.f))
                    nearby.push_back(q);
                if (!q.parked && d2 <= sq(150.f)) {
                    ++stats.cars;
                    stats.vans += q.tall();
                }
                F delta = q.position - eye;
                if (glm::dot(F2(view.x, view.z), F2(delta.x, delta.z)) < -.75f * sqrtf(d2) - 4.f)
                    return;
                bool fine = d2 < sq(quality == 0 ? 44.f : quality == 1 ? 61.f : 76.f);
                // Beyond wheel detail pivot.w carries negative coverage.
                // Keep it independent of the motion slot packed in axis.w.
                float wheel = d2 > sq(fadeStart) ? -float(sm(fadeStart, roadRange, sqrtf(d2))) : q.wheel;
                groups[2 * q.variant + int(fine)].push_back(
                    {glm::vec4(q.position, wheel), glm::vec4(q.axis, q.parked ? -1.f : q.brake)});
            });
        }
        // The Seine boats have their own closed cruises. The obsolete IKS
        // straight lanes must never be submitted alongside the road network.
        for (unsigned i = 0; paris && i < cars.size(); ++i) {
            const auto &car = cars[i];
            if (!car.barge())
                continue;
            auto [p, axis, distance] = car.motion(t, true);
            F delta = p - eye;
            float d2 = glm::dot(delta, delta);
            if (d2 > sq(1000.f))
                continue;
            if (d2 < sq(410.) && wakeCount < int(wakes.size()))
                wakes[wakeCount++] = {p.x, p.z, axis.x, axis.z};
            if (glm::dot(F2(view.x, view.z), F2(delta.x, delta.z)) < -.75f * sqrtf(d2) - 15.f)
                continue;
            bool fine = d2 < sq(220. * (quality == 0 ? .58 : quality == 1 ? .8 : 1.));
            int kind = paints + int(i % 2);
            groups[2 * kind + int(fine)].push_back(
                {glm::vec4(p, float(fmod(distance / .32, 2 * pi))), glm::vec4(axis, 0.f)});
        }
        int weather = sky.x > .33f ? 1 : sky.y > .33f ? 2 : 0;
        if (!alpine) {
            const auto &roads = traffic ? *traffic : roadTraffic(paris);
            traffic::signs(mesh, roads, eye, t);
            float range = quality == 0 ? 80.f : quality == 1 ? 142.f : 170.f;
            roads.crossings(eye, t, range, [&](const auto &p, double walk, unsigned seed, bool covered) {
                paris_walk::drawWalker(mesh, eye, p, range, walk, seed, paris ? weather : int(sky.x > .43f),
                                       quality, covered, drone);
                ++stats.walkers;
            });
        }
        if (!paris && dynamic) {
            auto record = [&](const auto &local) {
                stats.walkers += local.walkers;
                stats.birds = local.birds;
                stats.boats = local.boats;
                stats.festive = local.festive;
            };
            if (alpine)
                record(
                    alpine_life::append(mesh, wakes, wakeCount, eye, view, t, sky, quality, christmas, env));
            else
                record(perth_life::waterfront(mesh, wakes, wakeCount, eye, view, t, sky, quality, christmas));
        }
        if (!paris && !alpine) {
            float range = quality == 0 ? 80.f : quality == 1 ? 142.f : 170.f;
            perth_life::streets(eye, t, range,
                                [&](const paris_walk::Place &p, double walk, unsigned seed, bool covered) {
                                    F d = p.point - eye;
                                    if (d.x * view.x + d.z * view.z < -10.f - .38f * glm::length(d))
                                        return;
                                    paris_walk::drawWalker(mesh, eye, p, range, walk, seed, sky.x > .43f,
                                                           quality, covered, drone);
                                    ++stats.walkers;
                                });
        }
        if (paris && dynamic)
            paris_birds::append(mesh, eye, t, quality);
        Mesh &tail = separateBikes ? decor : mesh;
        if (traffic) {
            if (!separateBikes)
                cycles::append(mesh, eye, t, quality, {}, drone);
            stats.walkers += promenade::append(tail, eye, t, weather, quality, drone);
        }
        if (!alpine && (paris ? traffic != nullptr : dynamic))
            stats.walkers += cafe::append(tail, paris, eye, t, weather, quality, drone);
        if (paris && dynamic && lamps && !lamps->empty()) {
            const auto before = tail.idx.size();
            festival::append(tail, eye, t, quality, *lamps);
            festival::appendFirs(tail, eye, t, quality);
            stats.festive = unsigned((tail.idx.size() - before) / 3);
            static const festival::Districts lights(resource("assets/paris/hiver.ikx"), *lamps);
            lights.visit(eye, view, quality, [&](unsigned id, glm::vec4 pivot, glm::vec4 axis) {
                groups[2 * vehicles + id].push_back({pivot, axis});
                stats.festive += unsigned(festival::fixture(id).idx.size() / 3);
            });
        }
        drops.clear();
        const int count = cpuDrops ? dropBudget(sky, quality) : 0;
        if (!count)
            return;
        const bool snow = sky.y > 0;
        // A periodic volume in world space, biased away from the near plane.
        // Wrap behind the outer fade so that every retained trajectory is
        // independent of the camera position, including on banked FPV turns.
        constexpr float span = 32.f;
        for (int i = 0; i < count; ++i) {
            unsigned seed = unsigned(i) * 7 + 4321;
            float size = float(unit(seed));
            F center(unit(seed + 1) * span, unit(seed + 2) * span, unit(seed + 3) * span);
            double speed = snow ? 1.03 + .97 * size : 13.2 + 5.3 * size;
            center.y -= float(fmod(t * speed, span));
            center.x += float(fmod(t * (snow ? .84 : 2.5), span));
            center.z += float(fmod(t * (snow ? .27 : .65), span));
            if (snow) {
                float a = float(fmod(t, 2 * pi)) + size * float(6 * pi);
                center += F(.32f * sinf(a), .12f * sinf(2 * a), .21f * cosf(a));
            }
            F q = center - eye;
            q -= span * glm::floor(q / span + .5f);
            if (glm::dot(q, q) > sq(span * .5f) || glm::dot(q, view) < .12f)
                continue;
            drops.emplace_back(q + eye, size);
        }
    }
    size_t vertexCount() const {
        size_t count = 0;
        for (auto *part : parts())
            count += part->v.size();
        return count;
    }
    size_t indexCount() const {
        size_t count = 0;
        for (auto *part : parts())
            count += part->idx.size();
        return count;
    }
    void writeVertices(void *destination) const {
        auto *dst = static_cast<unsigned char *>(destination);
        for (auto *part : parts()) {
            const size_t bytes = part->v.size() * sizeof(Vertex);
            if (bytes) {
                std::memcpy(dst, part->v.data(), bytes);
                dst += bytes;
            }
        }
    }
    // SDL maps a byte buffer, so do not assume alignment for index stores.
    void writeIndices(void *destination) const {
        auto *dst = static_cast<unsigned char *>(destination);
        unsigned base = 0;
        for (auto *part : parts()) {
            const size_t bytes = part->idx.size() * sizeof(unsigned);
            if (bytes && !base) {
                std::memcpy(dst, part->idx.data(), bytes);
                dst += bytes;
            } else {
                for (auto index : part->idx) {
                    unsigned combined = base + index;
                    std::memcpy(dst, &combined, sizeof(combined));
                    dst += sizeof(combined);
                }
            }
            base += unsigned(part->v.size());
        }
    }

    void finish(bool merge = true) {
        stats.walkers += streetCount[0] + streetCount[1];
        if (!merge)
            return;
        for (auto *part : {&secondWalk, &extra, &bikes[0], &bikes[1], &decor}) {
            if (part->v.empty())
                continue;
            if (people.v.empty()) {
                std::swap(people, *part);
                continue;
            }
            unsigned first = unsigned(people.v.size());
            people.v.insert(people.v.end(), part->v.begin(), part->v.end());
            for (auto index : part->idx)
                people.idx.push_back(first + index);
            part->v.clear();
            part->idx.clear();
        }
    }

    void update(const ParisMoment &frame, const std::vector<Car> &cars, bool merge = true) {
        resetMeshes();
        streets(frame);
        surroundings(frame, cars);
        finish(merge);
    }
};

// One frame in flight. Jobs only read the submitted snapshot and immutable
// city data. All finish before we publish the scene or recycle the buffers.
class ParisWorker {
    struct Lane {
        std::binary_semaphore run{0}, done{0};
        std::exception_ptr failure;
        bool stopping = false;
        std::thread thread;
        void start(auto task) {
            thread = std::thread([this, task] {
                for (;;) {
                    run.acquire();
                    if (stopping)
                        return;
                    failure = nullptr;
                    try {
                        task();
                    } catch (...) {
                        failure = std::current_exception();
                    }
                    done.release();
                }
            });
        }
        ~Lane() {
            if (thread.joinable()) {
                stopping = true;
                run.release();
                thread.join();
            }
        }
    };
    ParisMoment request{};
    const std::vector<Car> *cars = nullptr;
    static constexpr unsigned maxJobs = 5;
    std::array<Lane, maxJobs> lanes;
    unsigned available = 0, walkJobs = 0, bikeJobs = 0;
    ActorRange routes{};
    bool busy = false;
    const bool merge;

    static ActorRange nearWalkers(const ParisMoment &f) {
        ActorRange range{0, 0};
        auto include = [&](unsigned i) {
            if (!range.end)
                range.first = i;
            range.end = i + 1;
        };
        if (f.alpine)
            return range;
        if (f.paris) {
            for (unsigned i = f.race ? 1 : 0; i < std::size(paris_walk::courses); ++i)
                if (paris_walk::nearCourse(paris_walk::courses[i], f.eye, paris_walk::walkRange(f.quality)))
                    include(i);
        } else if (f.dynamic) {
            for (unsigned i = 0; i < std::size(perth_life::walks); ++i)
                if (perth_life::nearCourse(perth_life::walks[i], f.eye, perth_life::walkRange(f.quality)))
                    include(i);
        }
        return range;
    }

    static ActorRange partition(ActorRange all, unsigned part, unsigned jobs) {
        if (jobs == 1)
            return all;
        unsigned mid = (all.first + all.end) / 2;
        return part ? ActorRange{mid, all.end} : ActorRange{all.first, mid};
    }
    void work(unsigned slot) {
        if (activeJobs() == 1) {
            result.update(request, *cars, merge);
        } else if (slot == 0) {
            result.surroundings(request, *cars, bikeJobs != 0);
        } else if (slot <= walkJobs) {
            unsigned part = slot - 1;
            result.streets(request, part, partition(routes, part, walkJobs));
        } else {
            unsigned part = slot - 1 - walkJobs;
            cycles::append(result.bikes[part], request.eye, request.elapsed, request.quality,
                           partition({0, cycles::count}, part, bikeJobs), request.drone);
        }
    }
    void collect() {
        for (unsigned i = 0; i < activeJobs(); ++i)
            lanes[i].done.acquire();
        busy = false;
    }

  public:
    ParisActivity result;
    // Leave room for simulation, streaming and the graphics driver. Sleeping
    // lanes are never woken for absent routes, including at the alpine lake.
    static unsigned budget(unsigned logical) {
        return logical >= 12 ? 5 : logical >= 8 ? 4 : logical >= 6 ? 3 : logical >= 4 ? 2 : 1;
    }
    unsigned activeJobs() const { return 1 + walkJobs + bikeJobs; }
    explicit ParisWorker(bool parallel = true, bool mergeMeshes = true,
                         unsigned limit = budget(std::thread::hardware_concurrency()))
        : merge(mergeMeshes) {
        const unsigned target = parallel ? clamp(limit, 1u, maxJobs) : 1;
        for (; available < target; ++available) {
            try {
                lanes[available].start([this, i = available] { work(i); });
            } catch (const std::system_error &) {
                if (!available)
                    throw;
                break; // Use the workers already created under a low thread quota.
            }
        }
    }
    void submit(ParisMoment frame, const std::vector<Car> &traffic) {
        wait();
        request = frame;
        cars = &traffic;
        walkJobs = bikeJobs = 0;
        if (available > 1 && !frame.alpine) {
            routes = nearWalkers(frame);
            walkJobs = routes.end != 0;
            if (available > 1 + walkJobs && frame.traffic &&
                cycles::nearTrack(frame.eye, cycles::drawRange(frame.quality)))
                bikeJobs = min(2u, available - 1 - walkJobs);
            if (available > activeJobs() && routes.end - routes.first > 1)
                ++walkJobs;
        }
        if (activeJobs() > 1)
            result.resetMeshes();
        busy = true;
        for (unsigned i = 0; i < activeJobs(); ++i)
            lanes[i].run.release();
    }
    void wait() {
        if (!busy)
            return;
        collect();
        for (unsigned i = 0; i < activeJobs(); ++i)
            if (lanes[i].failure)
                std::rethrow_exception(lanes[i].failure);
        if (activeJobs() > 1)
            result.finish(merge);
    }
    ~ParisWorker() {
        if (busy)
            collect();
    }
};
} // namespace ik
