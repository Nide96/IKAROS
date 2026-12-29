#pragma once
#include "quais_margelles.hpp"
#include "quais_equipage.hpp"
#include <array>

// Model metres from the bank survey. +z points to the promenade.
// The real transient deck clutter is intentionally not reconstructed.
namespace ik::quais_ports {
struct Site {
    F origin;
    float half, beam, deck, roof, bridge, slope;
    unsigned bank;
    F axis() const { return quais_margelles::reaches[bank].sign * glm::normalize(F(1, 0, slope)); }
    F towardBank() const {
        F u = axis();
        return {-u.z, 0, u.x};
    }
    glm::mat3 basis() const { return {axis(), F(up), towardBank()}; }
    F at(F v) const { return origin + basis() * v; }
    bool near(F p, float range) const { return glm::distance(p, origin) < range + half; }
    bool kiosk() const { return bridge == 0; }
    bool launch() const { return beam < 3.5f && !kiosk(); }
    float cabin() const { return launch() ? 3.7f : 8.6f; }
    float cabinX() const { return launch() ? -1.6f : -3.1f; }
    float width() const { return beam - (launch() ? .54f : 1.04f); }
    float crown() const { return beam > 6 ? 1.16f : .87f; }
    // Cast the gangway and the two moorings onto the actual coping line.
    // The survey launch point is on the promenade beyond the new stone cap.
    float stone() const { return quais_margelles::reaches[bank].p.y; }
    float quay() const { return stone() + .034f; }
    float edge(float x) const {
        const auto &r = quais_margelles::reaches[bank];
        F v = r.inward();
        return glm::dot(r.p - at({x, 0, 0}), v) / glm::dot(towardBank(), v);
    }
    float reach() const { return edge(bridge) + .073f; }
    F bollard(float side) const {
        float x = side * half * .89f;
        return {x, stone(), edge(x) + .283f};
    }
    F cleat(float side) const { return {side * half * .661f, deck, beam - .32f}; }
    F rope(float side, float u) const {
        return glm::mix(cleat(side) + F(up) * .199f, bollard(side) + F(up) * .307f, u) -
               F(up) * (.517f * u * (1 - u));
    }
    float entry() const { return beam - .35f; }
};
inline constexpr std::array<Site, 9> sites{{{{1663, 0, -695.55}, 20.4, 5.08, 1.66, 4.52, 8.2, -.028f, 0},
                                            {{1787, 0, -698.20}, 10.8, 2.38, 1.14, 3.26, 4.4, -.032f, 1},
                                            {{1885, 0, -704.6}, 19.8, 6.65, 1.84, 5.28, 8.3, -.031f, 1},
                                            {{1658.2, 0, -674.3}, 10.45, 3.96, 2.24, 5.12, 0, -.028f, 0},
    // Iéna. Local +Z always points to the bank, even on the opposite shore.
    {{145.66241f, 0.000f, -260.58142f}, 19.65f, 5.20f, 1.430f, 4.240f, 8.20f, -1.0604374f, 8},
    {{254.86015f, 0.000f, -376.28409f}, 20.20f, 6.12f, 1.820f, 4.710f, 8.30f, -1.0435999f, 9},
    {{229.16152f, 0.000f, -483.34586f}, 19.80f, 5.06f, 1.680f, 4.420f, 8.20f, -1.1722601f, 10},
    {{25.66710f, 0.000f, -261.04868f}, 10.80f, 2.38f, 1.180f, 3.280f, 4.40f, -1.2428269f, 11},
    {{165.63022f, 0.000f, -240.38621f}, 10.45f, 3.96f, 1.570f, 4.450f, 0.00f, -0.9887400f, 8},
}};
// Counter, shade and terrace leave the main towpath entirely free.
constexpr float kioskX = -4.9f, kioskZ = 1.36f;
constexpr float railTop = 1.04f;
inline constexpr std::array<float, 5> ribs{0, .74, .87, .954, 1};
inline constexpr std::array<float, 5> breadth{1, 1, .92, .72, .38};
inline float beamAt(const Site &s, float x) {
    for (unsigned j = 1; j < ribs.size(); ++j)
        if (x <= ribs[j] * s.half)
            return s.beam *
                   glm::mix(breadth[j - 1], breadth[j], (x / s.half - ribs[j - 1]) / (ribs[j] - ribs[j - 1]));
    return s.beam * breadth.back();
}
inline ActorHit contact(V p, V radius, double seconds=0.) {
    if (p.y > 9 || ((p.x < 1610 || p.x > 1920 || p.z < -720 || p.z > -658) &&
                    (p.x < 0 || p.x > 290 || p.z < -520 || p.z > -210)))
        return {};
    for (auto &s : sites) {
        if (!s.near(F(p), 3))
            continue;
        glm::dmat3 basis(s.basis());
        ActorProbe d{glm::transpose(basis) * (p - V(s.origin)), radius};
        const double x = abs(d.point.x), z = d.point.z, h = s.deck, t = s.roof, w = s.beam, a = s.half;
        const auto box = [&](double X, double Y, double Z, double dx, double dy, double dz) {
            return d.box({X, Y, Z}, {dx, dy, dz});
        };
        bool touched = false;
        if (s.kiosk()) {
            touched = box(0, h - .19, 0, a, .19, w) ||
                      box(kioskX, (h + t) / 2, kioskZ, 3.8, (t - h) / 2, 1.59) ||
                      box(kioskX, t - .35, -.84, 4.17, .23, .99) || box(kioskX, h + .5, -.51, 3.96, .5, .36);
        } else {
            const double b = beamAt(s, x);
            touched = box(0, (h - .44) / 2, 0, a, (h + .44) / 2, b) ||
                      box(s.cabinX(), (h + t) / 2, 0, s.cabin(), (t - h) / 2, s.width()) ||
                      box(s.cabinX(), t, 0, s.cabin() + .34, .105, s.width() + .28);
            if (!touched && !s.launch()) {
                double r = z / (.96 * s.width());
                double rise = s.crown() * (1. - r * r);
                if (rise > 0)
                    touched = box(s.cabinX(), t + .105 + rise * .5, 0, s.cabin(), rise * .5, s.width() * .96);
            } else if (!touched) {
                touched = box(s.cabinX() - 1.6, t + .235, 0, 1.25, .18, 1.22) ||
                          d.capsule({s.cabinX(), t, 0}, {s.cabinX(), t + 1.4, 0}, .051);
            }
            const double dx = s.bridge, z0 = s.entry(), z1 = s.reach();
            if (!touched && z >= z0 - .35 && z <= z1 + .35) {
                double y = h + .04 + (s.quay() - h) * glm::clamp((z - z0) / (z1 - z0), 0., 1.);
                touched = box(dx, y - .075, (z0 + z1) * .5, .87, .085, (z1 - z0) * .5);
                for (double side : {-.79, .79}) {
                    if (touched)
                        break;
                    touched = d.capsule({dx + side, h + 1.01, z0}, {dx + side, s.quay() + 1.01, z1}, .041) ||
                              box(dx + side, y + .42, (z0 + z1) * .5, .033, .44, (z1 - z0) * .5);
                }
            }
            if (!touched && z > w - .68 && x > .57 * a && z < z1 + 1.) {
                float side = d.point.x > 0 ? 1.f : -1.f;
                V boll(s.bollard(side));
                touched = d.capsule(boll, boll + up * .385, .161);
                for (int j = 0; !touched && j < 8; ++j)
                    touched = d.capsule(V(s.rope(side, .125f * j)), V(s.rope(side, .125f * (j + 1))), .043);
            }
            if (!touched && x < a + .28) {
                bool opening = z > 0 && abs(d.point.x - dx) < .92;
                if (!opening)
                    touched = box(0, h + .5, copysign(b - .14, z), a, .53, .045);
                if (!touched)
                    touched = box(copysign(a - .1, d.point.x), h + .5, 0, .048, .53, w * .38);
            }
        }
        if (!touched && !s.kiosk() && !s.launch() && d.point.y>h-.4 && d.point.y<h+2.35) {
            unsigned id=unsigned(&s-sites.data());
            if(concert(id)){
                // Same deck coordinates as the keyboard, monitors and stand.
                touched=box(stageX,h+.91,stageZ-.452,.694,.091,.239)
                         ||box(stageX,h+2.218,stageZ+.473,1.25,.186,.048);
                for(double sign:{-1.,1.}){
                    touched=touched||box(stageX+sign*.927,h+.389,stageZ-.35,.147,.374,.157)
                                   ||box(stageX+sign*.512,h+.42,stageZ-.45,.04,.42,.18)
                                   ||box(stageX+sign*1.202,h+1.034,stageZ+.473,.032,1.034,.032);
                }
            }
            if(!touched && (concert(id) ? std::abs(d.point.x-stageX)<1.4 && std::abs(z-stageZ)<1.45
                                       : d.point.x>5.8 && d.point.x<13.2 && std::abs(z)<1.85)){
                Crew crew(id,s.deck,seconds);
                if(crew.hit(d))return {"Impact avec un membre de l’équipage",basis*d.normal,basis*V(crew.velocity)};
            }
        }
        if (touched)
            return {s.kiosk() ? "Impact sur la terrasse" : "Impact avec un bateau amarré", basis * d.normal};
    }
    return {};
}
} // namespace ik::quais_ports
