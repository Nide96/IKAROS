#pragma once
#include "district_course.hpp"
namespace ik::chatelet_course {
// Paris coordinates. Route targets for the 480 Hz flight controller, not camera keyframes.
// The first leg stays below the roof. The return pans across both theatre entrances.
struct Route {
    static constexpr unsigned site = 20;
    static constexpr V origin{0., 0., 0.};
    static constexpr double angle = 0.;
    static constexpr auto code = "chatelet", name = "Les Halles et Châtelet";
    static constexpr district::Key path[]{
        {0, 4018.68075, -585.9131, 9.3, 19.58, "depart"},
        {1.5, 4018.68075, -585.9131, 12.35, 19.58, "depart"},
        {3, 4024.6, -583.17, 12.3, 19.58, "canopee"},
        {6, 4059.43, -570.67, 12.3, 19.58, "canopee"},
        {9, 4105.46, -553.87, 12.45, 19.58, "canopee"},
        {12, 4142, -542, 12.95, 20, "canopee"},
        {15, 4178, -529, 12.8, 20, "canopee"},
        {18, 4213, -516, 12.7, 20, "canopee"},
        {21, 4245, -503, 12.3, 28, "lescot"},
        {23.5, 4258, -496, 13, 63, "lescot"},
        {26, 4255, -471, 17, 106, "lescot"},
        {29, 4248, -436, 16, 84, "lescot"},
        {32, 4260, -405, 16, 67, "innocents"},
        {34, 4259, -391, 14, 29, "innocents"},
        {36, 4263, -378, 16, -45, "innocents"},
        {38, 4280, -374, 20, 6, "innocents"},
        {40, 4291, -356, 16, 72, "denis"},
        {42, 4286, -338, 13, 143, "denis"},
        {44, 4273, -337.8, 12.5, 188, "ferronnerie"},
        {47, 4227, -346, 12, 190, "ferronnerie"},
        {49.5, 4185, -353.4, 12.1, 190, "ferronnerie"},
        {51, 4166, -355.4, 11.6, 187, "navarre"},
        {52.4, 4157.9705, -354.8611, 11.3, 219, "navarre"},
        {53.6, 4153.7448, -355.7190, 10.8, 249, "navarre"},
        {54.9, 4151.9360, -361.9623, 10.76, 254, "navarre"},
        {56, 4150.1272, -368.2056, 9.04, 259, "navarre"},
        {56.7, 4149.5428, -370.2226, 7.9, 271, "navarre"},
        {57.5, 4149.5428, -370.2226, 7.9, 307, "navarre"},
        {58.5, 4149.9324, -368.8779, 8.35, 368, "navarre"},
        {59.5, 4150.8229, -365.8043, 9.97, 419, "navarre"},
        {60.5, 4151.9360, -361.9623, 10.76, 434, "navarre"},
        {62, 4154.5796, -352.8375, 11.2, 446, "navarre"},
        {63.7, 4152, -335, 13.2, 462, "navarre"},
        {65.5, 4157, -311, 13.4, 420, "opportune"},
        {68, 4181, -273, 12.5, 398, "opportune"},
        {70, 4193, -259, 11.9, 419, "opportune"},
        {73, 4204, -230, 12.5, 425, "rivoli"},
        {76, 4218, -196, 12, 427, "rivoli"},
        {78, 4221, -178, 12.5, 475, "rivoli"},
        {81, 4213, -137, 13.5, 461, "rivoli"},
        {84, 4204, -92, 14, 475, "chatelet"},
        {86, 4198, -70, 15, 509, "chatelet"},
        {89, 4189, -47, 16, 557, "chatelet"},
        {92, 4184, -23, 15, 555, "chatelet"},
        {95, 4192, -8, 19, 620, "chatelet"},
        {98, 4215, -8, 21, 695, "ville"},
        {101, 4233, -30, 16, 738, "ville"},
        {104, 4242, -54, 14.7, 781, "ville"},
        {106, 4237, -64, 17, 848, "ville"},
        {109, 4219, -53, 23, 857, "palmier"},
        {111, 4218, -35, 24, 905, "palmier"},
        {113, 4208, -27, 20, 995, "palmier"},
        {115, 4199, -22, 18, 1050, "palmier"},
        {117, 4194, 2, 22, 1002, "pont"},
        {119, 4184, 24, 26, 1010, "pont"},
        {120, 4181, 31, 27, 1013, "pont"},
    };
};
using Course = district::Controller<Route>;
} // namespace ik::chatelet_course
