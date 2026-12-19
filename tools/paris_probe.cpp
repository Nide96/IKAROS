// Sample the collision mesh, including details, without a display or flight log.
#include "sim.hpp"
#include <cstdio>
using namespace ik;
int main() {
    const auto &map = perthMap(true);
    double x, z;
    while (std::scanf("%lf%lf", &x, &z) == 2) {
        auto s = map.below({x, 250, z}, 250.);
        std::printf("probe %.3f %.3f %.4f %d %.5f %d\n", x, z, s.point.y, int(s.kind), s.normal.y,
                    s.supports());
    }
}
