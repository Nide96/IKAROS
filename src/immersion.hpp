#pragma once
#include "sim.hpp"
namespace ik {
// Le journal s'arrête au contact. La suite, déterministe, peut être lue
// à n'importe quelle vitesse sans intégrer un pas par image.
struct Immersion {
    static constexpr int ticks = 1056;
    static constexpr double length = ticks * step;
    std::vector<Pose> poses;
    V origin{}, horizontal{};
    double intensity = 0, blades = 0, entry = 0, lens = 0, down = 0, arm = .084;
    bool valid() const { return !poses.empty(); }
    void start(Pose p, V omega, double mass, double arm, double incoming, bool river = false) {
        *this = Immersion{};
        if (!std::isfinite(mass) || mass < .2 || mass > 2 || !std::isfinite(arm) || arm < .065 || arm > .15 ||
            !std::isfinite(glm::length(p.p) + glm::length(p.v) + glm::length(omega) + glm::length(p.q) +
                           incoming) ||
            abs(glm::length(p.q) - 1) > .001 || glm::length(p.v) > 150 || glm::length(omega) > 200 ||
            abs(p.p.y) > .4)
            return;
        this->arm = arm;
        poses.reserve(ticks + 1);
        p.rpm = clamp(incoming, 0., 50000.);
        poses.push_back(p);
        down = max(0., -p.v.y);
        horizontal = V(p.v.x, 0, p.v.z);
        double speed = horiz(horizontal);
        blades = sat(incoming / 15000.);
        intensity = sat((std::hypot(down, .31 * speed) * sqrt(mass / .665) + .82 * blades) / 7.6);
        V low = lowerPoint(p.q, arm);
        origin =
            V(p.p.x, 0, p.p.z) + V(low.x, 0, low.z) * sm(.08, .55, glm::length(glm::cross(p.q * up, up)));
        // Aire de traînée Cd.A en m², volume déplacé en m³, profondeur de mouillage en m.
        struct Part {
            V off, area;
            double volume, half;
        };
        std::array<Part, 11> parts;
        for (int i = 0; i < 4; i++) {
            double x = (i == 0 || i == 3) ? -arm : arm, z = i < 2 ? -arm : arm;
            parts[i] = {{x, -.045, z}, {.00031, .000095, .00031}, .000003, .034};
            parts[i + 4] = {{x, .006, z}, {.00072, .0023, .00072}, .000022, .019};
        }
        parts[8] = {{0, -.006, .002}, {.0042, .012, .0027}, .000127, .024};
        parts[9] = {{0, .039, .008}, {.0028, .0046, .0019}, .000141, .020};
        parts[10] = {{0, .001, -.078}, {.0013, .0017, .0013}, .000042, .021};
        const V inertia = V(.00275, .00465, .00286) * (mass / .665) * sq(arm / .084);
        // Le châssis ouvert prend l'eau. Le volume d'air piégé décroît.
        const double buoyancy = min(1., mass * .8 / .41);
        double bottom = river ? -3. : min(-.03, height(p.p.x, p.p.z));
        lens = length;
        bool splashed = false;
        for (int j = 0; j < ticks; j++) {
            // Un point ne doit pas traverser toute la section mouillée en un seul pas.
            double vmax = glm::length(p.v) + 1.55 * arm * glm::length(omega);
            int steps = clamp(int(ceil(vmax * step / .012)), 1, 48);
            double dt = step / steps;
            for (int k = 0; k < steps; k++) {
                double t = j * step + k * dt;
                if (!splashed && p.p.y < .024) {
                    entry = t;
                    splashed = true;
                }
                if (lens == length && (p.p + p.q * V(0, .012, -.101)).y <= 0.)
                    lens = t;
                Q inv = glm::conjugate(p.q);
                V vel = inv * p.v, vertical = inv * up;
                V drag(0), resist(0), torque(0);
                double displaced = 0;
                for (const auto &part : parts) {
                    V off = part.off;
                    double y = p.p.y + glm::dot(off, vertical);
                    double wet = sm(-part.half, part.half, -y);
                    if (wet == 0)
                        continue;
                    double volume = part.volume * wet * buoyancy;
                    displaced += volume;
                    V local = vel + glm::cross(omega, off);
                    V load = -499. * wet * part.area * glm::abs(local) * local;
                    drag += load;
                    resist += glm::cross(off, load);
                    torque += glm::cross(off, vertical) * (998. * gravity * volume);
                }
                // La traînée doit dissiper de l'énergie, même pour un châssis léger en piqué.
                // Le long de l'impulsion de freinage, l'énergie cinétique est quadratique.
                // On limite l'impulsion au minimum de cette parabole.
                double power = -glm::dot(drag, vel) - glm::dot(resist, omega);
                double slope = glm::dot(drag, drag) / mass + glm::dot(resist, resist / inertia);
                double brake = clamp(power / max(1e-14, slope * dt), 0., 1.);
                double sub = sat(displaced / .00041);
                double air = .000041 * exp(-t * 3.1) * sub;
                V force = drag * brake + vertical * (gravity * (998. * (displaced + air) - mass));
                torque += resist * brake;
                V dv = p.q * force * (dt / mass);
                p.p += dt * (p.v + dv * .5);
                p.v += dv;
                omega += dt * (torque - glm::cross(omega, inertia * omega)) / inertia;
                omega *= exp(-dt * (.37 + sub * (4.4 + .12 * glm::length(omega))));
                double spin = glm::length(omega);
                if (spin > 1.e-9)
                    p.q = glm::normalize(p.q * glm::angleAxis(spin * dt, omega / spin));
                p.rpm *= exp(-dt * (22. + sub * 94.));
                if (p.p.y < bottom + foot) {
                    p.p.y = bottom + foot;
                    p.v = V(0);
                    omega = V(0);
                }
            }
            poses.push_back(p);
        }
    }
    Pose at(double t) const {
        if (!valid())
            return {};
        double u = clamp(t / step, 0., double(ticks));
        size_t i = min(size_t(u), poses.size() - 2);
        double h = u - i;
        auto &a = poses[i];
        auto &b = poses[i + 1];
        return {glm::mix(a.p, b.p, h), glm::mix(a.v, b.v, h), glm::slerp(a.q, b.q, h),
                std::lerp(a.rpm, b.rpm, h)};
    }
};
struct WaterView {
    const Immersion *event = nullptr;
    double time = 0;
    explicit operator bool() const { return event && event->valid() && time >= 0; }
    double front() const { return time - event->entry; }
    Pose pose() const { return event->at(time); }
};
} // namespace ik
