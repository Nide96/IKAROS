#pragma once
#include "district_course.hpp"
namespace ik::canal_course {
// The controller follows the waterway through Arletty, Michèle-Morgan and
// Maria Pacôme, then turns back towards the canal over the Louis-Blanc basin.
struct Route {
    static constexpr unsigned site = 43;
    static constexpr V origin{0., 0., 0.};
    static constexpr double angle = 0.;
    static constexpr auto code = "canal", name = "Canal Saint-Martin";
    static constexpr district::Key path[]{
        {0, 5454.35, -1764.35, 9.90, -150.9, "depart"},
        {1.65, 5454.35, -1764.35, 13.35, -150.9, "depart"},
        {3.5, 5451.7, -1763.1, 13.5, -143, "depart"},
        {5, 5446.0, -1762.7, 12.8, -118, "arletty"},
        {6.5, 5443.61, -1765.63, 12.2, -116.87, "arletty"},
        {8, 5440.37, -1772.02, 12.2, -116.87, "arletty"},
        {10, 5436.38, -1779.91, 12.1, -116.87, "arletty"},
        {11.6, 5432.76, -1787.04, 12.75, -116.87, "arletty"},
        {13, 5428.24, -1795.96, 14.35, -116.87, "ecluses"},
        {15, 5421.46, -1809.34, 15.43, -113, "ecluses"},
        {17, 5412.42, -1827.18, 15.4, -111, "ecluses"},
        {19, 5402.5, -1849.0, 15.4, -116.87, "ecluses"},
        {20, 5399.3, -1855.3, 15.4, -116.87, "ecluses"},
        {21.5, 5394.85, -1865.15, 15.4, -111, "ecluses"},
        {23, 5392.4, -1878.45, 15.6, -96, "ecluses"},
        {25, 5391.4, -1899, 16.8, -84, "recollets"},
        {28, 5394, -1930, 20, -76, "recollets"},
        {31, 5403.6, -1960, 23, -56, "recollets"},
        {34, 5421, -1992, 24, -48, "recollets"},
        {37, 5443.26, -2030, 21, -54, "recollets"},
        {40, 5463, -2064, 17.5, -59, "recollets"},
        {42, 5478, -2090, 15.6, -62, "recollets"},
        {45, 5497.6, -2124, 15.4, -72, "valmy"},
        {48, 5515, -2154, 17.5, -78, "valmy"},
        {51, 5532, -2184, 20.25, -59, "valmy"},
        {54, 5552.82, -2210, 23, -52, "valmy"},
        {57, 5565, -2240, 25.5, -55, "valmy"},
        {59, 5578, -2263, 25.5, -60, "valmy"},
        {61, 5591, -2286, 26.5, -60, "valmy"},
        {64, 5613, -2324, 26.5, -56, "combat"},
        {66, 5625, -2345, 25.5, -45, "combat"},
        {69, 5642, -2375, 24.3, -49, "combat"},
        {72, 5658, -2402, 22, -61, "combat"},
        {74, 5669, -2421, 20.9, -62, "combat"},
        {76, 5679, -2439, 20.95, -60, "pacome"},
        {78, 5690.96, -2458.69, 21.1, -60.23, "pacome"},
        {80, 5701.81, -2477.47, 21.1, -60.23, "pacome"},
        {81.5, 5709.254, -2490.495, 21.1, -60.23, "pacome"},
        {83, 5716.7025, -2503.515, 21.1, -60.23, "pacome"},
        {84.5, 5724.151, -2516.535, 21.1, -60.23, "pacome"},
        {86, 5731.6, -2529.55, 21.1, -60.23, "pacome"},
        {89, 5749.9, -2560, 21.35, -59, "louisblanc"},
        {92, 5770.1, -2595, 22, -49, "louisblanc"},
        {95, 5789.2, -2628, 24, -50, "louisblanc"},
        {98, 5808, -2660, 26, -68, "louisblanc"},
        {101, 5828, -2694, 25.5, -69, "louisblanc"},
        {104, 5842, -2720, 23, -56, "louisblanc"},
        {106.5, 5854, -2737, 22.4, -45, "louisblanc"},
        {109, 5865, -2750, 24.7, -10, "louisblanc"},
        {111.5, 5868, -2752, 28.5, 34, "louisblanc"},
        {114, 5867, -2748, 30.5, 90, "louisblanc"},
        {116, 5862, -2741, 29.5, 122, "louisblanc"},
        {118, 5856, -2731, 26, 126, "louisblanc"},
        {120, 5846, -2716, 23.8, 120, "louisblanc"},
    };
};
using Course = district::Controller<Route>;
} // namespace ik::canal_course
