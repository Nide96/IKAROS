#pragma once
#include "district_course.hpp"
namespace ik::halles_course {
using district::Key;
inline constexpr Key path[]{
    {0, -133.5, 4.6, 9.3, 0, "depart"},         {1.5, -133.5, 4.6, 12.35, 0, "promenade"},
    {3, -127, 5.2, 12.3, 0, "promenade"},       {6, -90, 5.3, 12.3, 0, "promenade"},
    {9, -41, 5.7, 12.45, 0, "promenade"},       {11, -11, 6.5, 12.75, 2, "verriere"},
    {12, 1, 7.5, 12.82, 5, "verriere"},         {13.5, 16, 9.6, 12.5, 9, "verriere"},
    {15, 28, 12.8, 9.1, 3, "descente"},         {16.5, 38, 13.5, 5.45, -28, "descente"},
    {17.8, 42.6, 9.2, 4.7, -72, "passerelle"},  {19.25, 42, 0.4, 4.71, -112, "passerelle"},
    {20.75, 37.5, -6, 4.7, -158, "passerelle"}, {22, 29.5, -7.3, 4.8, -176, "galerie"},
    {23.8, 19, -6.5, 4.9, -184, "galerie"},     {24.65, 14, -5.3, 5.52, -188, "galerie"},
    {25.5, 9, -3.8, 7.08, -194, "marches"},     {26.5, 2, -1.6, 10.77, -197, "marches"},
    {27.5, -6, 0.96, 12.21, -196, "marches"},   {30, -35, 5.2, 13.1, -182, "pelouse"},
    {33, -86, 3.2, 12.35, -161, "pelouse"},     {35, -115, -9.5, 12.4, -132, "pelouse"},
    {37, -129.8, -36, 12.8, -94, "parvis"},     {39, -130, -61, 12.65, -81, "parvis"},
    {40.6, -127, -74.85, 15.8, -98, "parvis"},  {42.6, -123, -78.3, 24, -106, "rosace"},
    {44.3, -111, -79.6, 28, -119, "rosace"},    {46, -97, -83.4, 28, -131, "chevet"},
    {47.8, -83.6, -91.5, 31.7, -148, "chevet"}, {49.3, -77, -104.8, 36.1, -175, "chevet"},
    {51, -76.7, -121.8, 42.5, -200, "chevet"},  {53, -89.6, -139.1, 50.8, -219, "fleche"},
    {55, -110, -146.45, 56, -234, "fleche"},    {57.5, -139, -146.6, 60.2, -262, "fleche"},
    {60, -166.6, -143.75, 58.2, -283, "tour"},  {62.5, -193, -139.45, 56, -310, "tour"},
    {64.8, -206.6, -119.2, 51.2, -344, "tour"}, {66.5, -207, -101, 43.8, -362, "facade"},
    {68.4, -201, -81, 37.5, -388, "facade"},    {70.5, -183.5, -65, 31.9, -404, "facade"},
    {73, -154, -48.6, 28.7, -410, "jardin"},    {75, -132, -34.5, 23.5, -384, "jardin"},
    {78, -92, -8, 19.8, -354, "jardin"},        {80, -65, 5, 18.6, -355, "jardin"},
};
struct Route {
    static constexpr auto &path = halles_course::path;
    static constexpr unsigned site = 20;
    static constexpr V origin{4146., 0., -545.5};
    static constexpr double angle = .3418;
    static constexpr auto code = "halles", name = "Les Halles";
};
using Course = district::Controller<Route>;
constexpr int frames = Course::frames;
constexpr unsigned site = Course::site;
} // namespace ik::halles_course
