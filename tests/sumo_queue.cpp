// Check the shipped FCD profiles at random-access times including the
// stops, endpoints, recovery, and second car. No SUMO or GPU at runtime.
#include "paris_traffic.hpp"
#include <chrono>
#include <iostream>

using namespace ik;
using namespace ik::traffic;
namespace fs = std::filesystem;
static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void samples(bool paris, unsigned expected) {
    const fs::path city = paris ? "assets/paris" : "assets/perth";
    const auto &net = roadTraffic(paris);
    sumo::Cache cache;
    check(net.sumoApproaches() == expected &&
              cache.load(city / "queues.ikq", city / "traffic.ikt", city / "junctions.ikj") &&
              cache.size() == expected,
          "Incorrect SUMO coverage");
    unsigned count = 0, following = 0;
    for (auto &site : net.junctions()) {
        if (site.rule == Rule::GiveWay)
            continue;
        auto inspect = [&](const Approach &lane) {
            double wait = wrap(lane.release - lane.arrival, interval);
            auto pair = cache.get(lane.route, lane.stop, site.id, wait);
            check(pair && !cache.get(lane.route, lane.stop, site.id + 1, wait) &&
                      !cache.get(lane.route, lane.stop, site.id, wait + .02),
                  "Wrong signal calibration");
            Driver d{0., wait, lane.gap, 16., false, -1, pair};
            auto at = d.motion(wait - .01, 0.);
            check(at.rate == 0. && std::abs(at.delay - wait + .01) < 1.e-9, "Stopped beyond line");
            ++count;
            bool slowed = false;
            for (double arrival : {0., interval}) {
                for (int i = -112; i < 432; ++i) {
                    const double u = (i + .271) / 16.;
                    const auto motion = d.motion(u, arrival);
                    check(motion.delay >= 0. && motion.delay < interval && motion.rate >= 0. &&
                              motion.rate < 2. && motion.brake >= 0. && motion.brake <= 1.f,
                          "Unbounded velocity or delay");
                    const double h = .00001;
                    const double rate =
                        1. - (d.motion(u + h, arrival).delay - d.motion(u - h, arrival).delay) / (2. * h);
                    check(std::abs(motion.rate - rate) < 1.e-5,
                          "Contact velocity disagrees with displacement");
                    if (arrival > 0. && motion.following && motion.rate < .95)
                        slowed = true;
                }
                check(d.motion(27., arrival).delay == 0., "Vehicle did not rejoin the circuit");
            }
            following += slowed;
        };
        inspect(site.a);
        if (site.paired())
            inspect(site.b);
    }
    check(count == expected && following > expected / 2, "Unresponsive second driver");
    std::cout << (paris ? "Paris " : "Perth ") << count << " profiles, " << following
              << " reacting followers\n";
}

static void fallback() {
    // Use real traffic and signals but isolate the optional cache from the
    // installation. One bad record must not leave a half-calibrated system.
    const fs::path city = "assets/paris";
    const auto tmp =
        fs::temp_directory_path() /
        ("ikaros-ikq-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    check(fs::create_directory(tmp), "Test directory unavailable");
    struct Cleanup {
        fs::path path;
        ~Cleanup() {
            std::error_code ec;
            fs::remove(path / "junctions.ikj", ec);
            fs::remove(path / "queues.ikq", ec);
            fs::remove(path / "corridor.ikc", ec);
            fs::remove(path, ec);
        }
    } cleanup{tmp};
    auto verify = [&](size_t expected) {
        const ParisTraffic net(city / "traffic.ikt", false, tmp / "junctions.ikj");
        check(!net.linked().active() && net.sumoApproaches() == expected &&
                  net.junctions().size() == parisTraffic().junctions().size(),
              "Incomplete SUMO fallback");
    };
    fs::copy_file(city / "junctions.ikj", tmp / "junctions.ikj");
    verify(0);
    fs::copy_file(city / "queues.ikq", tmp / "queues.ikq");
    verify(413);
    // Both sides, the cycleway and the two traffic modes must fall back
    // together, even when only the last trajectory has been corrupted.
    std::ifstream corridor(city / "corridor.ikc", std::ios::binary);
    std::vector<unsigned char> data(std::istreambuf_iterator<char>(corridor), {});
    check(data.size() > 1200, "Missing connected sample");
    auto replace = [&](auto &bytes) {
        std::ofstream(tmp / "corridor.ikc", std::ios::binary)
            .write(reinterpret_cast<char *>(bytes.data()), std::streamsize(bytes.size()));
    };
    replace(data);
    for (auto flow : {Flow::Peak, Flow::Calm}) {
        ParisTraffic connected(city / "traffic.ikt", false, tmp / "junctions.ikj", {}, 0, flow);
        check(connected.linked().active() && connected.linked().hasBike(), "Optional timetable not loaded");
    }
    for (size_t index : std::array<size_t, 7>{0, 4, 8, 12, 32, 1039, data.size() - 1}) {
        auto bytes = data;
        bytes[index] ^= 0x80;
        if (index == 32 || index == 1039) {
            uint32_t crc = uint32_t(crc32(0, bytes.data() + 20, unsigned(bytes.size() - 20)));
            std::memcpy(bytes.data() + 16, &crc, sizeof(crc));
        }
        replace(bytes);
        verify(413);
    }
    replace(data);
    std::ifstream in(city / "queues.ikq", std::ios::binary);
    std::vector<unsigned char> original(std::istreambuf_iterator<char>(in), {});
    check(original.size() > 30, "Missing sample");
    for (int index : {0, 4, 8, 12, 16, 24, 28}) {
        auto bytes = original;
        bytes[index] ^= 1;
        if (index >= 20) {
            uint32_t crc = uint32_t(crc32(0, bytes.data() + 20, unsigned(bytes.size() - 20)));
            std::memcpy(bytes.data() + 16, &crc, sizeof(crc));
        }
        std::ofstream(tmp / "queues.ikq", std::ios::binary)
            .write(reinterpret_cast<char *>(bytes.data()), std::streamsize(bytes.size()));
        verify(0);
    }
    std::ofstream(tmp / "queues.ikq", std::ios::binary).write("IKQ1", 4);
    verify(0);
}

int main() {
    // Cover every original IKQ approach, including both optional corridors.
    setenv("IKAROS_TRAFFIC", "local", 1);
    samples(true, 413);
    samples(false, 937);
    fallback();
}
