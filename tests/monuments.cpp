// Physical validation of the uninterrupted grand tour, without a renderer.
#include "monuments_course.hpp"
#include <iostream>

using namespace ik;
using monuments_course::Course;

namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
// Check actual position and FPV lens direction against independent landmarks.
// This test checks framing. It does not infer pixel visibility through geometry.
struct View {
    const char *name;
    V target;
    double range;
};
constexpr View views[]{
    {"Voiliers", {3459.55, 20, 1132.2}, 20},
    {"Chimère", {3949.14, 10.69, 438.4}, 8},
    {"Saint-Michel", {3942.4, 17.8, 439.9}, 10},
    {"Vierge", {4030.07, 8.62, 188.79}, 8},
    {"Christ", {4030, 15.62, 188.74}, 13},
    {"Chevet", {4052.62, 47.29, 202.4}, 12},
    {"Auxerrois", {3740.97, 14, -271.33}, 15},
    {"Beffroi", {3751.92, 36, -289.91}, 31},
    {"Louvre", {3374, 19, -435}, 52},
    {"Carrousel", {3246.7, 8.48, -485.09}, 27},
    {"Rond", {2894.3, 7, -647.93}, 19},
    {"Octogone", {2517.27, 8, -833.56}, 21},
    {"Buren", {3486, 9, -717}, 17},
    {"Galerie", {3482, 10, -759}, 22},
    {"Bassin", {3521.013, 9, -876.8}, 22},
    {"Médicis", {3899.25, 28, -599.1}, 19},
    {"Dôme", {3887.5, 37.8, -632.1}, 28},
    {"Mandela", {4055, 6, -572}, 25},
    {"Forum des Halles", {4188, 6, -525}, 16},
    {"Saint-Eustache", {4053, 23, -664}, 26},
    {"Innocents", {4266.5, 13, -386.8}, 15},
    {"Victoire", {4209.34, 26, -38.2}, 16},
    {"Sphinx", {4209, 12.7, -34.42}, 13},
    {"Pascal", {4329.7, 15, -92.79}, 10},
    {"Gargouilles", {4329.7, 63, -92.79}, 24},
    {"Saint-Merri", {4479, 26, -205}, 59},
    {"Stravinsky", {4510.59, 12.65, -249.22}, 21},
    {"Centre Pompidou", {4568, 14, -380}, 29},
    {"Atelier", {4541, 15, -471}, 38},
    {"Chenille", {4561.5, 27, -377.88}, 36},
    {"Toit", {4612, 50, -389}, 49},
    {"Lion", {5426, 13, -1136.6}, 9},
    {"Allégories", {5434, 17.8, -1143.8}, 15},
    {"Marianne", {5431.8, 32.5, -1141}, 12},
};

void fly(std::ostream *trace) {
    static_assert(Course::frames == 690 * 60);
    Course course;
    auto f = course.launch();
    require(f.grounded && f.paris && f.departure == 29 && f.liveTraffic, "Luxembourg departure");
    if (trace)
        *trace << freestyle::Sample::fields << '\n' << std::fixed << std::setprecision(7);
    auto last = f.a.p;
    double length = 0.;
    size_t index = 0;
    int hits = 0;
    for (int i = 0; i < Course::frames; ++i) {
        const auto *zone = course.zone();
        auto u = course.advance(f);
        const auto p = f.a.p;
        const double delta = glm::distance(last, p);
        require(f.paris && f.mode == ACRO && f.liveTraffic && f.continuousTraffic && !f.crashed &&
                    !f.grounded && !f.inWater() && f.a.rpm > 0 && delta < .47 && glm::length(f.w) < 3.2 &&
                    std::abs(f.flying - (i + 1) / 60.) < 1.e-6,
                "Discontinuous or unstable Acro flight");
        length += delta;
        last = p;
        if (trace) {
            freestyle::Sample{f, u, zone}.write(*trace, i);
            *trace << '\n';
        }
        if (index == std::size(views))
            continue;
        const auto &v = views[index];
        const V to = v.target - p;
        double distance = glm::length(to);
        if (distance < v.range && glm::dot(freestyle::lens(f), to) > distance * std::cos(pi / 6.) &&
            ++hits == 18) {
            ++index;
            hits = 0;
        }
    }
    if (index != std::size(views))
        throw std::runtime_error(std::string("Missed view: ") + views[index].name);
    require(length > 9850 && length < 9950, "Grand tour length");
    std::cout << index << " views in order, " << Course::frames << " FPV frames, " << length << " m\n";
}
} // namespace

int main(int argc, char **argv) try {
    std::ofstream trace;
    if (argc != 1) {
        if (argc != 3 || std::string_view(argv[1]) != "--trace" || std::filesystem::exists(argv[2]))
            return 2;
        trace.open(argv[2]);
        require(bool(trace), "Cannot open trace");
    }
    fly(trace.is_open() ? &trace : nullptr);
    if (trace.is_open())
        require(bool(trace.flush()), "Truncated trace");
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
    return 1;
}
