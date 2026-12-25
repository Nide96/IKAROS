// Offline rejection pass for tools/traffic_controls.py. The timetable for
// a neighbouring lane must remain safe even outside a junction's footprint.
#include "paris_traffic.hpp"
#include <set>
using namespace ik;
using Pose = ParisTraffic::Pose;

static bool overlap(const Pose &p, const Pose &q) {
    F d = q.position - p.position;
    F x = p.axis * F(1, 0, 1), y = q.axis * F(1, 0, 1);
    float c = abs(glm::dot(x, y)), s = abs(glm::dot(x, glm::cross(y, F(up))));
    auto separates = [&](F axis) {
        return abs(glm::dot(d, axis)) >= 2.34f * (1.f + c) + 1.08f * s ||
               abs(glm::dot(d, glm::cross(axis, F(up)))) >= 1.08f * (1.f + c) + 2.34f * s;
    };
    return !separates(x) && !separates(y);
}
int main(int argc, char **argv) {
    const bool cycle = argc == 5 && std::string_view(argv[4]) == "--cycle";
    if (argc != 4 && !cycle)
        return 2;
    ParisTraffic net(argv[1], std::filesystem::path(argv[1]).parent_path().filename() == "perth", argv[2]);
    int hz = std::stoi(argv[3]);
    if (hz <= 0 || hz > 1000)
        return 2;
    if (cycle)
        std::cerr << "SUMO: " << net.sumoApproaches() << " approaches, " << 128 * hz << " instants\n";
    std::set<unsigned> bad;
    std::vector<int> owners(net.circuits(), -1);
    for (const auto &s : net.junctions()) {
        owners[s.a.route] = int(s.id);
        if (s.paired() && s.rule != traffic::Rule::GiveWay)
            owners[s.b.route] = int(s.id);
    }
    // At a zebra a pedestrian can skip one reservation in four. Compare
    // people and vehicles at the SAME instant, including the return walk.
    for (int step = 0; step < (cycle ? 128 : 16) * hz; ++step) {
        double seconds = double(step) / hz;
        net.visit(F(0), seconds, 16000.f, [&](const Pose &p, float) {
            if (p.parked || owners[p.route] < 0 || p.rate == 1.)
                return;
            unsigned id = owners[p.route];
            if (bad.contains(id))
                return;
            net.visit(p.position, seconds, 5.25f, [&](const Pose &q, float d) {
                if (d > 0 && overlap(p, q))
                    bad.insert(id);
            });
        });
        for (const auto &s : net.junctions()) {
            if (bad.contains(s.id))
                continue;
            auto pole = [&](const traffic::Approach &lane) {
                net.visit(lane.post, seconds, 5.f, [&](const Pose &p, float) {
                    F d = lane.post - p.position;
                    if (abs(glm::dot(d, p.axis)) < 2.8f &&
                        abs(glm::dot(d, glm::cross(p.axis, F(up)))) < 1.46f)
                        bad.insert(s.id);
                    if (s.lights() && !p.parked && glm::dot(lane.forward, p.axis) > .78f &&
                        lane.aspect(seconds, s.pedestrian()) == traffic::Aspect::Red) {
                        float forward = glm::dot(p.position - lane.center, lane.forward);
                        if (forward > .20f && forward < 1.45f &&
                            glm::distance(p.position, lane.center) < 1.55f)
                            bad.insert(s.id);
                    }
                });
            };
            s.signs(pole);
            if (!s.pedestrian())
                continue;
            s.walker(seconds, [&](const auto &person, double, unsigned, bool) {
                net.visit(person.point, seconds, 4.f, [&](const Pose &p, float) {
                    F d = person.point - p.position;
                    if (abs(glm::dot(d, p.axis)) < 3.12f &&
                        abs(glm::dot(d, glm::cross(p.axis, F(up)))) < 1.88f)
                        bad.insert(s.id);
                });
            });
        }
    }
    for (unsigned id : bad)
        std::cout << id << '\n';
    return cycle && !bad.empty();
}
