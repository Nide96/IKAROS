#pragma once
#include "city_routes.hpp"
#include "resources.hpp"
#include <set>

// One oblique close view per catalogued zone. This is a QA contact sheet,
// not a claim that every location has its own surveyed landmark mesh.
namespace ik::gpu::previews {
struct DistrictView {
    std::string id;
    V eye, aim;
    float angle = 58;
};
// Where the characteristic feature is vertical or below deck level, a
// generic oblique view can show the wrong side of an otherwise correct mesh.
inline void frameLandmark(DistrictView &view, V center) {
    static const DistrictView facades[] = {
        {"pompidou", {4467., 51., -409.}, {4580., 31., -389.}, 54},
        {"chapelle", {3989., 61., 161.}, {4049., 42., 200.}, 73},
        {"republique", {5401., 18., -1115.}, {5432., 23., -1141.}, 54},
        {"saint-michel", {3956., 16., 413.}, {3942., 18., 440.}, 54},
        {"saint-germain", {3701., 30., -282.}, {3773., 25., -265.}, 58},
        {"buren", {3456., 16., -703.}, {3474., 9., -750.}, 57},
        {"gervais", {4683., 24., 142.}, {4724., 28., 170.}, 61},
        {"sulpice", {3160., 42., 711.}, {3240., 38., 684.}, 65},
        {"sorbonne", {3836., 42., 936.}, {3886., 39., 964.}, 64},
        {"tertre", {3757.87, 100.45, -3267.57}, {3746., 102.6, -3284.}, 63},
        {"carrousel", {3127., 15., -529.}, {3158.6, 16., -517.6}, 62},
        {"vendome", {2886., 55., -1093.}, {2911., 29., -1158.}, 61},
        {"arc", {449., 54., -1860.}, {392., 57., -1881.}, 66},
        {"grand-palais", {1770., 104., -897.}, {1648., 31., -1021.}, 59},
        {"louvre", {3280., 36., -476.}, {3374., 16., -436.}, 53},
        {"orsay", {2702., 49., -502.}, {2675., 21., -344.}, 44},
        {"notre-dame", {4230., 67., 431.}, {4382., 45., 469.}, 58},
        {"garnier", {3110., 43., -1524.}, {3076., 35., -1650.}, 55},
        {"sacre", {3884., 135., -3160.}, {3923., 130., -3298.}, 57},
        {"eiffel", {-102., 83., -574.}, {337., 141., -156.}, 42},
        {"tour-montparnasse", {2110., 162., 1485.}, {2338., 122., 1657.}, 55},
        {"parvis-du-sacre-coeur", {3930.28, 105., -3222.11}, {2600., 55., -240.}},
        {"square-louise-michel", {3944.61, 80., -3138.}, {3938., 82.4, -3169.}, 61},
        {"funiculaire-de-montmartre", {3894.33, 70.44, -3092.91}, {3891.83, 71.47, -3116.4}, 49},
        {"eglise-saint-pierre-de-montmartre", {3899.7, 126.24, -3253.8}, {3857.57, 112.48, -3287.}, 47},
        {"musee-de-montmartre", {3756.61, 95., -3460.29}, {3749.81, 96.85, -3440.1}, 57},
        {"la-maison-rose", {3673.66, 87.55, -3423.08}, {3675.82, 87.76, -3431.51}, 55},
        {"le-consulat", {3677.1, 98.41, -3326.91}, {3686.87, 100.50, -3329.19}, 59},
        {"la-mere-catherine", {3753.66, 102.62, -3285.56}, {3760.58, 101.47, -3292.41}, 53},
        {"au-clairon-des-chasseurs", {3772.65, 101.26, -3265.98}, {3778.23, 101.70, -3272.31}, 53},
        {"la-cremaillere-1900", {3752.29, 100.82, -3274.78}, {3743.98, 100.85, -3279.49}, 54},
        {"flamme-de-la-liberte", {820., 11.6, -807.}, {811., 8.95, -810.6}, 46},
        {"cathedrale-saint-alexandre-nevsky", {870., 54., -2285.}, {906.21, 44., -2302.12}, 63},
        {"statue-de-la-liberte", {-775., 11.7, 762.}, {-756.7, 12.6, 749.58}, 61},
        {"basilique-sainte-clotilde", {2188., 48., -242.}, {2161., 40., -174.}, 61},
        {"grande-mosquee-de-paris", {4690., 40., 1644.}, {4740., 31., 1661.}, 55},
        {"eglise-saint-pierre-de-chaillot", {717., 62., -1151.}, {652., 49., -1195.}, 56},
        {"cathedrale-de-la-sainte-trinite", {785., 34., -593.}, {819., 23., -554.}, 52},
    };
    for (const auto &frame : facades)
        if (view.id == frame.id) {
            view = frame;
            return;
        }
    struct Crossing {
        const char *id;
        double dx, dz;
    };
    static constexpr Crossing bridges[] = {
        {"arts", -102., -17.},
        {"alexandre", -139., -32.},
        {"bir-hakeim", 94., -89.},
        {"concorde-pont", 105., 25.},
        {"iena", -105., 69.},
        {"neuf", -88., -23.},
        {"alma", -127., -14.},
        {"mirabeau", 77., -87.},
        {"royal-pont", -103., -34.},
        {"pont-de-grenelle-cadets-de-saumur", 78., -118.},
        {"passerelle-debilly", 102., -14.},
        {"pont-des-invalides", -112., 11.},
        {"passerelle-leopold-sedar-senghor", 96., 35.},
        {"pont-du-carrousel", -113., -62.},
        {"pont-saint-michel", 49., 17.},
        {"pont-au-change", -78., -53.},
        {"pont-notre-dame", -77., -23.},
        {"pont-d-arcole", -73., -40.},
        {"pont-saint-louis", 33., 41.},
        {"pont-louis-philippe", -69., -46.},
        {"pont-marie", -90., -24.},
        {"pont-de-la-tournelle", -74., -42.},
        {"pont-de-sully", 18., 92.},
        {"pont-de-l-archeveche", 53., 21.},
    };
    for (const auto &bridge : bridges)
        if (view.id == bridge.id) {
            view.eye = center + V(bridge.dx, 15., bridge.dz);
            view.aim = center + V(0., 8., 0.);
            view.angle = 55;
            return;
        }
}
inline std::vector<DistrictView> inspectDistricts() {
    const auto &land = perthMap(true);
    std::ifstream in(resource("tools/paris-200.csv"));
    std::string line;
    std::getline(in, line);
    std::vector<DistrictView> views;
    std::set<std::string> seen;
    auto height = [&](V at) { return land.below({at.x, 420., at.z}, 425.).point.y; };
    while (std::getline(in, line)) {
        std::istringstream s(line);
        DistrictView view;
        double x, z, r;
        char c;
        if (!std::getline(s, view.id, ';') || view.id.empty() || !(s >> x >> c) || c != ';' ||
            !(s >> z >> c) || c != ';' || !(s >> r >> c) || c != ';' || !(r >= 30 && r <= 90) ||
            !(parisBoundary({x, 0, z}).gap >= 0) || !seen.insert(view.id).second)
            throw std::runtime_error("Catalogue parisien invalide");
        V center{x, 0, z};
        double top = 0, base = 420;
        for (int i = -3; i <= 3; i++)
            for (int j = -3; j <= 3; j++) {
                double y = height(center + V(i, 0, j) * (r * .20));
                top = std::max(top, y);
                base = std::min(base, y);
            }
        if (view.id == "eiffel") {
            top = 330.;
            r = 215.;
        }
        if (view.id == "tour-montparnasse") {
            top = 235.;
            r = 142.;
        }
        if (view.id == "sacre")
            top = 178.;
        if (view.id == "notre-dame")
            top = 104.;
        view.aim = center + up * std::lerp(base, top, .49);
        // Prefer a sunlit facade. Favour the direction offering the best
        // clearance over intervening roofs, using the game's own surfaces.
        double best = -1.e6;
        for (int j : {0, 1, -1, 2, -2, 3, -3, 4}) {
            double t = -.78 + j * pi * .25;
            V eye = center + V(sin(t), 0, cos(t)) * (r * 1.52);
            eye.y = std::max({top + .42 * r, base + 1.27 * r, height(eye) + 9.});
            double merit = -.8 * std::abs(j) - .08 * (eye.y - base);
            for (double f : {.15, .33, .5, .66, .80}) {
                auto p = glm::mix(eye, view.aim, f);
                merit -= std::max(0., height(p) + 4. - p.y);
            }
            if (merit > best) {
                best = merit;
                view.eye = eye;
            }
        }
        frameLandmark(view, center);
        if (!std::isfinite(glm::length(view.eye - view.aim)) || glm::distance(view.eye, view.aim) < 2. ||
            land.intersects(view.eye, view.eye, V(.16)))
            throw std::runtime_error("Cadrage parisien obstrué • " + view.id);
        views.push_back(view);
    }
    if (views.size() != 200)
        throw std::runtime_error("Il faut les 200 repères de Paris");
    return views;
}
} // namespace ik::gpu::previews
