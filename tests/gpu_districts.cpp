// CPU-only replay of district selection and texture residency. No graphics
// device or clock is involved. Keep the two schedules on identical poses.
#include "gpu/city.hpp"
#include "gpu/textures.hpp"
#include "city_routes.hpp"
#include <iostream>
#include <string_view>

using namespace ik;
namespace city = ik::gpu::city;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

struct Frame {
    F eye, velocity;
    double seconds;
    std::optional<F> cut{};
};

Frame demo(CityRoute path, double seconds) {
    // Match Pilot::upcomingCut, including the street pass and the 30 s loop.
    Flight f;
    const double t = std::fmod(seconds, 30.);
    cityRoute(f, path, t, true);
    const double cut = path == CityRoute::Paris && t < 20.  ? 20.
                       : path == CityRoute::Quay && t < 22. ? 22.
                       : path == CityRoute::Quay && t < 26. ? 26.
                                                            : 30.;
    Frame frame{F(f.a.p), F(f.a.v), t};
    if (t >= cut - 3.) {
        Flight next;
        cityRoute(next, path, cut == 30. ? 0. : cut, true);
        frame.cut = F(next.a.p);
    }
    return frame;
}

enum class Path { Orbit, Eight, Slalom };
Frame banking(bool paris, Path path, double t) {
    const double a = paris ? 2911. : 121., b = paris ? -841. : -735.;
    if (path == Path::Orbit) {
        const double r = 136., q = t * .435;
        return {F(a + r * cos(q), 16 + 10 * sin(2 * q), b + r * sin(q)),
                F(-r * .435 * sin(q), 8.7 * cos(2 * q), r * .435 * cos(q)), t};
    }
    if (path == Path::Eight) {
        const double r = 196., q = t * .27;
        return {F(a + r * cos(q), 38 + 24 * sin(2 * q), b + r * .63 * sin(2 * q)),
                F(-r * .27 * sin(q), 12.96 * cos(2 * q), r * .54 * .63 * cos(2 * q)), t};
    }
    const double r = 170., q = t * .41;
    return {F(a + 38 * t + r * .35 * sin(q), 25 + 14 * sin(.38 * t), b + r * .8 * sin(q)),
            F(38 + r * .35 * .41 * cos(q), 5.32 * cos(.38 * t), r * .8 * .41 * cos(q)), t};
}

void prediction() {
    for (float sign : {-1.f, 1.f}) {
        gpu::Tracker tracker;
        for (int i = 0; i < 240; ++i) {
            double t = i / 60.;
            auto at = [=](double u) { return F(115. * cos(.4 * u), 6. * u, sign * 115. * sin(.4 * u)); };
            F v(-46. * sin(.4 * t), 6., sign * 46. * cos(.4 * t));
            auto plan = tracker.observe(at(t), v, t);
            if (i > 60) {
                require(glm::distance(at(t) + plan.travel, at(t + 3.)) < .04f,
                        "Banking forecast misses the arc");
                require(glm::distance(at(t) + plan.early, at(t + 1.5)) < .04f, "Missing half-curve");
            }
        }
        auto seek = tracker.observe(F(0), F(20, 0, 0), .1);
        require(seek.travel == F(60, 0, 0), "Replay seek retained a previous turn");
        auto cut = tracker.observe(F(1000), F(20, 0, 1), .115);
        require(cut.travel == F(60, 0, 3), "Heading history survived a teleport");
        auto reverse = tracker.observe(F(1000), F(-20, 0, 0), .13);
        require(reverse.travel == F(-60, 0, 0), "Reversal predicted a loop");
        require(glm::length(tracker.observe(F(1000), F(-340, 96, -12), .15).travel) < 192.01f,
                "Unbounded prefetch in a climb");
    }
}

struct Totals {
    size_t urgentPages = 0, warmPages = 0, urgentTiles = 0, warmTiles = 0, tilesBytes = 0;
};

// One speculative geometry slot per frame, available at the next sample.
// This is a deterministic pressure model, not a timing or transfer benchmark.
struct Run {
    bool paris, legacy;
    std::vector<city::Page> pages;
    gpu::CityImages images;
    gpu::Tracker tracker;
    F anchor{1.e8f};
    city::Forecast forecast;
    std::vector<std::pair<float, city::Page *>> queue;
    std::vector<unsigned> active;
    std::array<std::array<uint32_t, 64>, 2> atlas{}, reserve{};
    std::array<std::array<bool, 64>, 2> ready{};
    size_t resident = 0, peak = 0, capacity = 0;
    Totals counts{};

    Run(bool map, bool old)
        : paris(map), legacy(old), pages(city::layout(perthMap(map).metro, true)), images(map) {}

    void load(city::Page &p) {
        require(!p.loaded, "Repeated transfer");
        p.loaded = true;
        resident += p.capacity;
        capacity += p.capacity;
    }
    static float straightPriority(const city::Forecast &plan, const city::Page &p, F eye, float gap) {
        constexpr float guard = 144.f;
        if (gap <= guard)
            return gap;
        float score = std::min(gap, p.gap(eye + plan.travel));
        if (plan.cut)
            score = std::min(score, p.gap(*plan.cut));
        return guard + std::max(0.f, score);
    }
    void geometry(const Frame &f, bool first) {
        auto path = tracker.observe(f.eye, f.velocity, legacy ? -1. : f.seconds);
        city::Forecast plan{path.travel, f.cut, legacy ? F(0) : path.early, path.seek};
        bool moved = glm::distance(f.eye, anchor) > 32.f;
        if (!queue.empty()) {
            auto *p = queue.back().second;
            queue.pop_back();
            load(*p);
            ++counts.warmPages;
        }
        if (moved || plan.changed(forecast)) {
            forecast = plan;
            if (moved) {
                active.clear();
                anchor = f.eye;
            }
            queue.clear();
            for (auto &page : pages) {
                float gap = page.gap(anchor);
                if (gap <= city::Forecast::activeGap) {
                    if (!page.loaded) {
                        require(moved, "Active district evicted without camera motion");
                        load(page);
                        counts.urgentPages += !first;
                    }
                    if (moved)
                        active.push_back(unsigned(&page - pages.data()));
                } else if (plan.retain(page, gap, paris)) {
                    if (page.loaded)
                        continue;
                    float rank =
                        legacy ? straightPriority(plan, page, f.eye, gap) : plan.priority(page, f.eye, gap);
                    if (legacy || plan.warm(page, rank))
                        queue.emplace_back(rank, &page);
                } else if (page.loaded) {
                    require(page.gap(f.eye) > 8.f, "Visible district evicted");
                    resident -= page.capacity;
                    page.loaded = false;
                }
            }
            std::sort(queue.begin(), queue.end(), std::greater<>());
        }
        peak = std::max(peak, resident);
    }
    void textures(const Frame &f, bool first) {
        auto write = [&](int binding, int x, int z, int side, uint32_t checksum) {
            int width = binding == 3 && paris ? 8 : 4;
            int id = x / side + width * (z / side);
            require(id >= 0 && id < width * width, "Atlas write out of range");
            atlas.at(binding - 2).at(id) = checksum;
        };
        bool filled = false;
        auto spare = images.stream(
            f.eye,
            [&](int b, int x, int z, int w, int h, const uint8_t *data) {
                require(w == h, "Non-square tile");
                write(b, x, z, w, crc32(0, data, 4 * w * h));
                if (!first) {
                    ++counts.urgentTiles;
                    counts.tilesBytes += 4 * w * h;
                }
                filled = true;
            },
            [&](int b, int layer, int x, int z, int side) {
                require(ready.at(b - 2).at(layer), "Uninitialized reserve layer");
                write(b, x, z, side, reserve[b - 2][layer]);
                filled = true;
            },
            f.velocity, f.cut, legacy ? -1. : f.seconds);
        if (spare) {
            require(!filled, "Prefetch during an atlas change");
            const int b = spare->binding, layer = spare->layer, side = spare->side();
            int limit = b == 2  ? TileMargin<4>::capacity
                        : paris ? TileMargin<8>::capacity
                                : TileMargin<4, 2>::capacity;
            require(layer >= 0 && layer < limit, "Exceeded reserve budget");
            reserve[b - 2][layer] = crc32(0, images.decode(*spare), 4 * side * side);
            ready[b - 2][layer] = true;
            ++counts.warmTiles;
            counts.tilesBytes += 4 * side * side;
        }
    }
};

void compare(bool paris, const char *label, int hz, int ticks, auto frame, bool seek = false) {
    Run before(paris, true), after(paris, false);
    for (int tick = 0; tick <= ticks; ++tick) {
        const Frame f = frame(tick);
        before.geometry(f, !tick);
        after.geometry(f, !tick);
        require(before.active == after.active, "Active geometry differs at a cut");
        before.textures(f, !tick);
        after.textures(f, !tick);
        require(before.atlas == after.atlas, "Visible atlas differs in replay");
    }
    const auto &a = before.counts, &b = after.counts;
    std::cout << (paris ? "Paris" : "Perth") << " " << label << " " << hz << " Hz | geometry direct "
              << a.urgentPages << " -> " << b.urgentPages << ", warm " << a.warmPages << " -> " << b.warmPages
              << " | texture direct " << a.urgentTiles << " -> " << b.urgentTiles << ", warm " << a.warmTiles
              << " -> " << b.warmTiles << " | peak vertex capacity " << before.peak << " -> " << after.peak
              << "\n";
    require(b.urgentPages <= a.urgentPages && b.urgentTiles <= a.urgentTiles, "More synchronous transfers");
    require(after.peak <= before.peak && after.capacity <= before.capacity && b.tilesBytes <= a.tilesBytes,
            "Higher cache pressure");
    if (!seek)
        require(b.warmPages < a.warmPages && b.warmTiles < a.warmTiles, "No saving on the route");
}
// Less than a second between two edges. Thirteen spare frames can finish
// the incoming road and photo columns together, not a second row as well.
static void diagonal() {
    Run before(true, true), after(true, false);
    for (int tick = 0; tick <= 18; ++tick) {
        double t = tick / 60.;
        Frame f{F(121.35 + 30 * t, 20., 109. + 20 * t), F(30., 0., 20.), t};
        before.textures(f, !tick);
        after.textures(f, !tick);
        require(before.atlas == after.atlas, "Corner changed an active tile");
    }
    std::cout << "Paris corner direct " << before.counts.urgentTiles << " -> " << after.counts.urgentTiles
              << "\n";
    require(before.counts.urgentTiles > 0 && after.counts.urgentTiles == 0, "Incomplete first tile strip");
}
} // namespace

int main(int argc, char **argv) {
    prediction();
    diagonal();
    const bool sweep = argc == 2 && std::string_view(argv[1]) == "--sweep";
    for (bool paris : {true, false}) {
        auto path = paris ? CityRoute::Paris : CityRoute::Quay;
        const double times[]{0., 17.2, 19.9, 20., 21.9, 22., 25.95, 26., 29.9, 0., 4., .25, 22., .25};
        compare(
            paris, "seek", 0, int(std::size(times)) - 1, [&](int tick) { return demo(path, times[tick]); },
            true);
        for (int hz : {60, 30, 15}) {
            if (!sweep && hz != 30)
                continue;
            compare(paris, "tour", hz, 60 * hz, [&](int tick) { return demo(path, double(tick) / hz); });
            if (paris && sweep)
                compare(true, "Rivoli", hz, 30 * hz,
                        [&](int tick) { return demo(CityRoute::Rivoli, double(tick) / hz); });
            for (auto test : {Path::Orbit, Path::Eight, Path::Slalom}) {
                if (!sweep && test != Path::Slalom)
                    continue;
                compare(paris,
                        test == Path::Orbit   ? "orbit"
                        : test == Path::Eight ? "eight"
                                              : "slalom",
                        hz, 28 * hz, [&](int tick) { return banking(paris, test, double(tick) / hz); });
            }
        }
    }
}
