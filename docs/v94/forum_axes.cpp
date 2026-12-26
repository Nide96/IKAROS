// Project the two historical Canopée lines onto the in-game routes at
// constant longitudinal station. This never changes the raw OSM survey.
#include "halles_course.hpp"
#include "forum.hpp"
#include <iostream>
#include <sstream>

using namespace ik;
namespace arc = forum::arcade;

int main() try {
    auto &map = perthMap(true);
    std::ifstream input("docs/v93/alertes.csv");
    std::string line;
    unsigned n = 0;
    double longest = 0;
    std::getline(input, line);
    while (std::getline(input, line)) {
        if (!line.starts_with("1,Passage de la Canopée,"))
            continue;
        std::istringstream row(line);
        std::string field;
        for (int i = 0; i < 3; ++i)
            std::getline(row, field, ',');
        if (field != "409117859" && field != "173314679")
            throw std::runtime_error("Unexpected axis");
        float side = field == "409117859" ? -1.f : 1.f;
        std::getline(row, field, ',');
        std::getline(row, field, ',');
        double x = std::stod(field);
        std::getline(row, field, ',');
        double z = std::stod(field);
        double station = glm::dot(V(x, 0, z) - V(forum::origin), V(forum::into));
        float a = 0, b = arc::length;
        for (int j = 0; j < 20; ++j) {
            float t = .5f * (a + b);
            auto p = arc::sample({t, 0, 1, 0}, side).point;
            if (glm::dot(p - forum::origin, forum::into) < station)
                a = t;
            else
                b = t;
        }
        auto p = arc::sample({a, 0, 1, 0}, side).point;
        double shift = std::hypot(p.x - x, p.z - z);
        longest = std::max(longest, shift);
        for (float lane : {-arc::lane, 0.f, arc::lane}) {
            V start = V(arc::sample({a - 1, lane, 1, 0}, side).point) + 1.8 * up;
            V end = V(arc::sample({a + 1, lane, 1, 0}, side).point) + 1.8 * up;
            V ext(hull, foot, hull);
            if (map.intersects(start, end, ext) || map.intersects(end, start, ext))
                throw std::runtime_error("Obstructed segment");
        }
        ++n;
    }
    std::cout << n << " stations, " << n * 6 << " sweeps, max lateral offset " << longest << " m\n";
    return n == 31 ? 0 : 1;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
