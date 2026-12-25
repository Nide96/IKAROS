// Fit a closed, deterministic tour to IKAROS's periodic traffic.
// The output is a clock over a cleared path, never a new offline road network.
#include "paris_traffic.hpp"
#include <iostream>
#include <sstream>
#include <array>
#include <fstream>
#include <vector>

using namespace ik;
namespace {
constexpr int phases = 128, slices = 8, cycle = phases * slices, top = 8, startSpeed = 6;
constexpr float infinity = 1e14f, forbidden = 100000.f;
// Indices on the 0.5 m IGN polyline, leaving one car's length in front of
// the 2 CV at the stop line. Keep the tyres stationary for at least 2 s.
constexpr std::array stops = {1000, 3619, 10950, 15244};
constexpr int hold = 4;
struct Node {
    F p, t;
    float speed;
};
struct Road {
    static constexpr int side = 1024;
    std::vector<std::vector<int>> grid{side * side};
    std::vector<Node> path;
    int n = 0;
    int cell(F p) const { return int((p.x + 2048.f) / 8.f) + side * int((p.z + 4096.f) / 8.f); }
    const Node &at(int i) const { return path[(i + n) % n]; }
    explicit Road(const std::string &file) {
        std::ifstream in(file);
        for (std::string line; std::getline(in, line);) {
            F p;
            char c, d;
            std::istringstream row(line);
            if (!(row >> p.x >> c >> p.y >> d >> p.z) || c != ',' || d != ',' || !(row >> std::ws).eof() ||
                !glm::all(glm::lessThan(glm::abs(p), F(8192))))
                throw std::runtime_error("Invalid XYZ input");
            path.push_back({p, {}, 0});
        }
        n = int(path.size());
        if (!in.eof() || n != 18050)
            throw std::runtime_error("Expected the 18050 samples from tools/paris_deuche.py");
        for (int i = 0; i < n; ++i) {
            auto &w = path[i];
            F d = (at(i + 2).p - at(i - 2).p) * F(1, 0, 1);
            w.t = glm::normalize(d);
            if (std::abs(glm::length(w.p - at(i - 1).p) - .5f) > .04f)
                throw std::runtime_error("Spacing at " + std::to_string(i));
            grid.at(cell(w.p)).push_back(i);
        }
        for (int i = 0; i < n; ++i) {
            float curve = glm::distance(at(i + 3).t, at(i - 3).t) / 3.f;
            path[i].speed = std::min(7.25f, std::sqrt(2.15f / std::max(.0001f, curve)));
        }
    }
    void nearby(F p, auto accept) const {
        int origin = cell(p);
        for (int i = -1; i <= 1; ++i)
            for (int j = -1; j <= 1; ++j) {
                int k = origin + side * i + j;
                if (k < 0 || k >= int(grid.size()))
                    continue;
                for (int index : grid[k]) {
                    F d = path[index].p - p;
                    if (glm::dot(d, d) < 59.f && std::abs(d.y) < 1.9f)
                        accept(index, d);
                }
            }
    }
};
float gap(F d, F x, F y, float length = 2.24f, float width = .99f) {
    float c = std::abs(glm::dot(x, y)), s = std::abs(x.x * y.z - x.z * y.x);
    auto sep = [&](F axis, float l, float w, float lOther, float wOther) {
        return std::max(std::abs(glm::dot(d, axis)) - l - lOther * c - wOther * s,
                        std::abs(d.x * axis.z - d.z * axis.x) - w - wOther * c - lOther * s);
    };
    return std::max(sep(x, 1.92f, .75f, length, width), sep(y, length, width, 1.92f, .75f));
}
using Cycle = std::array<float, cycle>;
struct Reservations {
    const Road &r;
    std::vector<Cycle> costs;
    explicit Reservations(const Road &road) : r(road), costs(r.n) {}
    void mark(int i, int t, float width) {
        float c = width < .35f   ? forbidden + std::max(0.f, -width) * 10000.f
                  : width < .57f ? 300.f * (.57f - width)
                  : width < .80f ? 3.7f * (.80f - width)
                                 : 0.f;
        costs[i][t] = std::max(costs[i][t], c);
    }
    void traffic(const ParisTraffic &net) {
        std::vector<float> parked(r.n, 100.f);
        for (int t = 0; t < cycle; t++) {
            double clock = t / (2. * slices);
            net.visit(F(2048, 0, 0), clock, 9000, [&](const ParisTraffic::Pose &p, float) {
                if (p.deuche || (p.parked && t))
                    return;
                F a = p.axis * F(1, 0, 1);
                r.nearby(p.position, [&](int i, F d) {
                    float margin = gap(d, r.path[i].t, a);
                    if (p.parked)
                        parked[i] = std::min(parked[i], margin);
                    else
                        mark(i, t, margin);
                });
            });
            for (auto &site : net.junctions()) {
                if (site.pedestrian()) {
                    // Unsignalled crossings alternate direction on the next
                    // 64-second cycle. Keep both walking directions free.
                    for (double now : {clock, clock + 64.})
                        site.walker(now, [&](const paris_walk::Place &w, double, unsigned, bool) {
                            r.nearby(w.point + .8f * F(up), [&](int i, F d) {
                                mark(i, t, gap(d, r.path[i].t, r.path[i].t, .42f, .42f));
                            });
                        });
                }
                if (site.lights())
                    site.signs([&](const traffic::Approach &a) {
                        const auto state = a.aspect(clock, site.pedestrian());
                        if (state == traffic::Aspect::Green)
                            return;
                        r.nearby(a.center, [&](int i, F d) {
                            float forward = glm::dot(a.forward, d);
                            if (forward > .25f && forward < 2.1f &&
                                std::abs(d.x * a.forward.z - d.z * a.forward.x) < 1.96f &&
                                glm::dot(r.path[i].t, a.forward) > .80f)
                                costs[i][t] =
                                    std::max(costs[i][t], state == traffic::Aspect::Red ? forbidden : 2.f);
                        });
                    });
            }
        }
        int blocked = 0;
        for (int i = 0; i < r.n; ++i) {
            if (parked[i] < .8f)
                for (int t = 0; t < cycle; ++t)
                    mark(i, t, parked[i]);
            if (*std::min_element(costs[i].begin(), costs[i].end()) >= forbidden) {
                if (++blocked <= 8)
                    std::cerr << "Blocked at " << i << " parked " << parked[i] << "\n";
            }
        }
        std::cerr << blocked << " blocked, nearest parked " << *std::min_element(parked.begin(), parked.end())
                  << std::endl;
    }
    float fee(int i, int t, int step) const {
        float c = 0;
        for (int j = 0; j < slices; ++j) {
            int a = i - step + step * j / slices;
            int k = t * slices + j;
            float b = costs[a][k];
            if ((step * j) % slices)
                b = std::max(b, costs[a + 1][k]);
            c += b;
        }
        return c;
    }
};
struct Choice {
    float cost = infinity;
    int speed = -1;
    void relax(float c, int v) {
        if (c < cost) {
            cost = c;
            speed = v;
        }
    }
};
// One half-metre per half-second is one m/s. Clocks repeat after 64 s.
// Each state stores only its predecessor speed. All costs are nonnegative,
// so no stationary wait longer than a full traffic cycle can improve a path.
struct Planner {
    const Reservations &reserved;
    const Road &r;
    using Last = std::array<float, top + 1>;
    using History = std::array<int8_t, top + 1>;
    std::array<std::array<Last, phases>, top + 1> score;
    std::vector<std::array<History, phases>> prior;
    explicit Planner(const Reservations &input) : reserved(input), r(input.r), prior(r.n + 1) {}
    std::vector<int> solve() {
        for (auto &ring : score)
            for (auto &x : ring)
                x.fill(infinity);
        score[0][0][startSpeed] = 0;
        for (int i = 1; i <= r.n; ++i) {
            auto &row = score[i % (top + 1)];
            for (auto &x : row)
                x.fill(infinity);
            for (int step = 1; step <= std::min(i, top); step++) {
                const auto &prev = score[(i - step) % (top + 1)];
                bool skips = false, leaving = false;
                for (int stop : stops) {
                    skips |= i - step < stop && stop < i;
                    leaving |= i - step == stop;
                }
                if (skips || (leaving && step > 1))
                    continue;
                float target = r.at(i - step / 2).speed;
                float dv = step - target;
                float cost = 1.1f + .119f * dv * dv + 7.f * std::pow(std::max(0.f, dv - .6f), 2.f);
                for (int t = 0; t < phases; t++) {
                    const int to = (t + 1) % phases;
                    Choice best;
                    for (int v = std::max(0, step - 1); v <= std::min(top, step + 1); v++) {
                        if (leaving && v)
                            continue;
                        int k = leaving ? (t + phases - hold) % phases : t;
                        float wait = 0.f;
                        if (leaving)
                            for (int w = 0; w < hold; ++w)
                                wait += reserved.fee(i - step, (k + w) % phases, 0);
                        best.relax(wait + prev[k][v] + (v == step ? 0.f : .95f), v);
                    }
                    if (best.speed < 0)
                        continue;
                    row[to][step] = best.cost + cost + reserved.fee(i, t, step);
                    prior[i][to][step] = int8_t(best.speed);
                }
            }
            if (i == r.n)
                break;
            for (int j = 0; j < 2 * phases; j++) {
                int t = j % phases, to = (t + 1) % phases;
                int v = row[t][1] < row[t][0] ? 1 : 0;
                float cost = row[t][v] + 1.35f + (v ? 1.5f : 0.f) + reserved.fee(i, t, 0);
                if (cost < row[to][0]) {
                    row[to][0] = cost;
                    prior[i][to][0] = int8_t(v);
                }
            }
        }
        std::vector<int> clock;
        int i = r.n, t = 0, v = startSpeed, conflicts = 0;
        if (score[i % (top + 1)][t][v] >= infinity)
            throw std::runtime_error("No closed timetable");
        std::cerr << "Objective " << score[i % (top + 1)][t][v] << "\n";
        while (i > 0) {
            if (clock.size() > 20000 || v < 0 || v > top || v > i)
                throw std::runtime_error("Unreachable");
            int j = prior[i][t][v];
            t = (t + phases - 1) % phases;
            clock.push_back(i);
            if (reserved.fee(i, t, v) >= forbidden) {
                if (conflicts++ < 24)
                    std::cerr << "Cost at path " << i << " speed " << v << " t " << t * .5 << " xz "
                              << r.at(i).p.x << " " << r.at(i).p.z << "\n";
            }
            i -= v;
            if (v)
                for (int stop : stops)
                    if (i == stop)
                        for (int w = 0; w < hold; w++) {
                            t = (t + phases - 1) % phases;
                            clock.push_back(i);
                        }
            v = j;
        }
        std::cerr << "Schedule " << clock.size() * .5 << " s, conflicts " << conflicts << "\n";
        if (conflicts || t || v != startSpeed)
            throw std::runtime_error("Conflicting or incomplete timetable");
        clock.push_back(0);
        std::reverse(clock.begin(), clock.end());
        return clock;
    }
};

// Generate only a candidate, never install it over the live route. The
// runtime's reader checks format, CRC, smoothness and cycle alignment.
void writeTour(const Road &road, const std::vector<int> &clock, const std::filesystem::path &file) {
    if (std::filesystem::exists(file))
        throw std::runtime_error("Choose a new file for the candidate");
    std::vector<F> positions;
    for (const auto &node : road.path)
        positions.push_back(node.p);
    std::vector<uint16_t> times(clock.begin(), clock.end());
    uint32_t crc = 0;
    auto digest = [&](const auto &data) {
        crc = uint32_t(crc32(crc, reinterpret_cast<const Bytef *>(data.data()),
                             unsigned(data.size() * sizeof(data[0]))));
    };
    digest(positions);
    digest(times);
    std::array<uint32_t, 4> h = {deuche::Tour::magic, uint32_t(road.n), uint32_t(clock.size() - 1), crc};
    std::ofstream out;
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out.open(file, std::ios::binary);
    auto write = [&](const auto &data) {
        out.write(reinterpret_cast<const char *>(data.data()), data.size() * sizeof(data[0]));
    };
    write(h);
    write(positions);
    write(times);
    out.close();
    deuche::Tour candidate(file);
    std::cout << file << " • " << candidate.duration() << " s, " << candidate.length() << " m\n";
}
} // namespace
int main(int argc, char **argv) try {
    if (argc != 3) {
        std::cerr << "Usage: ikaros_deuche route.csv candidate.ikv\n";
        return 2;
    }
    Road r(argv[1]);
    Reservations res(r);
    ParisTraffic net("assets/paris/traffic.ikt", false, "assets/paris/junctions.ikj");
    res.traffic(net);
    writeTour(r, Planner(res).solve(), argv[2]);
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
