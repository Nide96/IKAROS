#pragma once
#include "sim.hpp"

namespace ik::cine {
inline Sticks parisInput(const Flight &, int i, double s) {
    switch (i) {
    case 0: // Plein gaz sous le pont d'Iéna, puis la ressource.
        return {.7 * sm(4.9, 6.3, s), 0, 0, 1};
    case 1: // Dans l'axe des fontaines du Trocadéro.
        return {-.52 + 1.26 * sm(2.5, 5.5, s), 0, 0, .93};
    case 2: // Pyramide du Louvre.
        return {.76 * sm(2., 5., s), 0, 0, 1};
    case 3: // Arc de triomphe, puis descente sur les Champs-Élysées.
        return {-.64 * sm(5.2, 6.7, s), 0, 0, 1};
    case 4: // Façade ouest de Notre-Dame.
        return {.29 + .5 * sm(1., 5., s), 0, 0, .68};
    default: // Descente le long de la tour Eiffel.
        return {-.79, 0, 0, .89};
    }
}

inline void parisStart(Flight &f, int i) {
    f.launchParis();
    f.env.breeze = false;
    f.unlimited = f.started = true;
    f.grounded = false;
    f.resting = Site::None;
    const V champs(.89396337, 0, .44814004);
    V dir;
    switch (i) {
    case 0:
        dir = upstream;
        f.a.p = ienaPier + 17.5 * acrossIena + 2. * up - 115. * dir;
        break;
    case 1:
        dir = {.70861696, 0, .70559337};
        f.a.p = V(-127.662, 25., -616.82) + 112. * dir;
        break;
    case 2:
        dir = {.932, 0, .362};
        f.a.p = {3285, 10, -469};
        break;
    case 3:
        dir = champs;
        f.a.p = V(392.22, 43., -1881.31) - 115. * dir;
        break;
    case 4:
        dir = {.922, 0, .388};
        f.a.p = {4204, 17, 394};
        break;
    default:
        dir = acrossIena;
        f.a.p = eiffel - 221. * dir + 31. * upstream + 187. * up;
        break;
    }
    dir = glm::normalize(dir);
    f.a.q = glm::angleAxis(atan2(-dir.x, -dir.z), up);
    f.select(i == 2 ? GPS : SPORT);
    f.a.v = dir * parisInput(f, i, 0).pitch * (f.mode == SPORT ? f.sportSpeed() : f.c.speed);
    f.a.rpm = f.c.maxRPM * sqrt(f.c.totalMass() * gravity / (4. * f.c.maxN));
    f.rpm.fill(f.a.rpm);
    // Laisser le contrôleur stabiliser l'assiette avant la première image.
    for (int n = -720; n < 0; ++n)
        f.tick(parisInput(f, i, n * step));
}

inline F2 parisLook(const Flight &f, int i, double s) {
    V target;
    switch (i) {
    case 0:
        target = f.a.p + 30. * upstream + 6. * sm(4.55, 7.2, s) * up;
        break;
    case 1:
        target = eiffel + 97. * up;
        break;
    case 2:
        target = {3374, 18, -435};
        break;
    case 3:
        target = f.a.p + 25. * Flight::flatForward(f.a.q) + (4. - 6. * sm(3., 5.5, s)) * up;
        break;
    case 4:
        target = {4357, 45 + 6. * sm(3., 8., s), 456};
        break;
    default:
        target = eiffel + (166. - 38. * sm(0., 8., s)) * up;
        break;
    }
    // Orienter uniquement la tête FPV, avec la compensation Sport du jeu.
    V local = glm::normalize(glm::conjugate(f.a.q) * (target - f.a.p));
    double pitch = f.mode == SPORT ? -.72 * asin(clamp((f.a.q * ahead).y, -1., 1.)) : 0.;
    return F2(atan2(-local.x, -local.z), asin(local.y) - .113 - pitch);
}
} // namespace ik::cine
