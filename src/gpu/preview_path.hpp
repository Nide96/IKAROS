#pragma once
#include "city_routes.hpp"
#include "site_clip.hpp"

namespace ik::gpu {
// A three-second rising arc, with its own horizon and framing per landmark.
// Start from the actual support surface, never the map's ray-cast altitude.
struct PreviewPath {
    V origin, subject;
    double height = 2.3, lift = 5.5, approach = 5., slide = 3., angle = 57., pan = 3.;
    int lighting = 1;
    PreviewPath(clip::Key k, const Flight &f) : origin(f.a.p) {
        const auto &site = k.map == 0   ? parisSites.at(k.site)
                           : k.map == 1 ? perthSites.at(k.site)
                                        : alpineSites.at(k.site);
        subject = site.target;
        if (k.map == 2) {
            lift = 5.;
            approach = 11.;
            slide = k.site ? 3.5 : -3.;
            angle = 66.;
            subject.y = 5.;
            return;
        }
        if (k.map == 1) {
            height = k.site == 0 ? 2.3 : k.site == 1 ? 28. : 8.;
            lift = k.site == 0 ? 6. : 16.;
            approach = k.site == 0 ? 8. : 6.;
            slide = k.site == 1 ? -3. : 5.;
            subject.y = k.site == 0 ? 10. : 52.;
            pan = 9.;
            angle = k.site == 0 ? 62. : k.site == 2 ? 44. : 38.;
            lighting = k.site % 3 == 0 ? 2 : 1;
            return;
        }
        // Back away from short, street-level approaches to fit the spires.
        // This only frames the clip. Pilot::startFree keeps the actual pad.
        auto retreat = [&](double distance) {
            origin += distance * glm::normalize(V(origin.x - subject.x, 0, origin.z - subject.z));
        };
        switch (k.site) {
        case 0:
            subject.y = 133;
            lift = 8.;
            slide = 7.;
            pan = 8.;
            break;
        case 1:
            subject.y = 123;
            lift = 10.;
            slide = -8.;
            pan = 7.;
            angle = 42.;
            break;
        case 2:
            subject = {315., 67., -175.};
            lift = 10.;
            slide = 8.;
            approach = 4.;
            angle = 78.;
            break;
        case 3:
            subject.y = 104;
            angle = 44.;
            slide = -7.;
            pan = 8.;
            lift = 9.;
            break;
        case 4:
            subject.y = 100;
            height = 16.;
            lift = 9.;
            slide = -5.;
            angle = 40.;
            break;
        case 5:
            subject.y = 54;
            lift = 12.;
            break;
        case 6:
            origin = {1817., 64., -965.};
            subject.y = 31.;
            slide = -15.;
            lift = 15.;
            angle = 50.;
            break;
        case 7:
            subject.y = 20;
            slide = -6.;
            lift = 9.;
            break;
        case 8:
            origin = {2702., 32., -502.};
            subject = {2675., 21., -344.};
            approach = 14.;
            lift = 13.;
            slide = -10.;
            angle = 40.;
            break;
        case 9:
            subject.y = 16;
            height = 3.5;
            slide = -8.;
            lift = 10.;
            break;
        case 10:
            origin = {3620., 32., -95.};
            subject = {3878., 14., 9.};
            lift = 13.;
            slide = -12.;
            pan = 5.;
            angle = 37.;
            break;
        case 11:
            retreat(24.);
            subject.y = 45;
            height = 8.;
            lift = 11.;
            slide = 8.;
            break;
        case 12:
            subject.y = 60;
            lift = 9.;
            break;
        case 13:
            // Look up the avenue. Backing up from the pad enters a building.
            origin = {3109., 41., -1524.};
            subject = {3076., 35., -1650.};
            height = 2.;
            angle = 55.;
            slide = -8.;
            approach = 8.;
            lift = 7.;
            break;
        case 14:
            retreat(47.);
            subject.y = 137.;
            height = 13.;
            lift = 15.;
            slide = -6.;
            angle = 69.;
            break;
        case 15:
            subject.y = 112;
            angle = 34.;
            lift = 10.;
            pan = 12.;
            break;
        case 16:
        case 17:
        case 18:
            slide = 2.;
            lift = 4.;
            angle = 67.;
            break;
        case 19:
            retreat(21.);
            subject.y = 56;
            slide = -8.;
            approach = 2.;
            lift = 11.;
            angle = 65.;
            break;
        case 20:
            retreat(-38.);
            subject.y = 17.;
            height = 22.;
            angle = 44.;
            lift = 13.;
            approach = 10.;
            slide = -6.;
            break;
        case 21:
            subject.y = 26;
            slide = 8.;
            approach = 4.;
            lift = 10.;
            angle = 67.;
            break;
        case 22:
            retreat(7.);
            angle = 76.;
            height = 15.;
            subject.y = 32.;
            approach = 1.;
            slide = 5.;
            break;
        case 23:
            retreat(15.);
            subject.y = 23.;
            slide = -4.;
            approach = 2.;
            lift = 5.;
            angle = 62.;
            break;
        case 24:
            retreat(35.);
            subject.y = 28.;
            height = 22.;
            lift = 17.;
            slide = -9.;
            break;
        case 25:
            retreat(12.);
            height = 4.;
            subject.y = 20.;
            approach = 2.;
            slide = -3.;
            angle = 70.;
            break;
        case 26:
            retreat(18.);
            height = 6.;
            subject.y = 24.;
            approach = 3.;
            angle = 74.;
            break;
        case 30:
        case 33:
        case 36:
            retreat(k.site == 33 ? 8. : k.site == 30 ? 6. : 13.);
            approach = 1.5;
            slide = 2.6;
            height = 6.;
            subject.y += 6.;
            lift = 5.;
            angle = 73.;
            break;
        case 27:
        case 28:
        case 29:
            height = 1.8;
            lift = 6.;
            slide = -4.;
            break;
        case 31:
            retreat(14.);
            subject.y = 30.;
            height = 7.;
            slide = -3.;
            approach = 2.;
            angle = 70.;
            break;
        case 34:
            retreat(24.);
            subject.y = 35.;
            angle = 74.;
            height = 16.;
            lift = 7.;
            slide = -3.;
            approach = 2.5;
            break;
        case 32:
        case 35:
        case 37:
            retreat(k.site == 32 ? 26. : k.site == 35 ? 10. : 15.);
            subject.y += k.site == 32 ? 14. : 8.;
            height = 7.;
            slide = -4.;
            lift = 7.;
            angle = 67.;
            break;
        case 38:
            height = 52.;
            subject = {4602., 13., 1363.};
            slide = -8.;
            lift = 10.;
            angle = 74.;
            approach = 3.;
            break;
        case 39:
            slide = -6.;
            approach = 5.;
            lift = 6.;
            break;
        case 40:
            retreat(14.);
            subject.y = 35.;
            slide = 7.;
            approach = 4.;
            lift = 10.;
            angle = 70.;
            break;
        case 41:
            subject = {2600., 55., -240.};
            lift = 22.;
            pan = 17.;
            angle = 54.;
            break;
        case 42:
            subject = {3746., 102.6, -3284.};
            height = 1.75;
            lift = 1.7;
            slide = -1.5;
            approach = 3.7;
            angle = 67.;
            break;
        case 43:
            // From the towpath towards the Arletty footbridge and locks.
            height = 2.8;
            lift = 5.2;
            slide = -1.6;
            approach = 2.9;
            angle = 72.;
            lighting = 0;
            break;
        case 55:
        case 56:
        case 57:
        case 58:
            height = 1.8;
            lift = 3.2;
            approach = 1.5;
            slide = .12;
            angle = 72.;
            break;
        case passage_site::grandCerf:
        case passage_site::bourg:
        case passage_site::panoramas:
        case passage_site::jouffroy:
        case passage_site::verdeau:
        case passage_site::vivienne:
        case passage_site::brady:
        case passage_site::caire:
        case passage_site::vero:
        case passage_site::prado:
        case passage_site::colbert:
            // Approach from the street. Keep the whole portal in view, not the roof.
            // Stay in front of the boulevard tree at Jouffroy.
            retreat(k.site == passage_site::jouffroy ? 2.66 : 3.35);
            // The Colbert pad moved one metre onto the pavement, away from cars.
            if (k.site == passage_site::colbert)
                retreat(1.);
            height = 1.65;
            lift = .63;
            approach = 3.08;
            slide = .17;
            angle = 70.;
            pan = 2.;
            lighting = 0;
            break;
        case tunnelPad:
            // Look down the ramp at the portal instead of the short takeoff sight line.
            subject = tuileries::point(tuileries::entrance, 0., 2.2);
            height = 1.65;
            lift = 1.25;
            approach = 5.;
            slide = .15;
            angle = 72.;
            pan = 1.5;
            lighting = 0;
            break;
        default:
            if (k.site < 59 || k.site >= tunnelPad)
                throw std::invalid_argument("Cadrage de départ manquant");
            // Follow the axis of the new river walks, gateways and rail cuts.
            // Keep the rise within the tested vertical column at narrow portals.
            const bool quay = k.site <= 62 || (k.site >= 70 && k.site <= 73);
            const bool railway = k.site >= 86;
            height = quay ? 1.85 : 1.65;
            lift = quay ? 3.8 : railway ? 2.5 : 3.15;
            approach = quay ? 2.9 : railway ? 3.2 : 1.25;
            // Rise in front of the Germain-Pilon arch and the low railway
            // decks at Jean-Moulin and Plantes instead of clipping the lintel.
            if (k.site == 69 || k.site == 88 || k.site == 92) {
                approach = .25;
                lift = 3.15;
            }
            slide = quay ? -.65 : .12;
            angle = railway ? 74. : 70.;
            pan = 2.;
            lighting = 0;
            break;
        }
    }
    V point(double t) const {
        const V front = glm::normalize(V(subject.x - origin.x, 0, subject.z - origin.z));
        const double u = .58 * t + .42 * sm(0., 1., t);
        return origin + up * (height + lift * u) + front * (approach * u) +
               glm::cross(front, up) * (slide * sin(u * pi * .55));
    }
    Pose pose(unsigned i) const {
        const double t = double(i) / (clip::frames - 1);
        Pose a;
        a.p = point(t);
        a.v = (point(std::min(1., t + .001)) - point(std::max(0., t - .001))) /
              ((i == 0 || i == clip::frames - 1) ? .003 : .006);
        const auto look = glm::normalize(subject - a.p);
        a.q = glm::angleAxis(glm::radians(pan * (.5 - t)), up) * glm::quatLookAtRH(look, up) *
              glm::angleAxis(glm::radians(.95 * sin(pi * t)), ahead);
        a.rpm = 4200.;
        return a;
    }
    bool clear(int map) const {
        V old = point(0.);
        for (unsigned i = 0; i < clip::frames; ++i) {
            auto a = pose(i);
            if (!std::isfinite(glm::length(a.p) + glm::length(a.v) + glm::length(a.q)) ||
                (map == 2 ? cabinContact(a.p) || a.p.y <= 1.
                          : perthMap(map == 0).intersects(old, a.p, V(.24))))
                return false;
            old = a.p;
        }
        return true;
    }
};
} // namespace ik::gpu
