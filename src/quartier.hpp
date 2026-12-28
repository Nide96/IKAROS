#pragma once
#include "sim.hpp"
#include <algorithm>
#include <vector>

// The Flight world frame is in metres. The centreline follows the local OSM
// streets and the Grand-Cerf section of the Sentier Sport course.
namespace ik::quartier {
inline constexpr V marks[]{
    {4013, 11.6, -679.2},
    {4050, 11.8, -664},
    {4105, 12.2, -647},
    {4120, 12.4, -640},
    {4130, 12.5, -651},
    {4144, 12.7, -690},
    {4153, 12.6, -731},
    {4168, 12.9, -796},
    {4180, 13, -846},
    {4187, 12.9, -886},
    {4226, 12.6, -878},
    {4285, 11.5, -870},
    {4305, 10.1, -867},
    {4311.37, 9.69, -865.31},
    {4325.11, 9.55, -860.84},
    {4339, 9.42, -857},
    {4352, 9.35, -853.41},
    {4365, 9.45, -849.82},
    {4378, 9.58, -846.22},
    {4391, 9.18, -842.63},
    {4404, 9.05, -839.04},
    {4415, 9.08, -836},
    {4424, 9.27, -833.51},
    {4429.8, 9.92, -831.5},
    {4425, 11.5, -792},
    {4414, 12.3, -719},
    {4396, 12.5, -662},
    {4383, 12, -611},
    {4366, 11.7, -556},
    {4382, 11.7, -550.5},
    {4428, 12.2, -534},
    {4454, 12.5, -525.93},
    {4490, 10.77, -514},
    {4529, 10.94, -499.5},
    {4533, 12.6, -497},
    {4584, 11.1, -480.6},
    {4618, 11.4, -468},
};
class Path {
    struct Point { double s; V p; };
    std::vector<Point> samples;
    void append(V p) {
        const double s = samples.empty() ? 0. : samples.back().s + glm::distance(p, samples.back().p);
        if (samples.empty() || s > samples.back().s + .00001)
            samples.push_back({s,p});
    }
public:
    Path() {
        append(marks[0]);
        for (size_t i = 1; i + 1 < std::size(marks); ++i) {
            const V u = marks[i-1] - marks[i], v = marks[i+1] - marks[i];
            // Ease through the two narrow thresholds at Dussoubs and Saint-Denis.
            const double r = std::min(i == 12 || i == 23 ? 2.4 : 7., .46 * std::min(glm::length(u), glm::length(v)));
            for (int j = 0; j <= 24; ++j) {
                double t = j / 24.;
                append(marks[i] + r * ((1-t)*(1-t)*glm::normalize(u) + t*t*glm::normalize(v)));
            }
        }
        append(marks[std::size(marks)-1]);
    }
    double length() const { return samples.back().s; }
    V at(double s) const {
        if (s <= 0.) return samples.front().p;
        if (s >= length()) return samples.back().p;
        auto b = std::upper_bound(samples.begin(), samples.end(), s,
                                  [](double d, const Point &p) { return d < p.s; });
        auto a = b - 1;
        return glm::mix(a->p, b->p, (s-a->s)/(b->s-a->s));
    }
    // Slow down on approach to the gallery. Use the same time map in
    // interactive playback and deterministic inspections.
    double speed(double s) const {
        // Brake before each right-angle turn, then gently regain speed.
        auto corner = [s](double centre) { return 1. - glm::smoothstep(4., 25., std::abs(s-centre)); };
        return 10. - 2.7 * (corner(113.) + corner(898.)) - 1.5 * (corner(368.) + corner(616.))
                   - 5.2 * glm::smoothstep(330.,420.,s) * (1.-glm::smoothstep(575.,655.,s))
                   - 4.5 * (1.-glm::smoothstep(0.,24.,s))
                   - 6. * glm::smoothstep(length()-50.,length(),s);
    }
    Pose pose(double s) const {
        const V tangent = glm::normalize(at(s + .5) - at(s - .5));
        const V axis = glm::normalize(at(s + 7.) - at(s - 3.));
        Pose a{};
        a.p = at(s);
        a.v = speed(s) * tangent;
        a.rpm = 10800.;
        a.q = glm::angleAxis(atan2(-axis.x, -axis.z), up) *
              glm::angleAxis(asin(axis.y) - .133 + .105 * glm::smoothstep(140.,220.,s) *
                             (1.-glm::smoothstep(290.,370.,s)), right);
        return a;
    }
};
} // namespace ik::quartier
