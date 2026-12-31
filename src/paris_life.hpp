#pragma once
#include "paris_birds.hpp"
#include "paris_moulin.hpp"
#include "paris_funicular.hpp"
#include "weather.hpp"
#include "paris_transport.hpp"
#include "deuche.hpp"
#include "paris_walk.hpp"
#include "paris_traffic.hpp"
#include "paris_vans.hpp"
#include "rail_render.hpp"
#include "voyageurs.hpp"
#include "halles_social.hpp"
#include "furniture.hpp"
#include "city_walks_render.hpp"
#include "marais_vie.hpp"
#include "forum.hpp"
#include "canal_walks.hpp"
#include "cadet_walks.hpp"
#include "montorgueil_walks.hpp"
#include "onze_walks.hpp"
#include "paris_cycles.hpp"
#include "paris_promeneurs.hpp"
#include "paris_illuminations.hpp"
#include "paris_sapins.hpp"
#include "alpine_life.hpp"
#include "perth_life.hpp"
#include "perth_walk.hpp"
#include "traffic_signs.hpp"
#include "terrace_render.hpp"
#include "quais_guinguettes.hpp"
#include "quais_margelles_render.hpp"
#include "quais_oiseaux.hpp"
#include "quais_pietons.hpp"
#include "quais_repos_render.hpp"
#include "quais_passages.hpp"
#include "quais_iena.hpp"
#include "quais_tuileries.hpp"
#include "tuileries_mobility_render.hpp"
#include "quais_neuf.hpp"
#include "quais_rambuteau.hpp"
#include "quais_rambuteau_stores_render.hpp"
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
    int light = 1;
    bool variableWeather = false;
    int weather() const { return paris ? (sky.x > .33f ? 1 : sky.y > .33f ? 2 : 0) : int(sky.x > .43f); }
    float range() const { return quality == 0 ? 80.f : quality == 1 ? 142.f : 170.f; }
    bool hasLocalWalks() const {
        return !alpine && (paris || dynamic) &&
               (city_walks::near(paris, eye, quality) || marais_vie::near(paris, eye, marais_vie::horizon) ||
                forum::near(paris, eye, city_walks::range(quality)) ||
                canal_walks::near(paris, eye, city_walks::range(quality)) ||
                cadet_walks::near(paris, eye, city_walks::range(quality)) ||
                montorgueil_walks::near(paris, eye, city_walks::range(quality)) ||
                onze_walks::near(paris, eye, city_walks::range(quality)));
    }
};

struct ParisActivity {
    static constexpr float fadeStart = 520.f, roadRange = 650.f;
    struct Actor {
        glm::vec4 pivot; // xyz origin, wheel angle
        glm::vec4 axis;  // forward, braking
    };
    static constexpr int paints = 12, touring = deuche::Tour::livery, vehicles = touring + 1;
    static_assert(touring == paints + 2 + 3);
    static constexpr int streetside = vehicles + rail::models, fixtures = streetside + furniture::models,
                         models = fixtures + 2;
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
        if (id >= fixtures)
            return festival::fixture(index - 2 * fixtures);
        if (id >= streetside)
            return furniture::model(index - 2 * streetside);
        if (id >= vehicles)
            return rail::model(index - 2 * vehicles);
        if (id == touring)
            return deuche::car(index % 2);
        if (id >= paints + 2)
            return parisVan(id - paints - 2, index % 2);
        return id < paints ? parisCar(id, palette[id], index % 2) : parisCruise(id % 2, index % 2);
    }
    std::array<std::vector<Actor>, models * 2> groups;
    std::vector<glm::vec4> drops;
    // Each job owns a disjoint mesh and its counters. They are reduced in
    // drawing order at join, regardless of which worker finished first.
    struct alignas(64) Layer : Mesh {
        unsigned walkers = 0;
    };
    Layer people, secondWalk, thirdWalk, fourthWalk, extra, crossings, passengers, waterfront, bikes[2],
        decor, local, platformContacts;
    // Index ranges relative to the waterfront layer. Offsets of earlier
    // layers are only known after all threads have joined.
    ActorRange iena{0, 0}, moored{0, 0};
    std::array<glm::vec4, 4> wakes{};
    std::array<Car::WakePath, 4> wakePaths{};
    int wakeCount = 0;
    struct Stats {
        unsigned cars = 0, vans = 0, festive = 0, walkers = 0, birds = 0, boats = 0, trains = 0;
        unsigned furniture = 0, passengers = 0, locals = 0;
    } stats;
    std::vector<ParisTraffic::Pose> nearby;

    static auto layers(auto &s) {
        return std::array{&s.people, &s.secondWalk, &s.thirdWalk, &s.fourthWalk, &s.extra, &s.crossings,
                          &s.passengers, &s.waterfront, &s.bikes[0], &s.bikes[1], &s.decor, &s.local,
                          &s.platformContacts};
    }
    auto parts() const { return layers(*this); }
    void resetMeshes() {
        iena = moored = {0, 0};
        for (auto *m : layers(*this)) {
            m->v.clear();
            m->idx.clear();
            m->walkers = 0;
        }
        for (auto &g : groups)
            g.clear();
        wakeCount = 0;
        stats = {};
        nearby.clear();
        drops.clear();
    }
    void streets(const ParisMoment &frame, unsigned part = 0, ActorRange routes = {}) {
        if (frame.alpine)
            return;
        auto &mesh = part ? secondWalk : people;
        if (frame.paris)
            mesh.walkers = walkers(mesh, frame.eye, frame.elapsed, frame.weather(), frame.quality, frame.race,
                                   frame.direction, frame.drone, routes);
        else if (frame.dynamic)
            mesh.walkers = perth_life::walkers(mesh, frame.eye, frame.direction, frame.elapsed, frame.sky,
                                               frame.quality, frame.drone, routes);
    }
    void vehiclesAndBoats(const ParisMoment &frame, const std::vector<Car> &cars) {
        const F eye = frame.eye, view = frame.direction;
        const double t = frame.elapsed;
        const int quality = frame.quality;
        const bool paris = frame.paris;
        const auto *traffic = frame.traffic;
        // Keep the road horizon fixed during adaptive detail changes and
        // FPV rolls. Only the mesh, never the roadside population, changes.
        {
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
                float wheel = d2 > sq(fadeStart) ? -float(sm(fadeStart, roadRange, sqrtf(d2)))
                                                 : roads.wheelPose(q, d2, t);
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
            if (d2 < sq(410.) && wakeCount < int(wakes.size()) && car.straight() > 0.) {
                wakePaths[wakeCount] = car.wakePath(distance);
                wakes[wakeCount++] = {p.x, p.z, axis.x, axis.z};
            }
            if (glm::dot(F2(view.x, view.z), F2(delta.x, delta.z)) < -.75f * sqrtf(d2) - 15.f)
                continue;
            bool fine = d2 < sq(220. * (quality == 0 ? .58 : quality == 1 ? .8 : 1.));
            int kind = paints + int(i % 2);
            groups[2 * kind + int(fine)].push_back(
                {glm::vec4(p, float(fmod(distance / .32, 2 * pi))), glm::vec4(axis, 0.f)});
        }
    }
    void structures(const ParisMoment &f) {
        if (f.paris)
            stats.trains =
                rail::draw(extra, f.eye, f.direction, f.elapsed, f.quality, groups.data() + 2 * vehicles);
        stats.furniture =
            furniture::draw(f.paris, f.eye, f.direction, f.quality, groups.data() + 2 * streetside, &extra);
    }
    void footTraffic(const ParisMoment &f, bool station) {
        auto &mesh = station ? passengers : crossings;
        auto walker = [&](const auto &p, double walk, unsigned seed, bool covered) {
            paris_walk::drawWalker(mesh, f.eye, p, f.range(), walk, seed, f.weather(), f.quality, covered,
                                   f.drone, station && f.paris ? &platformContacts : nullptr);
            ++mesh.walkers;
        };
        if (station) {
            voyageurs::visit(f.paris, f.eye, f.elapsed, f.range(), walker, true);
            // Keep the same population across adaptive detail changes.
            halles_social::visit(f.paris, f.eye, f.elapsed, halles_social::horizon,
                                 [&](const auto &p, double walk, unsigned seed, bool covered) {
                                     F d = p.point - f.eye;
                                     if (d.x * f.direction.x + d.z * f.direction.z < -10.f - .70f * glm::length(d))
                                         return;
                                     paris_walk::drawWalker(mesh, f.eye, p, halles_social::horizon, walk, seed,
                                                            f.weather(), f.quality, covered, f.drone);
                                     ++mesh.walkers;
                                 });
        } else {
            const auto &roads = f.traffic ? *f.traffic : roadTraffic(f.paris);
            traffic::signs(mesh, roads, f.eye, f.elapsed);
            roads.crossings(f.eye, f.elapsed, f.range(), walker);
            if (f.paris && f.traffic) {
                auto bike = [&](auto... args) {
                    cycles::drawBike(mesh, f.elapsed, f.quality, f.drone, args...);
                };
                roads.linked().bicycle(f.eye, f.elapsed, cycles::drawRange(f.quality), bike);
                marais_vie::bicycle(f.eye, f.elapsed, marais_vie::horizon, bike);
            }
        }
    }
    void environment(const ParisMoment &f) {
        const F eye = f.eye, view = f.direction;
        const double t = f.elapsed;
        const int quality = f.quality;
        auto &mesh = waterfront;
        if (f.paris) {
            rambuteau::drawStores(mesh, eye);
            // The street remains busy in both engines, including when cars are disabled.
            const float distance = quality == 2 ? 97.f : quality ? 79.f : 54.f;
            rambuteau::visit(true, eye, t, distance, f.drone, [&](const city_walks::Person &p) {
                F delta = p.place.point - eye;
                float d2 = glm::dot(delta, delta);
                if (d2 > 36.f && glm::dot(delta, view) < -.32f * sqrtf(d2)) return;
                city_walks::draw(mesh, {}, p, f.weather(), paris_walk::figureDetail(quality, d2));
                ++mesh.walkers;
            });
            quais_margelles::append(mesh, eye);
            stats.boats = quais_ports::append(mesh, eye, t, f.weather(), quality, f.drone, f.light, &moored);
            quais_passages::append(mesh, eye, t, f.weather(), quality, f.drone);
            iena.first = unsigned(mesh.idx.size());
            quais_iena::append(mesh, eye, quality);
            iena.end = unsigned(mesh.idx.size());
            if (!f.race)
                mesh.walkers += tuileries_mobility::append(mesh, eye, view, t, quality, f.drone);
            quais_neuf::append(mesh, eye, quality);
            // The GL renderer does not supply a motor traffic network. The
            // low banks are pedestrian routes, shared by both render paths.
            if (f.dynamic)
                paris_birds::append(mesh, eye, t, quality);
            stats.birds = quais_oiseaux::append(mesh, eye, t, f.weather(), quality, f.drone);
            mesh.walkers += quais_repos::append(mesh, eye, t, f.weather(), quality, f.drone, true);
            mesh.walkers += quais_pietons::append(mesh, eye, t, f.weather(), quality, f.drone);
            return;
        }
        // Only the Paris boats write wakes in vehiclesAndBoats.
        if (f.dynamic) {
            const auto record = [&](const auto &activity) {
                mesh.walkers += activity.walkers;
                stats.birds = activity.birds;
                stats.boats = activity.boats;
                stats.festive = activity.festive;
            };
            if (f.alpine)
                record(alpine_life::append(mesh, wakes, wakeCount, eye, view, t, f.sky, quality, f.christmas,
                                           f.env));
            else
                record(perth_life::waterfront(mesh, wakes, wakeCount, eye, view, t, f.sky, quality,
                                              f.christmas));
        }
        if (!f.alpine)
            perth_life::streets(eye, t, f.range(),
                                [&](const paris_walk::Place &p, double walk, unsigned seed, bool covered) {
                                    F d = p.point - eye;
                                    if (d.x * view.x + d.z * view.z < -10.f - .38f * glm::length(d))
                                        return;
                                    paris_walk::drawWalker(mesh, eye, p, f.range(), walk, seed, f.weather(),
                                                           quality, covered, f.drone);
                                    ++mesh.walkers;
                                });
    }
    void neighbourhood(const ParisMoment &f) {
        local.walkers = city_walks::append(local, f.paris, f.eye, f.direction, f.elapsed, f.weather(),
                                           f.quality, f.light, f.variableWeather, f.drone);
        auto draw = [&](const city_walks::Course &course, const city_walks::Person &p) {
            F d = p.place.point - f.eye;
            float d2 = glm::dot(d, d);
            if (d.x * f.direction.x + d.z * f.direction.z < -10.f - .70f * sqrtf(d2))
                return;
            city_walks::draw(local, course, p, f.weather(), paris_walk::figureDetail(f.quality, d2));
            ++local.walkers;
        };
        marais_vie::visit(f.paris, f.eye, f.elapsed, marais_vie::horizon, f.drone,
                          [&](const marais_vie::Way &way, const city_walks::Person &p) { draw(way.route, p); });
        forum::visit(f.paris, f.eye, f.elapsed, city_walks::range(f.quality), f.drone,
                     [&](const city_walks::Person &p) { draw({}, p); });
        canal_walks::visit(f.paris, f.eye, f.elapsed, city_walks::range(f.quality), f.drone,
                           [&](const city_walks::Person &p) { draw({}, p); });
        cadet_walks::visit(f.paris, f.eye, f.elapsed, city_walks::range(f.quality), f.drone,
                           [&](const city_walks::Person &p) { draw({}, p); });
        montorgueil_walks::visit(f.paris, f.eye, f.elapsed, city_walks::range(f.quality), f.drone,
                                 [&](const city_walks::Person &p) { draw({}, p); });
        onze_walks::visit(f.paris, f.eye, f.elapsed, city_walks::range(f.quality), f.drone,
                          [&](const city_walks::Person &p) { draw({}, p); });
    }
    void district(const ParisMoment &f) {
        const F eye = f.eye, view = f.direction;
        const double t = f.elapsed;
        const int quality = f.quality, weather = f.weather();
        const auto *lamps = f.lamps;
        auto &tail = decor;
        if (f.paris) {
            cabaret::append(tail, eye, t);
            funicular::append(tail, eye, t);
        }
        if (f.traffic)
            tail.walkers += promenade::append(tail, eye, t, weather, quality, f.drone);
        if (f.paris || f.dynamic)
            tail.walkers += cafe::append(tail, f.paris, eye, t, weather, quality, f.drone, f.light,
                                         f.variableWeather, f.paris && !f.traffic);
        if (f.paris && f.dynamic && lamps && !lamps->empty()) {
            const auto before = tail.idx.size();
            festival::append(tail, eye, t, quality, *lamps);
            festival::appendFirs(tail, eye, t, quality);
            stats.festive = unsigned((tail.idx.size() - before) / 3);
            static const festival::Districts lights(resource("assets/paris/hiver.ikx"), *lamps);
            lights.visit(eye, view, quality, [&](unsigned id, glm::vec4 pivot, glm::vec4 axis) {
                groups[2 * fixtures + id].push_back({pivot, axis});
                stats.festive += unsigned(festival::fixture(id).idx.size() / 3);
            });
        }
    }
    void precipitation(const ParisMoment &f) {
        const F eye = f.eye, view = f.direction;
        const double t = f.elapsed;
        const F2 sky = f.sky;
        const int count = f.cpuDrops ? dropBudget(sky, f.quality) : 0;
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
        stats.passengers = passengers.walkers;
        stats.locals = local.walkers;
        for (const auto *part : parts())
            stats.walkers += part->walkers;
        if (iena.end > iena.first || moored.end > moored.first) {
            unsigned base = 0;
            for (const auto *part : parts()) {
                if (part == &waterfront)
                    break;
                base += unsigned(part->idx.size());
            }
            for (auto *range : {&iena, &moored})
                if (range->end > range->first) {
                    range->first += base;
                    range->end += base;
                }
        }
        if (!merge)
            return;
        for (auto *part : layers(*this)) {
            if (part == &people || part->v.empty())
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
        if (!frame.alpine) {
            streets(frame);
            vehiclesAndBoats(frame, cars);
            structures(frame);
            footTraffic(frame, false);
            footTraffic(frame, true);
            if (frame.traffic)
                cycles::append(bikes[0], frame.eye, frame.elapsed, frame.quality, {}, frame.drone);
            if (frame.hasLocalWalks())
                neighbourhood(frame);
            district(frame);
        }
        environment(frame);
        precipitation(frame);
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
    enum class Task {
        Road,
        WalkA,
        WalkB,
        WalkC,
        WalkD,
        BikesA,
        BikesB,
        People,
        Platform,
        Water,
        Signals,
        Decor,
        Static,
        Rain,
        Count
    };
    static constexpr unsigned maxJobs = 8;
    std::array<Lane, maxJobs> lanes;
    std::array<Task, unsigned(Task::Count)> tasks{};
    unsigned available = 0, workers = 1, count = 0;
    ActorRange routes{};
    struct FigureJob {
        paris_walk::Place place;
        double walk;
        unsigned seed, weight;
        bool covered;
    };
    std::vector<FigureJob> figures;
    std::array<ActorRange, 4> batches{};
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
    // At plaza height a single route may contain most of the close-up
    // figures. Plan motion once (including pair interactions), then balance
    // geometry across contiguous spans. No sorting or change to draw order.
    void planFigures() {
        unsigned weight = 0;
        paris_walk::visible(request.eye, request.direction, request.elapsed, paris_walk::walkRange(request.quality),
                            request.race, routes, [&](const auto &place, double walk, unsigned seed, bool covered) {
            const F d = place.point - request.eye;
            const int lod = paris_walk::figureDetail(request.quality, glm::dot(d, d));
            const unsigned cost = lod == 2 ? 16 : lod == 1 ? 4 : 1;
            figures.push_back({place, walk, seed, cost, covered});
            weight += cost;
        });
        constexpr Task jobs[]{Task::WalkA, Task::WalkB, Task::WalkC, Task::WalkD};
        const unsigned n = std::min({4u, unsigned(figures.size()), (weight + 15) / 16});
        unsigned next = 0, done = 0;
        for (unsigned i = 0; i < n; ++i) {
            const unsigned first = next;
            do {
                done += figures[next++].weight;
            } while (next < figures.size() - (n - i - 1) &&
                     (2 * done + figures[next].weight) * n < 2 * weight * (i + 1));
            batches[i] = {first, next};
            tasks[count++] = jobs[i];
        }
    }
    void plan() {
        count = 0;
        workers = 1;
        if (available == 1 || request.alpine)
            return;
        auto add = [&](Task task) { tasks[count++] = task; };
        // Feed the longest mesh batches first. Nothing here mutates the
        // previous frame until all of its readers have finished.
        add(Task::Road);
        routes = nearWalkers(request);
        figures.clear();
        if (routes.end && !merge && request.paris && request.quality == 2 && available >= 6)
            planFigures();
        else if (routes.end) {
            add(Task::WalkA);
            if (routes.end - routes.first > 1)
                add(Task::WalkB);
        }
        if (!request.paris)
            add(Task::Water);
        if (request.traffic && cycles::nearTrack(request.eye, cycles::drawRange(request.quality))) {
            add(Task::BikesA);
            add(Task::BikesB);
        }
        if (voyageurs::near(request.paris, request.eye, request.range()) ||
            halles_social::near(request.paris, request.eye, halles_social::horizon))
            add(Task::Platform);
        if (request.hasLocalWalks())
            add(Task::People);
        if (request.paris || request.dynamic)
            add(Task::Decor);
        add(Task::Static);
        add(Task::Signals);
        if (request.paris)
            add(Task::Water);
        if (request.cpuDrops && ParisActivity::dropBudget(request.sky, request.quality))
            add(Task::Rain);
        workers = min(available, count);
    }
    void work(unsigned slot) {
        if (workers == 1) {
            result.update(request, *cars, merge);
            return;
        }
        for (unsigned i = slot; i < count; i += workers) {
            const Task task = tasks[i];
            switch (task) {
            case Task::Road:
                result.vehiclesAndBoats(request, *cars);
                break;
            case Task::WalkA:
            case Task::WalkB:
            case Task::WalkC:
            case Task::WalkD: {
                const unsigned part = unsigned(task) - unsigned(Task::WalkA);
                if (figures.empty()) {
                    result.streets(request, part, partition(routes, part, routes.end - routes.first > 1 ? 2 : 1));
                    break;
                }
                auto &mesh = *ParisActivity::layers(result)[part];
                const auto batch = batches[part];
                for (unsigned j = batch.first; j < batch.end; ++j) {
                    const auto &p = figures[j];
                    paris_walk::drawWalker(mesh, request.eye, p.place, paris_walk::walkRange(request.quality),
                                           p.walk, p.seed, request.weather(), request.quality, p.covered, request.drone);
                }
                mesh.walkers = batch.end - batch.first;
                break;
            }
            case Task::BikesA:
            case Task::BikesB: {
                unsigned part = task == Task::BikesB;
                cycles::append(result.bikes[part], request.eye, request.elapsed, request.quality,
                               partition({0, cycles::count}, part, 2), request.drone);
                break;
            }
            case Task::People:
                result.neighbourhood(request);
                break;
            case Task::Water:
                result.environment(request);
                break;
            case Task::Platform:
                result.footTraffic(request, true);
                break;
            case Task::Signals:
                result.footTraffic(request, false);
                break;
            case Task::Decor:
                result.district(request);
                break;
            case Task::Static:
                result.structures(request);
                break;
            case Task::Rain:
                result.precipitation(request);
                break;
            case Task::Count:
                break;
            }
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
        return logical >= 16   ? 8
               : logical >= 12 ? 6
               : logical >= 8  ? 4
               : logical >= 6  ? 3
               : logical >= 4  ? 2
                               : 1;
    }
    unsigned activeJobs() const { return workers; }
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
        plan();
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
