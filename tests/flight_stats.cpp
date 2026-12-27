#include "flight_stats.hpp"
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;
using namespace ik::flight_stats;

struct Sandbox {
    fs::path home = fs::current_path();
    fs::path dir;
    Sandbox() {
        auto pattern = (fs::temp_directory_path() / "ikaros-stats-XXXXXX").string();
        if (!::mkdtemp(pattern.data()))
            throw std::runtime_error("mkdtemp");
        dir = pattern;
        fs::current_path(dir);
    }
    ~Sandbox() {
        fs::current_path(home);
        fs::remove_all(dir);
    }
};
static void check(bool result, const char *why) {
    if (!result)
        throw std::runtime_error(why);
}
int main() {
    Sandbox temp;
    struct Aircraft {
        struct { struct { double x = 0., y = 0., z = 0.; } v; } a;
        double flying = 0., dist = 0., maxSpeed = 0.;
        bool grounded = true, crashed = false, done = false, drillMiss = false;
    } f;
    Recorder journal;
    auto frame = [&](double dt, double distance, double speed, bool landing = false) {
        Recorder::Counters before(f);
        f.flying += dt;
        f.dist += distance;
        f.maxSpeed = std::max(f.maxSpeed, speed);
        f.a.v.x = speed;
        f.grounded = landing;
        journal.observe(before, f);
    };
    frame(0., 0., 0., true);
    journal.flush();
    check(!fs::exists(path), "A grounded session created a record");
    frame(.5, 5., 10.);
    frame(0., 0., 0.);
    journal.flush();
    journal.flush();
    auto s = load();
    check(s.flights == 1 && s.seconds == .5 && s.meters == 5. && s.peakSpeed == 10., "Pause");
    frame(.25, 1., 4., true);
    frame(.25, 1., 4.);
    frame(.125, 5000., 0.);
    frame(.25, 1., 4., true);
    s = load();
    check(s.flights == 2 && s.seconds == 1.25 && s.meters == 8. && s.peakSpeed == 10., "Landing");
    f = {};
    f.grounded = false;
    frame(.25, 5., 20.);
    Recorder::Counters before(f);
    f = {};
    journal.observe(before, f);
    f.grounded = false;
    f.flying = 42.;
    f.dist = 300.;
    f.maxSpeed = 80.;
    frame(.5, 2., 4.);
    f.crashed = true;
    frame(.25, 1., 4.);
    s = load();
    check(s.flights == 4 && s.seconds == 2.25 && s.meters == 16. && s.peakSpeed == 20., "Restart / demo");
    check(append({1, 1., 2., 30.}) && load().flights == 5 && load().peakSpeed == 30., "Merge");
    for (auto line : {"truncated", "IKAROS-FLIGHT-1 -1 1 1 1", "IKAROS-FLIGHT-1 1 1 1 1 junk",
                      "IKAROS-FLIGHT-1 1 -2 1 1"}) {
        std::ofstream(path) << line;
        check(load().flights == 0 && !append(s), "Malformed record");
        std::string read;
        std::getline(std::ifstream(path), read);
        check(read == line, "Damaged record overwritten");
    }
    std::cout << "Flight statistics OK\n";
}
