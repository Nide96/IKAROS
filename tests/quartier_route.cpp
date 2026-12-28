#include "perth.hpp"
#include "quartier.hpp"
#include <iostream>

using namespace ik;
int main() {
    const auto &map = perthMap(true);
    quartier::Path route;
    if (std::abs(route.length() - 1163.54) > .3 || route.at(0) != quartier::marks[0] ||
        route.at(route.length()) != quartier::marks[std::size(quartier::marks)-1])
        throw std::runtime_error("Unexpected tour extent");
    double seconds = 0., turn = 0.;
    auto previous = route.pose(0.);
    for (double d = 0.; d <= route.length(); d += .1) {
        auto pose = route.pose(d);
        F half(.361f);
        Bounds box{F(pose.p)-half,F(pose.p)+half};
        if (map.hit(box, pose.p, V(1/.36),nullptr) || map.metro.hit(box,pose.p,V(1/.36),nullptr))
            throw std::runtime_error("Blocked tour at " + std::to_string(d));
        if (!std::isfinite(glm::length(pose.q)) || std::abs(glm::length(pose.q)-1) > 1e-6 ||
            glm::distance(pose.p,previous.p)>.101 || glm::length(pose.v)>10.001)
            throw std::runtime_error("Pose discontinuity");
        double change = glm::degrees(std::acos(std::clamp(glm::dot(previous.q*ahead,pose.q*ahead),-1.,1.)));
        turn = std::max(turn,change*10*route.speed(d));
        seconds += .1 / route.speed(d);
        previous = pose;
    }
    std::cout << route.length() << " m clear at 36 cm, " << seconds << " s, " << turn << " deg/s max\n";
    if (turn > 140.) throw std::runtime_error("Camera turn too fast");
}
