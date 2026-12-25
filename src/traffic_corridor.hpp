#pragma once
#include "traffic_rules.hpp"
#include <cstdlib>
#include <cstring>
#include <span>
#include <string_view>

namespace ik::traffic {
enum class Flow { Local, Calm, Peak };
inline Flow requestedFlow() {
    // Select once, before the simulation and render workers share a city.
    // Time of day can change during flight and must never respawn a queue.
    const char *value = std::getenv("IKAROS_TRAFFIC");
    if (value && std::string_view(value) == "local")
        return Flow::Local;
    return value && std::string_view(value) == "calm" ? Flow::Calm : Flow::Peak;
}

// A corridor replaces just one IKT circuit. The loader commits its two
// crossings together with the long-range car clocks or none of them.
class Corridor {
    struct Strip {
        std::array<uint32_t, 4> refs;
        std::array<float, 21> terrain;
    };
    struct Reader {
        std::span<const unsigned char> bytes;
        template <class T> bool take(T *out, size_t count = 1) {
            if (count > bytes.size() / sizeof(T))
                return false;
            std::memcpy(out, bytes.data(), sizeof(T) * count);
            bytes = bytes.subspan(sizeof(T) * count);
            return true;
        }
    };
    std::array<Strip, 2> strips{};
    std::array<std::array<int16_t, 201>, 2> grades{};
    std::vector<uint32_t> samples;
    std::shared_ptr<const Signal> lights;
    unsigned points = 0, ticks = 0, lines = 0;
    bool left = false;
    Flow mode = Flow::Local;

    bool readPlan(Reader &in, Flow kind, Flow wanted) {
        uint32_t n = 0, cars = 0;
        if (!in.take(&n) || !in.take(&cars) || n < 300 || n > 1800 || !cars || cars > 48)
            return false;
        const unsigned lap = n * (1 + unsigned(left));
        auto plan = std::make_shared<Signal>();
        plan->states.resize(n);
        std::vector<uint32_t> data(lap * cars);
        if (!in.take(plan->states.data(), n) || !in.take(data.data(), data.size()))
            return false;
        for (unsigned shift : {0u, 2u, 4u, 6u}) {
            unsigned mask = 0;
            for (unsigned s : plan->states)
                mask |= 1u << ((s >> shift) & 3u);
            if (mask != ((left || !(shift & 2)) ? 7u : 1u))
                return false;
        }
        // Each stored track makes one complete lap, including the last
        // sample to the first. Reject a jump, reversal or a frozen record.
        const unsigned limit = points * 65536;
        for (unsigned j = 0; j < data.size(); j += lap) {
            unsigned prev = data[j + lap - 1];
            uint64_t distance = 0;
            for (unsigned k = 0; k < lap; ++k) {
                unsigned next = data[j + k];
                if (next >= limit)
                    return false;
                unsigned delta = next >= prev ? next - prev : limit - prev + next;
                if (delta > 65536)
                    return false;
                distance += delta;
                prev = next;
                if (k && next < data[j + k - 1])
                    data[j + k] += limit;
            }
            if (distance != limit)
                return false;
        }
        if (kind == wanted) {
            ticks = lap;
            lines = cars;
            samples = std::move(data);
            lights = std::move(plan);
            mode = kind;
        }
        return true;
    }

    bool walking(Site &site, std::shared_ptr<Footway> path, unsigned index) const {
        const double width = glm::length((site.end - site.start) * F(1, 0, 1));
        if (width < 5. || width > 12.)
            return false;
        site.duration = std::max(5.5, width / 1.74 + .5);
        // Only a *joint* red authorises walking. Let the last admitted
        // vehicle clear the strip before the pedestrian leaves the kerb.
        const int n = int(lights->states.size());
        auto open = [&](int i) { return (lights->states[i % n] & (15u << (4 * index))) == 0; };
        for (int i = 0; i < n; ++i) {
            if (!open(i) || open(i + n - 1))
                continue;
            int j = i;
            while (j - i < n && open(j))
                ++j;
            double first = .1 * i + 3., last = .1 * j - site.duration - 1.;
            if (last < first)
                continue;
            unsigned count = 1 + unsigned((last - first) / (site.duration + 5.));
            // Different pavement arrivals on each side of the block.
            for (unsigned k = 0; k < count; ++k) {
                double offset = (last - first - (count - 1) * (site.duration + 5.)) *
                                (k + .12 + .72 * unit(site.id * 109u + unsigned(i) + 31u * k)) / count;
                path->departures.push_back(wrap(first + k * (site.duration + 5.) + offset, lights->period()));
            }
        }
        auto &events = path->departures;
        if (events.empty())
            return false;
        std::sort(events.begin(), events.end());
        for (size_t i = 0; i < events.size(); ++i) {
            double next = i + 1 < events.size() ? events[i + 1] : events.front() + lights->period();
            double hold = next - events[i] - site.duration;
            if (hold < 4.8)
                return false;
            int goal = paris_walk::preference(paris_walk::tripKey(937219u + 331u * site.id, int64_t(i)));
            double length = std::min(2., (hold - 2.) * .34) * (.52 + .16 * goal);
            path->errands.push_back({path->distance, length, goal});
            path->distance += width + 2. * length;
        }
        site.crossingStart = events.front();
        site.path = std::move(path);
        return true;
    }

  public:
    unsigned route = ~0u, original = ~0u;
    bool active() const { return bool(lights); }
    bool peak() const { return mode == Flow::Peak; }
    // Keep every recorded line for source validation. On the pedestrian
    // access at Les Halles only the first delivery run is in service.
    bool deliveryOnly = false;
    unsigned recordedDrivers() const { return lines * (1 + unsigned(left)); }
    unsigned drivers() const { return deliveryOnly ? 1u : recordedDrivers(); }
    double duration() const { return .1 * ticks; }
    double period() const { return lights ? lights->period() : 0.; }

    bool load(const sumo::Cache &profiles, const std::filesystem::path &control, bool perth, Flow flow) {
        if (flow == Flow::Local || std::endian::native != std::endian::little)
            return false;
        std::ifstream in(control.parent_path() / "corridor.ikc", std::ios::binary);
        std::array<uint32_t, 5> header{};
        if (!in.read(reinterpret_cast<char *>(header.data()), sizeof header) || header[0] != 0x31434b49 ||
            header[3] < 256 || header[3] > 1024 * 1024)
            return false;
        std::vector<unsigned char> data(header[3]);
        if (!in.read(reinterpret_cast<char *>(data.data()), header[3]) || in.peek() != EOF || in.bad() ||
            crc32(0, data.data(), header[3]) != header[4] || !profiles.covers(header[1], header[2]))
            return false;
        Reader input{data};
        if (!input.take(&route) || !input.take(&original) || !input.take(&points) || points < 64 ||
            points > 4096)
            return false;
        left = perth;
        for (auto &strip : strips) {
            if (!input.take(strip.refs.data(), 4) || !input.take(strip.terrain.data(), 21))
                return false;
            for (float q : strip.terrain)
                if (!std::isfinite(q))
                    return false;
            for (unsigned j = 0; j < 4; ++j)
                if ((j < 2 || left) ? strip.refs[j] >= points : strip.refs[j] != ~0u)
                    return false;
        }
        if (!left) {
            for (auto &lane : grades) {
                if (!input.take(lane.data(), lane.size()))
                    return false;
                for (size_t i = 0; i < lane.size(); ++i)
                    if (lane[i] < 7500 || lane[i] > 10500 || (i && abs(lane[i] - lane[i - 1]) > 120))
                        return false;
            }
        }
        return readPlan(input, Flow::Calm, flow) && readPlan(input, Flow::Peak, flow) && input.bytes.empty();
    }
    bool crossing(Site &s, unsigned index, const auto &road) const {
        if (road.size() != points)
            return false;
        const auto &[refs, h] = strips[index];
        s.rule = Rule::Pelican;
        auto lane = [&](Approach &a, unsigned side) {
            a.route = route;
            a.stop = refs[side * 2];
            a.conflict = refs[side * 2 + 1];
            a.signal = lights;
            a.shift = 4 * index + side * 2;
            const auto &p = road[a.stop];
            a.center = p.p;
            a.forward = p.axis * F(1, 0, 1);
            a.grade = p.axis.y;
            // A valid index can still refer to the opposite end of the
            // block. Require the reserved strip to lie ahead of this stop.
            F delta = road[a.conflict].p - a.center;
            float forward = glm::dot(delta, a.forward);
            if (forward < 5.f || forward > 11.f || glm::length(delta - forward * a.forward) > 1.f)
                return false;
            a.post = p.p + 2.85f * p.axis + (left ? -2.35f : 2.35f) * glm::cross(a.forward, F(0, 1, 0));
            a.post.y = h[side];
            return abs(a.center.y - .8f - a.post.y) < .46f;
        };
        s.b.route = ~0u;
        if (!lane(s.a, 0) || (left && !lane(s.b, 1)))
            return false;
        std::copy_n(h.begin() + 6, 13, s.floor.begin());
        s.start = F(h[2], s.floor.front(), h[3]);
        s.end = F(h[4], s.floor.back(), h[5]);
        for (unsigned i = 1; i < 13; ++i)
            if (abs(s.floor[i] - s.floor[i - 1]) > .20f)
                return false;
        F centre = (s.start + s.end) * .5f;
        if (glm::distance(centre, road[s.a.conflict].p) > 4.f ||
            (left && glm::distance(centre, road[s.b.conflict].p) > 4.f))
            return false;
        auto path = std::make_shared<Footway>();
        path->height = {h[19], h[20]};
        if (abs(h[19] - s.start.y) > .4f || abs(h[20] - s.end.y) > .4f)
            return false;
        if (!walking(s, path, index))
            return false;
        path->forward = glm::normalize(glm::cross(F(0, 1, 0), s.end - s.start));
        return true;
    }

    struct Clock {
        double station, lap, rate;
        float brake;
    };
    Clock driver(unsigned id, double seconds) const {
        // The entire second platoon in Perth is exactly one light period
        // ahead. Keep its driver identity even while crossing that boundary.
        double time = std::max(0., seconds) * 10. + double(id / lines) * lights->states.size();
        double lap = std::floor(time / ticks);
        double local = time - ticks * lap;
        int k = int(local);
        double f = local - k, g = 1. - f;
        const auto *track = samples.data() + (id % lines) * ticks;
        auto at = [&](int i) {
            if (i < 0)
                return double(track[i + int(ticks)]) / 65536. - points;
            if (i >= int(ticks))
                return double(track[i - int(ticks)]) / 65536. + points;
            return double(track[i]) / 65536.;
        };
        // A uniform cubic B-spline of the unwrapped samples. Its derivative
        // is a convex combination of three non-negative FCD advances.
        double x = at(k), a = x - at(k - 1), b = at(k + 1) - x, c = at(k + 2) - at(k + 1);
        double u = x + f * b + ((b - a) * g * g * g + (c - b) * f * f * f) / 6.;
        double rate = 2.5 * (b + .5 * ((a - b) * g * g + (c - b) * f * f));
        float slowing = float(sm(.008, .066, std::lerp(a - b, b - c, f)));
        float brake = std::max(slowing, float(1. - sm(.045, .31, rate)));
        double turns = std::floor(u / points);
        return {.25 * (u - turns * points), lap + turns, rate, brake};
    }

    // The northbound and southbound crossings on Sébastopol share a
    // protected cycleway. Slow to a quarter of cruise in each turning arc.
    bool hasBike() const { return active() && !left; }
    static constexpr unsigned rider = 435;
    static constexpr double straight = 98., radius = .8, arc = pi * radius, ramp = 12., half = straight + arc;
    double bikeDistance(double seconds) const {
        const double turn = straight + .75 * ramp, duration = turn + 4. * arc;
        double time = (seconds - (peak() ? 58. : 43.)) * 2. * duration / period() + 17.6 + .375 * ramp;
        double lap = std::floor(time / duration);
        double t = time - lap * duration;
        auto ease = [](double t) { return t * (.25 + .375 * t / ramp); };
        double d = t < ramp          ? ease(t)
                   : t < turn - ramp ? t - .375 * ramp
                   : t < turn        ? straight - ease(turn - t)
                                     : straight + .25 * (t - turn);
        return lap * half + d;
    }
    F bikePoint(double distance) const {
        F origin(4315.38f, 0, -264.54f), north = glm::normalize(F(23.10f, 0, -59.18f));
        double t = wrap(distance, 2. * half);
        float sign = t < half ? 1.f : -1.f;
        if (t >= half)
            t -= half;
        float angle = float(std::max(0., t - straight) / radius);
        float z = 33.f + sign * float(std::min(t, straight) - 49. + radius * sinf(angle));
        float x = sign * cosf(angle);
        float sample = (z + 17.f) * 2.f;
        int k = std::clamp(int(sample), 0, 199);
        auto h = [&](const auto &row) { return std::lerp(float(row[k]), float(row[k + 1]), sample - k); };
        float y = .001f * std::lerp(h(grades[0]), h(grades[1]), .5f + .5f * x);
        return origin + z * north + (.3f + .8f * x) * glm::cross(north, F(0, 1, 0)) + F(0, y, 0);
    }
    void bicycle(F eye, double seconds, float range, auto visit) const {
        if (!hasBike() || abs(eye.x - 4327.f) > range + 21.f || abs(eye.z + 295.f) > range + 50.f)
            return;
        double distance = bikeDistance(seconds);
        F p = bikePoint(distance), delta = p - eye;
        float d2 = glm::dot(delta, delta);
        if (d2 > range * range)
            return;
        F front = bikePoint(distance + .53), rear = bikePoint(distance - .53);
        F axis = glm::normalize((front - rear) * F(1, 0, 1));
        p.y = .5f * (front.y + rear.y);
        F grade = axis * ((front.y - rear.y) / 1.06f);
        double speed = (bikeDistance(seconds + step) - distance) / step;
        visit(p, axis, grade, distance, rider, d2, speed);
    }
};
} // namespace ik::traffic
