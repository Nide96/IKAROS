#include "gpu/temporal.hpp"

using namespace ik;
using namespace ik::gpu;
using Frame = TemporalHistory::Frame;

static void check(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}

static Frame pose(const Pilot &p) {
    return {p.vpReverse(1.6f), p.eye,     p.dir,  p.vertical,  p.sceneTime(), p.fov,     p.lighting,
            p.weather,         p.f.paris, p.demo, p.f.crashed, p.christmas,   p.viewId()};
}

static void reprojection() {
    Pilot p(true, 16, true, true);
    p.route(2.);
    auto a = pose(p);
    p.route(2.016);
    p.fov += .8f;
    auto b = pose(p);
    TemporalHistory h;
    h.advance(a);
    check(!h.reuse && !h.accumulated, "Aucun historique à la première image");
    h.advance(b);
    check(h.reuse && h.accumulated == 1, "Historique perdu en vol sur Rivoli");
    unsigned index = h.write;
    h.advance(b);
    check(h.write == index && h.accumulated == 1, "L'historique dérive en pause");

    auto paused = h;
    Frame winter = b;
    winter.christmas = !b.christmas;
    paused.advance(winter);
    check(!paused.reuse, "F6 conserve les anciennes illuminations en pause");
    for (int view : {0, 2, 4}) {
        auto switched = h;
        Frame cut = b;
        cut.viewId = view;
        switched.advance(cut);
        check(!switched.reuse && switched.current.viewId == view,
              "Une caméra différente réutilise la même image");
    }

    // Compare the shader's clip input against direct projection in the
    // prior camera at several distances, including sub-metre ranges.
    for (float d : {.25f, 4.f, 48.f, 4700.f}) {
        F ray = d * (b.direction + .2f * b.vertical);
        auto now = b.vp * glm::vec4(ray, 0.f);
        auto old = a.vp * glm::vec4(ray + (b.eye - a.eye), 0.f);
        auto got = h.reprojection() * glm::vec4(now.x, now.y, now.w, 1.f);
        check(glm::length(got - old) < 1.e-5f * d, "Erreur de reprojection de caméra");
    }

    auto cut = [&](Frame f) { check(!f.follows(a), "Historique conservé après une coupure"); };
    auto changed = b;
    changed.weather++;
    cut(changed);
    changed = b;
    changed.lighting++;
    cut(changed);
    changed = b;
    changed.demo = false;
    cut(changed);
    changed = b;
    changed.crashed = true;
    cut(changed);
    changed = b;
    changed.vertical *= -1.f;
    cut(changed);
    changed = b;
    changed.time += .3;
    cut(changed);
    check(!a.follows(b), "Retour dans le temps");
    h.invalidate();
    h.advance(a);
    check(!h.reuse && h.accumulated == 1, "Invalidation explicite");
}

static void waterReprojection() {
    // Test sub-metre FPV flight, banking near the horizon and an aircraft
    // looking straight down, including positions far from the map origin.
    Pilot p(false, 0, false, false);
    for (float altitude : {.08f, .8f, 4.f, 44.f})
        for (float roll : {0.f, .78f, 1.57f, 3.14f})
            for (float pitch : {.03f, .57f, 1.57f}) {
                p.eye = F(3540.f, altitude, -2798.f);
                p.dir = F(0.f, -sin(pitch), -cos(pitch));
                p.vertical = F(sin(roll), cos(pitch) * cos(roll), -sin(pitch) * cos(roll));
                TemporalHistory h;
                h.advance(pose(p));
                const auto old = h.current;
                p.eye += F(.008f, .002f, -.012f);
                h.advance(pose(p));
                auto plane = h.waterPlane();
                for (float u : {-.8f, 0.f, .8f})
                    for (float v : {-.8f, 0.f, .8f}) {
                        F ndc(u, v, 1.f);
                        float y = glm::dot(F(plane), ndc);
                        if (y >= -.001f)
                            continue;
                        float distance = plane.w / y;
                        F ray = h.rayBasis() * (ndc * distance);
                        check(abs(p.eye.y + ray.y) < .001f, "Intersection hors du plan de l'eau");
                        auto got = h.reprojection() * glm::vec4(ndc * distance, 1.f);
                        auto ref = old.vp * glm::vec4(ray + (p.eye - old.eye), 0.f);
                        check(glm::length(F2(got) / got.w - F2(ref) / ref.w) < .00001f,
                              "Décalage des reflets reprojetés");
                    }
            }
}

static void vehicleReprojection() {
    // The tags fit between the maximum logarithmic depth and the sky.
    static_assert(VehicleMotion::first + VehicleMotion::count == 255);
    for (int i = 0; i < VehicleMotion::count; ++i)
        for (float brake : {0.f, .16f, .5f, 1.f}) {
            float packed = VehicleMotion::encode(i, brake);
            int tag = int(packed * .5f);
            check(tag == i + 1 && std::abs(packed - 2.f * tag - brake) < 1.e-6f,
                  "Freinage modifié par le numéro de suivi");
        }

    Pilot p(true, 16, true, true);
    p.eye = F(3540.f, 4.f, -2798.f);
    p.dir = -Z;
    p.vertical = U;
    auto a = pose(p);
    a.time = 10.;
    const F center = a.eye - 45.f * Z - 3.f * U;
    a.vehicles.consider(2, 20, center, X, a.eye, a.direction);
    a.vehicles.consider(5, 23, a.eye - 37.f * Z, X, a.eye, a.direction);
    check(a.vehicles.size == 2 && a.vehicles.cars[1].instance == 20, "Ordre des véhicules");
    p.eye += .03f * X;
    auto b = pose(p);
    b.time = a.time + .016;
    auto follow = [&](F pos, F axis, int model = 2) {
        Frame frame = b;
        // Different instance, same car. It has moved from slot 1 to 0.
        frame.vehicles.consider(model, 12, pos, axis, b.eye, b.direction);
        TemporalHistory h;
        h.advance(a);
        h.advance(frame);
        return h;
    };
    auto moving = follow(center + .16f * X, X);
    auto sample = moving.vehicleFlow(1920, 1200)[0];
    check(sample.flow.w > 0.f && sample.flow.w <= 1.f && sample.flow.z == VehicleMotion::first + 1,
          "Véhicule perdu après permutation des instances");
    auto uv = [](const Frame &f, F world) {
        auto clip = f.vp * glm::vec4(world - f.eye, 0.f);
        return F2(.5f) + F2(clip) / clip.w * F2(.5f, -.5f);
    };
    check(glm::distance(F2(sample.bounds) + F2(sample.flow), uv(a, center)) < 1.e-6f && sample.flow.x < 0.f &&
              sample.bounds.z > 0.f,
          "Décalage de la carrosserie reprojetée");
    moving.advance(moving.current);
    check(moving.vehicleFlow(1920, 1200)[0].flow == sample.flow, "Dérive du véhicule en pause");
    check(follow(center, X).vehicleFlow(1920, 1200)[0].flow.x > 0.f,
          "Voiture à l'arrêt, caméra en mouvement");
    auto excluded = [](const TemporalHistory &h) { return h.vehicleFlow(1920, 1200)[0].flow.w == 0.f; };
    check(excluded(follow(center, X, 3)), "Mauvais modèle associé");
    check(excluded(follow(center, Z)), "Virage brutal reprojeté");
    check(excluded(follow(center + 3.f * X, X)), "Téléportation de voiture reprojetée");
    check(excluded(follow(a.eye + Z, X)), "Suivi derrière la caméra");
    a.vehicles.consider(2, 13, center + .08f * X, X, a.eye, a.direction);
    check(excluded(follow(center, X)), "Correspondance ambiguë acceptée");
    --a.vehicles.size;
    b.time = a.time + .09;
    check(excluded(follow(center, X)), "Historique mobile trop ancien");
    b.time = a.time + .016;
    b.viewId = a.viewId == 0 ? 2 : 0;
    check(excluded(follow(center, X)), "Traînée de carrosserie au changement de caméra");
    VehicleMotion many;
    for (unsigned i = 48; i >= 10; --i)
        many.consider(1, i, b.eye - float(i) * Z, X, b.eye, b.direction);
    check(many.size == VehicleMotion::count && many.cars.front().instance == 10 &&
              many.cars.back().instance == 15,
          "Sélection des véhicules proches");
}

int main() {
    vehicleReprojection();
    waterReprojection();
    reprojection();
    for (bool paris : {true, false}) {
        Pilot p(paris, 0, true, false);
        double transition = paris ? 20. : 22.;
        p.route(transition - .01);
        auto before = pose(p);
        p.route(transition);
        check(!pose(p).follows(before), "Traînée lors du changement de quartier");
    }
    for (float d = .038f; d < 5900.f; d *= 1.01f) {
        float alpha = roundf((log2f(d) + 5.f) * 255.f / 18.f) / 255.f;
        check(alpha > 1.f / 255.f && alpha < VehicleMotion::first / 255.f &&
                  fabsf(exp2f(18.f * alpha - 5.f) / d - 1.f) < .025f,
              "Profondeur logarithmique en dehors de la plage de tolérance");
    }
}
