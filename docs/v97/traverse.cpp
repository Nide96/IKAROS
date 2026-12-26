#include "halles_course.hpp"
#include <iostream>

using namespace ik;

// Axes locaux, Y au centre du drone. Balayer les deux sens sans
// déplacer les murs ou confondre un profil souterrain avec son tablier.
int main() {
    const auto &map = perthMap(true);
    V a, b;
    std::string name;
    while (std::cin >> name >> a.x >> a.y >> a.z >> b.x >> b.y >> b.z) {
        const V n = normalize(cross(b - a, up));
        std::cout << name << "   ";
        for (int i = -15; i <= 15; ++i) {
            const auto off = n * (i * .1);
            const bool direct = map.intersects(a + off, b + off, V(hull, foot, hull));
            const bool back = map.intersects(b + off, a + off, V(hull, foot, hull));
            std::cout << (direct && back ? '#' : direct || back ? '?' : '.');
        }
        std::cout << '\n';
    }
    return std::cin.eof() ? 0 : 1;
}
