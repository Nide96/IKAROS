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
#include <exception>
#include <semaphore>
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
};

struct ParisActivity {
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
    Mesh people;
    std::array<glm::vec4, 4> wakes{};
    int wakeCount = 0;
    struct Stats {
        unsigned cars = 0, vans = 0, festive = 0, walkers = 0, birds = 0, boats = 0;
    } stats;
    std::vector<ParisTraffic::Pose> nearby;
    void update(const ParisMoment &frame, const std::vector<Car> &cars) {
        auto [eye, view, t, sky, quality, race, paris, cpuDrops, dynamic, traffic, lamps, alpine, christmas,
              env] = frame;
        for (auto &g : groups)
            g.clear();
        wakeCount = 0;
        stats = {};
        nearby.clear();
        // Perth adds local routes to the existing 542 vehicles. In Paris
        // the newer network replaces the old road lanes entirely.
        const auto *network = !paris && !alpine ? &perthTraffic() : traffic;
        if (network) {
            network->visit(eye, t, quality == 0 ? 340.f : 650.f, [&](const ParisTraffic::Pose &q, float d2) {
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
                groups[2 * q.variant + int(fine)].push_back(
                    {glm::vec4(q.position, q.wheel), glm::vec4(q.axis, q.parked ? -1.f : q.brake)});
            });
        }
        for (unsigned i = 0; i < cars.size(); ++i) {
            const auto &car = cars[i];
            bool boat = car.barge();
            if (traffic && !boat)
                continue;
            F delta = car.center - eye;
            float limit = boat ? 1000.f : quality == 0 ? 340.f : 650.f;
            if (glm::dot(delta, delta) > sq(limit + car.period + 65.f))
                continue;
            auto [p, axis, distance] = car.motion(t, paris);
            delta = p - eye;
            float d2 = glm::dot(delta, delta);
            if (d2 > sq(limit))
                continue;
            if (!paris && !boat && d2 <= sq(150.f))
                ++stats.cars;
            if (boat && d2 < sq(410.) && wakeCount < int(wakes.size()))
                wakes[wakeCount++] = {p.x, p.z, axis.x, axis.z};
            // Mirror shares the horizontal cone but can see below the eye.
            float nearRadius = boat ? 15.f : 4.f;
            if (glm::dot(F2(view.x, view.z), F2(delta.x, delta.z)) < -.75f * sqrtf(d2) - nearRadius)
                continue;
            bool fine = d2 < sq((boat ? 220. : 76.) * (quality == 0 ? .58 : quality == 1 ? .8 : 1.));
            int kind = boat ? paints + int(i % 2) : int((i * 7) % paints);
            float brake = (boat || !paris) ? 0.f : float(sm(.35, .85, -cos(t * .64 + car.start * .82)));
            groups[2 * kind + int(fine)].push_back(
                {glm::vec4(p, float(fmod(distance / .32, 2 * pi))), glm::vec4(axis, brake)});
        }
        people.v.clear();
        people.idx.clear();
        int weather = sky.x > .33f ? 1 : sky.y > .33f ? 2 : 0;
        if (paris)
            walkers(people, eye, t, weather, quality, race);
        if (!paris && dynamic) {
            auto record = [&](const auto &local) {
                stats.walkers = local.walkers;
                stats.birds = local.birds;
                stats.boats = local.boats;
                stats.festive = local.festive;
            };
            if (alpine)
                record(alpine_life::append(people, wakes, wakeCount, eye, view, t, sky, quality, christmas,
                                           env));
            else
                record(perth_life::append(people, wakes, wakeCount, eye, view, t, sky, quality, christmas));
        }
        if (!paris && !alpine) {
            float range = quality == 0 ? 80.f : quality == 1 ? 142.f : 170.f;
            perth_life::streets(eye, t, range, [&](const paris_walk::Place &p, double walk, unsigned seed,
                                                   bool covered) {
                F d = p.point - eye;
                if (d.x * view.x + d.z * view.z < -10.f - .38f * glm::length(d))
                    return;
                paris_walk::drawWalker(people, eye, p, range, walk, seed, sky.x > .43f, quality, covered);
                ++stats.walkers;
            });
        }
        if (paris && dynamic)
            paris_birds::append(people, eye, t, quality);
        if (traffic) {
            cycles::append(people, eye, t, quality);
            promenade::append(people, eye, t, weather, quality);
        }
        if (paris && dynamic && lamps && !lamps->empty()) {
            const auto before = people.idx.size();
            festival::append(people, eye, t, quality, *lamps);
            festival::appendFirs(people, eye, t, quality);
            stats.festive = unsigned((people.idx.size() - before) / 3);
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
};

// One CPU worker, one frame in flight, no GL calls and no access to the
// mutable streaming cache. Overlap the work with visibility and shadow passes.
struct ParisWorker {
    ParisActivity result;
    std::binary_semaphore start{0}, finished{0};
    std::exception_ptr failure;
    ParisMoment request{};
    const std::vector<Car> *cars = nullptr;
    bool busy = false;
    std::thread thread;
    ParisWorker()
        : thread([this] {
              while (true) {
                  start.acquire();
                  if (!cars)
                      return;
                  try {
                      result.update(request, *cars);
                  } catch (...) {
                      failure = std::current_exception();
                  }
                  finished.release();
              }
          }) {}
    void submit(ParisMoment frame, const std::vector<Car> &traffic) {
        wait();
        request = frame;
        cars = &traffic;
        busy = true;
        start.release();
    }
    void wait() {
        if (busy) {
            finished.acquire();
            busy = false;
            if (failure)
                std::rethrow_exception(failure);
        }
    }
    ~ParisWorker() {
        if (busy)
            finished.acquire();
        cars = nullptr;
        start.release();
        thread.join();
    }
};
} // namespace ik
