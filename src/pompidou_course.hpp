#pragma once
#include "district_course.hpp"
namespace ik::pompidou_course {
// U east across the Piazza, V south along the galleries. Heights are in
// the game datum, not distances above ground. Yaw is relative to U.
struct Route {
    static constexpr unsigned site = 21;
    static constexpr V origin{4590.44, 0., -372.54};
    static constexpr double angle = 20.24 * pi / 180.;
    static constexpr auto code = "pompidou", name = "Centre Pompidou";
    static constexpr district::Key path[]{
        {0, -70, -22, 7.88, 21, "depart"},
        {1.6, -70, -22, 11.81, 21, "piazza"},
        {3.4, -61.1, -17.3, 11.27, 24, "piazza"},
        {5.4, -43.1, -8.4, 9.12, 19, "piazza"},
        {6.65, -33.5, -4.24, 7.95, 6, "entree"},
        {7.72, -25.1, -4.1, 7.73, 0, "entree"},
        {8.73, -17.3, -4.1, 7.83, -23, "forum"},
        {9.9, -12.1, -5.7, 8.48, -96, "forum"},
        {10.92, -14.5, -7.12, 8.26, -158, "forum"},
        {12.18, -23.3, -7.15, 7.76, -178, "sortie"},
        {13.64, -35.1, -7.29, 8.13, -161, "sortie"},
        {15.30, -51.1, -14.32, 10.5, -140, "vents"},
        {17.05, -65.6, -31.6, 13.42, -125, "vents"},
        {18.91, -69.68, -54, 16.9, -86, "atelier"},
        {20.7, -61.4, -68.3, 19.65, -53, "atelier"},
        {22.03, -50.5, -73.12, 17.57, 5, "atelier"},
        {23.63, -43.47, -65.2, 13.01, 53, "chenille"},
        {25.57, -41.43, -45.76, 16.74, 63, "chenille"},
        {27.35, -42.29, -22.56, 22.72, 65, "chenille"},
        {29.24, -44.05, 1.38, 29.24, 67, "chenille"},
        {31.32, -45.72, 26.8, 36.64, 68, "chenille"},
        {33.42, -45.64, 50.2, 43.68, 59, "chenille"},
        {35.50, -39.55, 67.45, 51.58, 15, "terrasse"},
        {37.73, -22.68, 71.62, 60.09, -32, "terrasse"},
        {40.1, -4.71, 60.5, 65.55, -41, "toit"},
        {42.5, 8.73, 35.18, 65.63, -43, "toit"},
        {44.75, 13.16, 7.37, 64.63, -59, "toit"},
        {47.36, 20.23, -26.44, 63.31, -40, "toit"},
        {49.6, 32.2, -54.23, 63.83, 6, "levage"},
        {51.3, 41.05, -65.07, 59.72, 75, "levage"},
        {53.12, 44.41, -60.72, 49.12, 124, "gaines"},
        {55.48, 43.32, -36.64, 34.06, 124, "gaines"},
        {58.3, 41.55, .04, 24.53, 119, "gaines"},
        {61.07, 43.09, 36.81, 19.2, 118, "gaines"},
        {63.5, 42.73, 68.91, 22.66, 127, "gaines"},
        {65.08, 37.41, 84.18, 25.61, 156, "sud"},
        {66.96, 15.46, 92.67, 25.61, 200, "sud"},
        {68.59, -8.9, 95.54, 21.21, 165, "sud"},
        {70.45, -22.7, 107.2, 15.92, 119, "bassin"},
        {72.2, -24.39, 124.59, 14.68, 102, "bassin"},
        {74.09, -26.76, 144.31, 14.96, 115, "bassin"},
        {75.92, -34.2, 158.19, 17.06, 134, "saint-merri"},
        {77.59, -42.72, 161.71, 20.67, 150, "saint-merri"},
        {79.42, -45.43, 151.36, 20.91, 204, "ircam"},
        {81.62, -40.87, 126.1, 17.52, 245, "ircam"},
        {83.45, -34.28, 102.74, 17.68, 273, "retour"},
        {85.49, -38.48, 79.7, 20.35, 296, "retour"},
        {87.95, -53.48, 52.26, 22.31, 299, "panorama"},
        {90, -61.73, 29.84, 20.12, 324, "panorama"},
    };
};
using Course = district::Controller<Route>;
constexpr int frames = Course::frames;
constexpr unsigned site = Course::site;
} // namespace ik::pompidou_course
