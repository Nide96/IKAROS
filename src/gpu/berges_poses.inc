// Alternate reel for the riverside A/B test. Included in seine_film.hpp.
// Angles and stations are fixed independently of the rendered objects.
// First four views show the cross-river vegetation and retaining wall.
inline constexpr Take takes[] = {
    {"alignement", 1, 180, [](double s) -> Camera {
        V eye = V(4065., 10.1, 342.8) + s * V(3.35,.20,1.94);
        return {eye, eye+V(17., 2.8+.35*s, 2.), 62};
    }},
    {"ecorce", 1, 180, [](double s) -> Camera {
        V eye = V(4085.8, 10.38, 350.47) + s*V(.81,.17,.37);
        return {eye, V(4089.3+.28*s, 11.07+.32*s, 348.1), 58};
    }},
    {"couronnes", 1, 180, [](double s) -> Camera {
        V eye = V(3642., 6.2, -48.) + s*V(3.91,.54,3.10);
        return {eye, eye+V(18.,.38-.16*s,2.4), 67};
    }},
    {"mur", 1, 180, [](double s) -> Camera {
        V eye = V(4078.8, 1.65, 357.35) + s*V(3.67,-.16,2.1);
        return {eye,eye+V(15.,1.45,-1.7),68};
    }},
    {"stationnaire", 1, 180, [](double) -> Camera {
        const V at = seine_pass::arch - 45. * upstream;
        const V eye = at - 1.52 * upstream + .37 * acrossIena + 1.02 * up;
        return {eye, at + .19 * up, 53, at + .45 * up};
    }},
    {"translation", 1, 180, [](double s) -> Camera {
        const V at = seine_pass::arch + (3.65 * s - 34.) * upstream - 3. * acrossIena;
        const V eye = at - 1.96 * upstream - .69 * acrossIena + 1.17 * up;
        return {eye, at + .18 * up - .19 * upstream, 59, at + .39 * up};
    }},
    {"plongee", 1, 180, [](double s) -> Camera {
        const V at = seine_pass::arch - 43. * upstream + 4.8 * acrossIena;
        const V eye = at - .22 * upstream + 2.45 * up;
        return {eye, at, 58, at + (.63 + .32 * std::cos(2.0943951 * s)) * up};
    }},
    {"peniche", 1, 180, [](double s) -> Camera {
        // Boat 1268 on the straight stretch west of Iena, at scene time 8+s.
        const V heading(.56523, 0., -.82493), side(heading.z, 0., -heading.x);
        const V at = V(3.907, 0., -161.119) + 2.266 * s * heading;
        return {at - 28. * heading + 6. * side + 5.1 * up, at - 12. * heading + .35 * up, 56};
    }},
    {"pile", 2, 180, [](double s) -> Camera {
        const V eye = ienaPier + 6.85 * acrossIena + (2.38 * s - 21.8) * upstream + 1.08 * up;
        return {eye, ienaPier + 1.8 * acrossIena + (.8 * s - 17.45) * upstream + .32 * up, 64};
    }},
};
