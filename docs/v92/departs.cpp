// Export X/Z and check the atlas perimeter against the actual in-game geofence.
#include "halles_course.hpp"
#include <iostream>
#include <iomanip>
using namespace ik;
int main() {
    std::cout << std::setprecision(11);
    int number = 0;
    for (auto &s : parisSites) {
        if (parisBoundary(s.probe).gap < 0.)
            return 1;
        std::cout << ++number << ';' << s.name << ';' << s.probe.x << ';' << s.probe.z << '\n';
    }
    double x, z;
    int checked = 0;
    while (std::cin >> x >> z) {
        if (std::abs(parisBoundary(V(x, 0, z)).gap) > .1)
            return 2;
        ++checked;
    }
    return checked > 1000 ? 0 : 3;
}
