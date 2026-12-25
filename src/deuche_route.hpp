#pragma once
#include "champs_lanes.hpp"
#include <zlib.h>

namespace ik::deuche {
// A single car shares the street clock. The spatial spline is sampled every
// half metre. A second spline retimes it at lights and merges. No running
// driver state, integration drift, or search for the nearest street in flight.
struct Motion {
    F position, axis;
    V velocity;
    double distance, speed;
    float brake;
};

class Tour {
    std::vector<F> path;
    std::vector<uint16_t> schedule;
    double start = 64.;
    struct Sample {
        V p, slope;
    };
    Sample sample(double distance) const {
        const double index = distance * 2.;
        const int base = int(std::floor(index)), n = int(path.size());
        const double f = index - base;
        auto at = [&](int i) { return V(path[(base + i + n) % n]); };
        V a = at(0), b = at(1), chord = b - a;
        V left = .5 * (chord - (a - at(-1))), right = .5 * (at(2) - b - chord);
        V bend = glm::mix(left, right, f);
        return {a + f * (chord - (1. - f) * bend),
                2. * (chord + (2. * f - 1.) * bend - f * (1. - f) * (right - left))};
    }
    static void require(bool valid) {
        if (!valid)
            throw std::runtime_error("Paris • circuit de la 2 CV invalide");
    }

  public:
    static constexpr unsigned livery = 17;
    static constexpr uint32_t magic = 0x31564b49; // IKV1
    bool active() const { return !path.empty(); }
    double length() const { return .5 * path.size(); }
    double duration() const { return active() ? .5 * (schedule.size() - 1) : 0.; }

    Tour() = default;
    explicit Tour(const std::filesystem::path &file, uint64_t session = 0) {
        std::ifstream in(file, std::ios::binary);
        std::array<uint32_t, 4> h{};
        require(bool(in.read(reinterpret_cast<char *>(h.data()), sizeof(h))));
        require(h[0] == magic && h[1] >= 128 && h[1] <= 50000 && h[2] >= 256 && h[2] <= 20000 &&
                !(h[2] % 256));
        // The entire crossing pattern, including the direction of walkers
        // at unsignalled zebras, repeats after eight 16 s signal cycles.
        // A session selects one phase before any worker starts.
        start += 128. * (session % (h[2] / 256));
        static_assert(sizeof(F) == 12);
        path.resize(h[1]);
        schedule.resize(h[2] + 1);
        uint32_t crc = 0;
        auto read = [&](auto &data) {
            unsigned size = unsigned(data.size() * sizeof(data[0]));
            require(bool(in.read(reinterpret_cast<char *>(data.data()), size)));
            crc = uint32_t(crc32(crc, reinterpret_cast<const Bytef *>(data.data()), size));
        };
        read(path);
        read(schedule);
        require(crc == h[3] && in.peek() == std::char_traits<char>::eof());
        require(schedule.front() == 0 && schedule.back() == path.size());
        int previous = int(schedule.back()) - schedule[schedule.size() - 2];
        for (unsigned j = 1; j < schedule.size(); ++j) {
            int step = int(schedule[j]) - schedule[j - 1];
            require(step >= 0 && step <= 10 && std::abs(previous - step) <= 1);
            previous = step;
        }
        champs::alignLanes(path, [](F &p) -> F & { return p; });
        for (unsigned j = 0; j < path.size(); ++j) {
            auto &p = path[j];
            auto &q = path[(j + 1) % path.size()];
            F d = q - p;
            float spacing = glm::length(F2(d.x, d.z));
            require(glm::all(glm::lessThan(glm::abs(p), F(8192))) && spacing > .46f && spacing < .54f &&
                    std::abs(d.y) < .12f && glm::dot(d, p - path[(j + path.size() - 1) % path.size()]) > 0.f);
        }
    }

    double wrap(double distance) const {
        require(active() && std::isfinite(distance));
        return distance - length() * std::floor(distance / length());
    }
    F heading(double distance) const {
        double s = wrap(distance);
        V tangent = sample(s).slope;
        return F(tangent / glm::length(glm::dvec2(tangent.x, tangent.z)));
    }
    Motion pose(double seconds) const {
        require(active() && std::isfinite(seconds));
        double elapsed = seconds + start;
        const double laps = std::floor(elapsed / duration());
        double local = elapsed - laps * duration();
        int i = int(std::floor(2. * local + .5)), n = int(schedule.size()) - 1;
        double t = local - .5 * i;
        // A centred half-second moving average of the velocity gives exact
        // stops, a continuous derivative and at most 2 m/s² of acceleration.
        int v0 = i ? int(schedule[i]) - schedule[i - 1] : int(schedule[n]) - schedule[n - 1];
        int v1 = i < n ? int(schedule[i + 1]) - schedule[i] : int(schedule[1]);
        double speed = v0 + (v1 - v0) * 2. * (t + .25);
        double distance = .5 * schedule[i] + t * v0 + (v1 - v0) * sq(t + .25);
        auto middle = sample(distance), front = sample(distance + 1.2), rear = sample(distance - 1.2);
        V axis = front.p - rear.p;
        axis /= glm::length(glm::dvec2(axis.x, axis.z));
        // The base lanes use a 0.80 m pivot. The 2 CV hub is 0.47 m
        // below it and the rolling radius is 0.317 m.
        middle.p.y = .5 * (front.p.y + rear.p.y) - .013;
        middle.slope.y = .5 * (front.slope.y + rear.slope.y);
        float brake = v1 < v0 ? 1.f : float(1. - sm(.03, 1., speed));
        return {F(middle.p), F(axis), speed * middle.slope, distance + laps * length(), speed, brake};
    }
};
} // namespace ik::deuche
