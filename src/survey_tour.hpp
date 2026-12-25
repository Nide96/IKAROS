#pragma once
#include "survey_course.hpp"

namespace ik::survey {
// In transit, integrate more ticks between presented images. Never interpolate
// two camera poses or skip a physics step. The approach remains at 1x.
class Tour {
    Course course;
    int tick = 0;
    size_t nearest = 0;

  public:
    static constexpr int total = Course::frames * freestyle::ticks;
    static constexpr size_t count = std::size(stops);
    static_assert(count == 64);
    static Flight launch() { return Course::launch(); }
    int ticks() const { return tick; }
    double seconds() const { return tick * step; }
    size_t index() const { return nearest; }
    bool done() const { return tick == total; }
    // With an 8° FPV mount, the subject is best seen just before the crossing.
    double offset() const { return seconds() - stops[nearest].approach + 2.1; }
    bool caption() const { return std::abs(offset()) < 4.7 || seconds() < 5.; }
    void advance(Flight &f) {
        const double edge = std::min(seconds(), (total - tick) * step);
        const double delta = std::min(edge, std::abs(offset()));
        const double a = std::clamp((delta - 2.55) / 4.8, 0., 1.);
        const auto count =
            std::min(total - tick, freestyle::ticks + int(std::lround(32 * a * a * (3 - 2 * a))));
        if (count < 1)
            throw std::logic_error("Visite terminée");
        course.advanceTicks(f, count);
        tick += count;
        while (nearest + 1 < std::size(stops) &&
               seconds() + 2.1 >= (stops[nearest].approach + stops[nearest + 1].approach) * .5)
            ++nearest;
    }
};
} // namespace ik::survey
