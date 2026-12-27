#pragma once
#include "gpu/pilot.hpp"
#include "iena_guide.hpp"

namespace ik::gpu {
// Same fixed-step stick sequence in the CPU check and the untimed Vulkan
// inspection. Only the observer differs. Never enter a ranked trial here.
template <class Observe> void inspectIena(Pilot &pilot, Observe observe) {
    auto &f = pilot.f;
    pilot.startFree(0, GPS);
    pilot.selectCamera(1);
    pilot.hud = true;
    pilot.lighting = 1;
    pilot.weather = 0;
    f.env.breeze = false;
    observe("sol");
    for (int i = 0; i < 1440 && !f.iena.lifted; ++i)
        pilot.advanceSticks({.37, 0., 0., 0.}, 1);
    observe("freinage");
    for (int i = 0; i < 2400 && !f.iena.braked; ++i)
        pilot.advanceSticks({}, 1);
    observe("arche");
    bool under = false;
    for (int i = 0; i < 480 * 45 && !f.crashed && f.iena.clearedAt < 0.; i += 8) {
        pilot.advanceSticks(f.quayTutor(), 8);
        if (!under && f.iena.entrance) {
            under = true;
            observe("sortie");
        }
    }
    observe("defi");
}
} // namespace ik::gpu
