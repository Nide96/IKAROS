// Export the actual pose of the lower-patio walkers, in integer centimetres.
// Positions are relative to the rear left corner of the seven shops.
#include "forum.hpp"
#include <iostream>

using namespace ik;
int main() {
    constexpr unsigned count = forum::shops + forum::passers;
    constexpr int hz = 12, seconds = 24;
    std::cout << "{\"hz\":" << hz << ",\"frames\":[";
    for (int tick = 0; tick <= seconds * hz; ++tick) {
        std::cout << (tick ? ",[" : "[");
        unsigned n = 0;
        forum::visit(true, forum::at(forum::patioFront - 4.f, 6.f), tick / double(hz), 30.f, {},
                     [&](const city_walks::Person &p) {
                         if (p.order >= count)
                             return;
                         if (n != p.order)
                             throw std::runtime_error("Shopper order changed");
                         std::cout << (n++ ? ",[" : "[");
                         auto point = [&](F pos) {
                             F d = pos - forum::origin;
                             std::cout
                                 << std::lround(100.f * (glm::dot(d, forum::across) + 12.7f)) << ','
                                 << std::lround(100.f * (forum::patioFront + 4.f - glm::dot(d, forum::into)));
                         };
                         const auto &m = p.place.manner;
                         point(p.place.point);
                         std::cout << ',';
                         point(p.place.point + .45f * p.place.forward);
                         for (int i = 0; i < 2; ++i) {
                             auto limb = paris_walk::limbs(
                                 i, p.hip(), p.phase(), paris_walk::strideFor(p.seed), p.slope(), false, m);
                             for (auto v : {limb.ankle, limb.shoulder, limb.elbow, limb.hand}) {
                                 std::cout << ',';
                                 point(p.world(v));
                             }
                         }
                         if (p.carriesBag) {
                             std::cout << ',';
                             point(p.world(p.shoppingBag()));
                         }
                         std::cout << ']';
                     });
        if (n != count)
            throw std::runtime_error("Incomplete Forum sample");
        std::cout << ']';
    }
    std::cout << "]}\n";
}
