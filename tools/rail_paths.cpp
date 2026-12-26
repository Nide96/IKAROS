// Export the very same axes as the simulator for paris_faisceaux.py.
#include "rail.hpp"
#include <iomanip>
#include <iostream>

int main() {
    std::cout << std::setprecision(16);
    for (const auto &s : ik::rail::services()) {
        if (!s.approach)
            continue;
        const auto p = s.point(s.junction());
        std::cout << int(s.site) << ' ' << p.x << ' ' << p.z << ' ' << p.y << ' ' << s.direction.x << ' '
                  << s.direction.z << ' ' << s.junction() << ' ' << s.approach;
        for (int d = 0; d <= s.approach; ++d)
            std::cout << ' ' << s.point(s.junction() + d).y;
        // Locate the adjacent, unoccupied platform rails in this frame.
        if (s.site == ik::rail::Site::Lazare) {
            for (int i = 0; i < 12; ++i)
                for (int side : {-1, 1}) {
                    auto line = ik::rail::yards::lazare.line(i, side, s.stock, 1, 0.);
                    const auto delta = line.point(line.strip + 6.) - p;
                    const double u = glm::dot(delta, glm::cross(s.direction, ik::up));
                    if (std::abs(u) > .01 && std::abs(u) < 33.)
                        std::cout << ' ' << glm::dot(delta, s.direction) << ' ' << u;
                }
        }
        std::cout << '\n';
    }
}
