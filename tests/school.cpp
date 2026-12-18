#include "school.hpp"
using namespace ik;
int main() {
    int fails = 0;
    for (int id = 0; id < 10; id++) {
        Training s;
        Flight f;
        s.setup(f, id);
        double prev = 0;
        bool badEarly = false;
        for (int n = 0; n < 480 * 90 && !f.crashed && !f.done; n++) {
            Sticks u{};
            auto p = f.a.p;
            if (s.course())
                u = f.tutor();
            else if (id == 8) {
                double acceleration = clamp(2.3 * (7. - p.y) - 3.4 * f.a.v.y, -6., 8.);
                u.gas = acceleration > 0 ? acceleration * .034 : acceleration * .056;
                if (f.grounded)
                    u.gas = .25;
            } else if (id == 0)
                u.gas = s.index ? -.24 : .54;
            else if (id == 2) {
                if (s.index == 0)
                    u.gas = .55;
                if (s.index == 1)
                    u.yaw = .3;
                if (s.index == 2)
                    u.roll = .3;
                if (s.index == 3)
                    u.pitch = .3;
            } else {
                auto d = s.target() - p;
                u.gas = clamp(.24 * d.y, -.5, .65);
                if (id == 9 && f.flying > 2.)
                    u.pitch = .36;
                if ((id == 3 || id == 4) && p.y >= s.target().y - 1.6) {
                    u.pitch = clamp(-d.z * .092, -.46, .46);
                    u.roll = clamp(d.x * .092, -.46, .46);
                }
                if (id == 6) {
                    u.roll = clamp(.081 * d.x - .19 * f.a.v.x, -.4, .4);
                    u.pitch = clamp(-.081 * d.z + .19 * f.a.v.z, -.4, .4);
                }
            }
            f.tick(u);
            s.update(f, u);
            if (s.finished && f.flying < .5)
                badEarly = true;
            prev = s.progress();
        }
        std::cout << "lesson=" << id + 1 << " t=" << f.flying << " gates=" << f.passed << " acc=" << prev
                  << " " << f.cause;
        if (!s.finished || !f.done || f.crashed || badEarly) {
            ++fails;
            std::cout << " FAIL at " << f.a.p.x << "," << f.a.p.y << "," << f.a.p.z << "\n";
        } else
            std::cout << " PASS\n";
    }
    return fails > 0;
}
