#pragma once
#include "launch_settings.hpp"
#include "sim.hpp"

namespace ik {
// Build once, from the unmodified flight.cfg. Only the free-flight Acro
// controller reads this overlay. The airframe, battery and radio stay intact.
inline std::optional<Params> launchFpv(const LaunchSettings &s, const Params &base) {
    using S = LaunchSettings;
    if (s.fpvProfile == S::Original)
        return std::nullopt;
    const bool expert = s.fpvProfile == S::Expert;
    const int rig = s.fpvProfile == S::Freestyle ? 1 : s.fpvProfile == S::Racing ? 2 : 0;
    const auto response = preset(base, rig);
    Params p = base;
    p.rates = response.rates;
    p.motorTau = std::clamp(response.motorTau * (expert ? s.fpvMotor / 100. : 1.), .012, .090);
    p.maxN = std::clamp(response.maxN * (expert ? s.fpvThrust / 100. : 1.), 6., 20.);
    p.acroAero = !expert || s.fpvAero;
    p.acroPid = p.acroAero && (!expert || s.fpvPid);
    p.acroDrive = p.acroPid && (!expert || s.fpvDrive);
    p.acroLift = p.acroDrive && (!expert || s.fpvLift);
    p.acroWash = p.acroLift && (!expert || s.fpvWash);
    p.acroRoll = p.acroLift && (!expert || s.fpvRoll);
    p.acroTii = s.fpvProfile == S::Training ? 1 : s.fpvProfile == S::Racing ? 2 : 0;
    if (expert) {
        p.acroTii = p.acroAero ? s.fpvCurve : 0;
        for (int axis = 0; axis < 3; ++axis) {
            const auto &gain = S::gains[axis];
            auto scale = [&](int i, V &values) {
                double &v = values[S::fpvComponent[axis]];
                v = std::min(v * ((s.*gain[i]) / 100.), std::nextafter(2., 0.));
            };
            scale(0, p.kp);
            scale(1, p.ki);
            scale(2, p.kd);
        }
    }
    return p;
}
} // namespace ik
