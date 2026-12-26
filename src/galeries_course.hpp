#pragma once
#include "district_course.hpp"
#include "street_pads.hpp"

namespace ik::galeries_course {
// Two near-straight aisles and a skew crossing on rue Saint-Denis. The
// named street pad and the numbered site share the same position.
struct Route {
    static constexpr unsigned site = passage_site::grandCerf;
    static void launch(Flight &f) { street_pads::launch(f, street_pads::dussoubs); }
    static constexpr V origin{0., 0., 0.};
    static constexpr double angle = 0.;
    static constexpr auto code = "galeries", name = "Grand-Cerf et Bourg-l’Abbé";
    // Seconds, X, Z, absolute height, unwrapped heading in degrees and leg.
    // On the outbound leg, look towards the shop signs. Return lower,
    // straight through both doorways after turning over rue de Palestro.
    static constexpr district::Key path[]{
        {0, 4306.37, -866.935, 7.69, 18, "dussoubs"},
        {1.8, 4306.37, -866.935, 9.55, 18, "dussoubs"},
        {3.8, 4311.37, -865.31, 9.69, 18, "cerf"},
        {5.8, 4319, -862.83, 9.60, 16, "cerf"},
        {7.3, 4325.11, -860.84, 9.55, 15, "cerf"},
        {10.5, 4339, -857.00, 9.42, 37, "cerf"},
        {13.5, 4352, -853.41, 9.35, -9, "cerf"},
        {16.5, 4365, -849.82, 9.45, 16, "cerf"},
        {19.5, 4378, -846.22, 9.58, 12, "cerf"},
        {22.5, 4391, -842.63, 9.18, -14, "cerf"},
        {25.5, 4404, -839.04, 9.05, 29, "cerf"},
        {28, 4415, -836, 9.08, 15, "cerf"},
        {30.2, 4424, -833.51, 9.27, 16, "denis"},
        {31.25, 4427.8, -832.46, 9.74, 44, "denis"},
        {32.25, 4429.8, -831.5, 9.92, 83, "denis"},
        {33.6, 4430.5, -827.25, 9.78, 29, "denis"},
        {34.6, 4432.75, -826.17, 9.41, 9, "denis"},
        {35.6, 4435.6, -825.73, 9.23, 9, "bourg"},
        {38, 4445.5, -824.21, 9.21, -8, "bourg"},
        {40.4, 4456.5, -822.53, 9.49, 14, "bourg"},
        {42.5, 4466, -821.07, 9.58, 30, "bourg"},
        {44, 4472.75, -820.04, 9.62, 18, "bourg"},
        {45.5, 4479, -817.51, 9.71, 22, "bourg"},
        {46.7, 4483.55, -815.66, 10.02, 22, "palestro"},
        {47.8, 4486.9, -814.30, 10.49, 72, "palestro"},
        {49.2, 4488.15, -813.78, 10.62, 170, "palestro"},
        {50.4, 4486.65, -814.41, 10.14, 202, "palestro"},
        {51.5, 4483.55, -815.66, 9.65, 202, "bourg-retour"},
        {52.7, 4479, -817.51, 9.39, 202, "bourg-retour"},
        {54.2, 4472.75, -820.04, 9.23, 193, "bourg-retour"},
        {55.7, 4466, -821.07, 9.10, 189, "bourg-retour"},
        {58, 4455, -822.76, 8.94, 189, "bourg-retour"},
        {60.1, 4445.5, -824.21, 8.78, 189, "bourg-retour"},
        {62.5, 4435.6, -825.73, 9.26, 189, "denis-retour"},
        {63.5, 4432.75, -826.17, 9.58, 212, "denis-retour"},
        {64.5, 4430.5, -827.25, 9.87, 259, "denis-retour"},
        {65.85, 4429.8, -831.5, 9.92, 225, "denis-retour"},
        {66.85, 4427.8, -832.46, 9.74, 196, "denis-retour"},
        {67.9, 4424, -833.51, 9.18, 196, "cerf-retour"},
        {70, 4415, -836, 8.66, 195, "cerf-retour"},
        {74, 4396, -841.25, 8.53, 195, "cerf-retour"},
        {78, 4377, -846.50, 8.65, 195, "cerf-retour"},
        {82, 4358, -851.75, 8.79, 195, "cerf-retour"},
        {86, 4339, -857.00, 8.95, 195, "cerf-retour"},
        {89.1, 4325.11, -860.84, 9.04, 198, "cerf-retour"},
        {91, 4317, -863.48, 9.19, 198, "cerf-retour"},
        {92.5, 4311.37, -865.31, 9.55, 198, "arrivee"},
        {94, 4306.37, -866.935, 10.13, 198, "arrivee"},
        {96, 4305.75, -867.14, 10.69, 198, "arrivee"},
    };
};
using Course = district::Controller<Route>;
} // namespace ik::galeries_course
