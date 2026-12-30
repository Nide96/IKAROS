#pragma once
#include "world.hpp"

namespace ik::quais_profils {
// Centre of the coping, longitudinal grade and batter, in IKS3 metres.
// The retaining face advances toward +Z between the walk and the river.
struct Bank {
    F origin;
    float slope, grade, batter, first, last;
    float level(float x) const { return origin.y + grade * (x - origin.x); }
    float rim(float x) const { return origin.z + slope * (x - origin.x); }
    float face(float x, float y) const { return rim(x) + batter * (level(x) - y); }
};
constexpr Bank galant{{3665, 1.94f, -38.96f}, .829f, 0.f, .18f, 3631, 3710};
constexpr Bank petitPont{{4088, 8.165f, 352.08f}, .562f, .006f, .33f, 4058, 4130};
} // namespace ik::quais_profils
