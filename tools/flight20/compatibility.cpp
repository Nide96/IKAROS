// Build this file once with each source tree to compare the same 115200 steps.
// Before 0.20 the Acro aerodynamic switch did not exist.
#include "sim.hpp"
using namespace ik;
int main() {
    std::cout << std::hexfloat;
    for (int map = 0; map < 3; ++map)
        for (int rig = 0; rig < 4; ++rig)
            for (Mode mode : {GPS, ALT, ANGLE, SPORT, ACRO})
                for (bool free : {false, true}) {
                    Flight f;
                    if (map)
                        f.launchCity(map == 2);
                    f.freeFly = f.unlimited = free;
                    f.c = preset(Params{}, rig);
#if defined(IKAROS_PHASE_FOUR)
                    f.c.acroWash = f.c.acroRoll = false;
#elif defined(IKAROS_PHASE_THREE)
                    f.c.acroLift = false;
#elif defined(IKAROS_PHASE_TWO)
                    f.c.acroDrive = false;
#elif defined(IKAROS_PHASE_ONE)
                    f.c.acroPid = false;
#elif defined(IKAROS_020)
                    if (mode == ACRO && free)
                        f.c.acroAero = false;
#endif
                    f.grounded = false;
                    f.started = true;
                    f.a.p.y += 75;
                    f.a.v = {2, 0, -7};
                    f.select(mode);
                    for (int i = 0; i < 960; ++i) {
                        f.tick({.012, .12 * sin(.025 * i), .3 * cos(.041 * i), -.11 * sin(.03 * i)});
                        if (f.crashed)
                            return 1;
                        for (double val : {f.a.p.x,  f.a.p.y,  f.a.p.z,  f.a.v.x, f.a.v.y, f.a.v.z, f.w.x,
                                           f.w.y,    f.w.z,    f.a.q.w,  f.a.q.x, f.a.q.y, f.a.q.z, f.rpm[0],
                                           f.rpm[1], f.rpm[2], f.rpm[3], f.volts, f.amps,  f.force})
                            std::cout << val << ' ';
                        std::cout << '\n';
                    }
                }
}
