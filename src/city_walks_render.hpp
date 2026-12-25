#pragma once
#include "city_walks.hpp"
#include "paris_walk.hpp"

namespace ik::city_walks {
using paris_walk::Dress;
using paris_walk::Outfit;

inline void courier(Dress body, const Person &p, F cloth, int detail) {
    // Square thermal pack with reinforced corners, a flap, reflective
    // bands and two padded shoulder straps. Dimensions match contact().
    auto crate = body.local(p.pack());
    glm::mat3 basis(-body.x, body.y, body.z);
    auto box = [&](F center, F size, F colour, float mat = 0.f) {
        body.m.box(crate.at(center), body.size * size, colour, mat, basis);
    };
    box({}, {.402, .441, .269}, cloth);
    if (!detail)
        return;
    box({0, .185, 0}, {.41, .062, .277}, .72f * cloth);
    box({0, .145, 0}, {.408, .016, .275}, ink);
    box({0, -.143, 0}, {.408, .034, .276}, ivory, 4);
    if (detail == 1)
        return;
    box({0, -.210, 0}, {.408, .031, .276}, slate);
    box({0, .212, 0}, {.406, .024, .274}, .91f * cloth);
    for (float a : {-1.f, 1.f}) {
        box({a * .19f, -.013, -.133}, {.022, .396, .017}, ink);
        box({a * .2f, -.013, .12}, {.012, .396, .026}, slate);
        box({a * .111f, .143, -.145}, {.021, .119, .012}, ink);
        box({a * .111f, .128, -.153}, {.028, .037, .008}, chrome, 4);
        body.local(p.hip()).loft({{{a * .154f, .145, .044}, .022, .025, ink},
                                  {{a * .134f, .295, .118}, .027, .023, slate},
                                  {{a * .129f, .441, .139}, .026, .018, ink},
                                  {{a * .121f, .527, .071}, .027, .022, slate},
                                  {{a * .120f, .517, -.14}, .025, .016, ink}},
                                 6, true);
        // A small double chevron on the back of the insulated bag.
        for (float z : {-.040f, .016f})
            crate.panel({0, z + .028f, -.139f}, {a * .088f, z - .013f, -.139f},
                        {a * .088f, z - .041f, -.139f}, {0, z, -.139f}, ivory);
    }
}

inline void shoppingBag(Dress body, const Person &p, int detail) {
    // Keep the handles in the positive-side hand throughout the arm swing.
    auto bag = body.local(p.shoppingBag());
    glm::mat3 basis(-body.x, body.y, body.z);
    constexpr F paper[]{{.79, .58, .34}, {.94, .89, .78}, {.14, .43, .39}, {.66, .22, .17}};
    F tint = paper[p.seed % std::size(paper)];
    body.m.box(bag.at({}), body.size * F(.132, .26, .246), tint, 0, basis);
    F grip = bag.at({-.052, .284, .028});
    for (float a : {-1.f, 1.f}) {
        F hook = bag.at({.048, .128, a * .074f});
        body.m.tubeBetween(hook, grip, .007f * body.size, ivory, detail ? 5 : 3);
        if (detail == 2)
            body.m.tubeBetween(bag.at({-.048, .128, a * .074f}), grip, .006f * body.size, ivory, 5);
    }
    if (detail) {
        body.m.box(bag.at({0, .13, 0}), body.size * F(.109, .004, .224), .29f * tint, 0, basis);
        body.m.box(bag.at({0, -.081, 0}), body.size * F(.134, .019, .248), .68f * tint, 0, basis);
    }
}

inline void camera(Dress body, const Person &p, int detail) {
    if (!detail)
        return;
    F at = p.camera();
    auto lens = body.local(at);
    glm::mat3 basis(-body.x, body.y, body.z);
    body.m.box(lens.at({}), body.size * F(.154, .091, .063), ink, 0, basis);
    auto cylinder = [&](float z, float r, float d, F colour, float mat = 0.f) {
        body.m.tubeBetween(lens.at(F(0, 0, z)), lens.at(F(0, 0, z + d)), r * body.size, colour,
                           detail == 2 ? 10 : 5, mat);
    };
    cylinder(.031, .041, .039, slate);
    if (detail == 1)
        return;
    cylinder(.061, .043, .012, ink);
    cylinder(.073, .035, .005, F(.092, .20, .27), 1);
    body.m.box(lens.at({0, .047, 0}), body.size * F(.063, .033, .062), slate, 0, basis);
    body.m.box(lens.at({.053, .048, .004}), body.size * F(.017, .011, .021), chrome, 4, basis);
    for (float a : {-1.f, 1.f}) {
        F x = p.hip() + F(a * .104f, .525, .152);
        F y = at + F(a * .077f, .024, 0);
        F m = .5f * (x + y) - .093f * p.place.manner.photo * U;
        body.m.tubeBetween(body.at(x), body.at(m), .007f * body.size, ink, 4);
        body.m.tubeBetween(body.at(m), body.at(y), .007f * body.size, ink, 4);
    }
}

inline void runner(Dress body, const Person &p, const Outfit &kit, int detail) {
    if (!detail)
        return;
    auto chest = body.local(p.hip());
    for (float a : {-1.f, 1.f}) {
        chest.panel({a * .015f, .37, .173}, {a * .151f, .427, .144}, {a * .153f, .454, .139},
                    {a * .016f, .397, .181}, ivory, 4);
        chest.panel({a * .008f, .363, -.124}, {a * .117f, .376, -.093}, {a * .122f, .391, -.091},
                    {a * .008f, .38, -.122}, .85f * ivory, 4);
        if (detail == 2) {
            auto l = paris_walk::limbs(a > 0, p.hip(), p.phase(), paris_walk::strideFor(p.seed), p.slope(),
                                       false, p.place.manner);
            F dir = glm::normalize(l.hand - l.elbow);
            body.loft({{l.hand - .076f * dir, .049, .048, kit.accent},
                       {l.hand - .055f * dir, .048, .048, kit.accent}},
                      6, true);
            if (a < 0)
                body.m.box(body.at(l.hand - .063f * dir - .043f * X), body.size * F(.016, .040, .034), ink, 0,
                           glm::mat3(-body.x, body.y, body.z));
        }
    }
}

inline void companion(Mesh &mesh, const Dog &d, unsigned seed, int detail) {
    const F dark(.103, .078, .064), cream(.932, .862, .734);
    constexpr F coats[]{{.72, .408, .182}, {.341, .251, .18}, {.797, .635, .407}, {.473, .278, .154}};
    F fur = coats[unsigned(unit(seed + 39) * 4)], ears = .69f * fur;
    F patch = unit(seed + 43) < .62 ? cream : .84f * fur;
    F harness = unit(seed + 1) < .5 ? F(.86, .206, .078) : F(.069, .504, .584);
    // Apply the same slope used by the collision skeleton to every paw.
    F side = d.side(), forward = d.place.forward;
    Dress body{mesh,
               d.place.point,
               side + U * glm::dot(side, d.place.gradient),
               U,
               forward + U * glm::dot(forward, d.place.gradient),
               d.size};
    int sides = detail == 2 ? 8 : detail ? 6 : 4;
    auto along = body.local({}, X, Z, -U);
    along.loft({{{0, -.303, -.39}, .071, .091, ears},
                {{0, -.198, -.398}, .132, .144, fur},
                {{0, -.055, -.408}, .119, .114, fur},
                {{0, .137, -.39}, .136, .16, fur},
                {{0, .242, -.395}, .10, .118, patch}},
               sides);
    // Arching tail, two-tone chest, ears and a tapered muzzle. The skull
    // follows the nose all the way down when the walker pauses.
    F root(0, .438, -.218);
    body.loft({{root, .049, .052, fur},
               {glm::mix(root, d.tail, .54f) + F(0, .055, 0), .044, .045, fur},
               {d.tail, .019, .018, patch}},
              detail ? 6 : 3, true);
    F nose = glm::normalize(d.muzzle - d.collar), x = glm::normalize(glm::cross(U, nose));
    F up = glm::cross(nose, x);
    F base(0, .378, .15);
    body.loft({{base, .115, .118, patch},
               {d.collar, .088, .096, fur},
               {d.collar + .089f * nose, .075, .077, patch}},
              sides, true);
    auto face = body.local(d.collar, x, up, nose);
    auto skull = face.local({}, X, Z, -U);
    float snout = glm::distance(d.muzzle, d.collar);
    skull.loft({{{0, .031, -.018}, .068, .064, fur},
                {{0, .096, -.029}, .111, .108, fur},
                {{0, .146, -.015}, .094, .088, fur},
                {{0, snout - .035f, .002}, .059, .045, patch},
                {{0, snout, .001}, .042, .037, dark}},
               sides);
    if (detail) {
        body.loft(
            {{d.collar - .028f * nose, .107, .099, harness}, {d.collar + .005f * nose, .106, .10, harness}},
            sides, true);
        along.loft({{{0, .086, -.391}, .141, .163, harness}, {{0, .120, -.393}, .144, .165, harness}}, sides);
        for (float a : {-1.f, 1.f}) {
            float flick = .008f * d.wag * a;
            face.loft({{{a * .109f, -.071f + flick, .065}, .020, .029, ears},
                       {{a * .114f, -.004f + flick, .081}, .036, .053, ears},
                       {{a * .084f, .102, .049}, .036, .046, ears}},
                      6);
            if (detail == 2) {
                F eye(a * .063f, .056f, .162f);
                face.loft({{eye - .014f * U, .009, .009, dark},
                           {eye, .017, .016, ink},
                           {eye + .014f * U, .008, .01, dark}},
                          6);
                face.panel(eye + F(-.005, .002, .016), eye + F(0, .002, .016), eye + F(0, .008, .016),
                           eye + F(-.005, .008, .016), ivory);
                face.panel({0, -.018, snout + .001f}, {a * .043f, -.021f, snout - .004f},
                           {a * .065f, -.011f, .151f}, {0, -.008f, snout + .001f}, dark);
            }
        }
        skull.loft({{{0, snout - .025f, 0}, .046, .029, dark}, {{0, snout + .008f, -.009}, .033, .02, ink}},
                   6);
    }
    for (int j = 0; j < 4; ++j) {
        auto paw = d.paws[j];
        body.loft({{d.socket[j], .057, .069, fur}, {d.knee[j], .04, .042, fur}, {paw, .029, .030, patch}},
                  detail ? 6 : 3, true);
        if (detail)
            body.loft(
                {{paw - .029f * U + .008f * Z, .037, .060, patch}, {paw + .022f * U, .033, .047, patch}}, 6);
    }
    if (detail)
        for (int i = 1; i < 4; i++)
            mesh.tubeBetween(d.lead[i - 1], d.lead[i], .006f, harness, 4);
    else
        mesh.tubeBetween(d.lead[0], d.lead[3], .008f, harness, 3);
    unsigned start = mesh.v.size();
    for (int i = 0; i < 8; i++) {
        F point = radial(float(i * pi / 4)) * F(.163, 0, .353) + .019f * U;
        mesh.add(body.at(point), U, F(.032, .039, .042), 5);
        if (i >= 2)
            mesh.face(start, start + i - 1, start + i);
    }
}

inline Outfit sportswear(const Course &course, const Person &p, int weather) {
    // At most eight joggers per course. Different colours and cuts are
    // assigned without replacement, even when two meet on the return.
    constexpr F sport[]{{.88, .16, .14},    {.968, .621, .086}, {.18, .37, .681},   {.452, .198, .473},
                        {.047, .611, .561}, {.928, .379, .189}, {.796, .264, .441}, {.32, .56, .214}};
    unsigned colour = (p.order + course.first) % std::size(sport);
    Outfit kit(p.seed, weather, false);
    kit.coat = sport[colour];
    kit.jeans = glm::mix(kit.jeans, ink, .68f);
    kit.shoe = glm::mix(ivory, kit.coat, colour % 2 ? .14f : .52f);
    kit.accent = glm::mix(kit.coat, ivory, .48f);
    kit.fit = .852f + .081f * float(unit(p.seed + 59));
    kit.hem = -.059f;
    kit.style = weather == 0 && colour % 4 < 2 ? Outfit::Jersey : Outfit::Hood;
    kit.shorts = weather == 0 && (colour % 4 == 1 || colour % 4 == 2);
    kit.cap = weather == 2 || colour % 3 == 0;
    kit.scarf = false;
    return kit;
}

inline void draw(Mesh &mesh, const Course &course, const Person &person, int weather, int detail) {
    unsigned seed = person.seed;
    const auto &p = person.place;
    const auto &m = p.manner;
    float scale = person.scale();
    Outfit suit =
        person.role == Role::Runner ? sportswear(course, person, weather) : Outfit(seed, weather, m.seated);
    bool umbrella = paris_walk::hasUmbrella(seed, weather, person.stowUmbrella());
    F bag = unit(seed + 4) < .5 ? F(.087, .538, .52) : F(.927, .306, .092);
    if (person.role == Role::Courier) {
        suit.coat = glm::mix(suit.coat, ink, .63f);
        suit.jeans = slate;
        suit.style = Outfit::Field;
        suit.hem = -.084f;
        suit.scarf = false;
        suit.cap = true;
        suit.accent = bag;
    } else if (person.role == Role::Guide) {
        suit.scarf = true;
        suit.accent = F(.88, .365, .071);
    } else if (person.role == Role::Camera) {
        suit.scarf = false;
    } else if (person.role == Role::Youth) {
        suit.style = Outfit::Hood;
        suit.hem = -.061f;
        suit.cap = !weather;
        suit.coat = glm::mix(suit.coat, F(.99, .56, .09), .38f);
        suit.shoe = ivory;
    }
    paris_walk::Figure figure{mesh, p.point, person.side(), p.forward, p.gradient, scale, detail};
    figure.shadow();
    Dress body{mesh, p.point, person.side(), U, p.forward, scale};
    F hand = body.draw(seed, suit, person.hip(), person.phase(), paris_walk::strideFor(seed), person.slope(),
                       umbrella, weather, m, detail);
    if (umbrella)
        figure.canopy(hand, suit.accent);
    if (person.carriesBag)
        shoppingBag(body, person, detail);
    switch (person.role) {
    case Role::Runner:
        runner(body, person, suit, detail);
        break;
    case Role::Courier:
        courier(body, person, bag, detail);
        break;
    case Role::Camera:
        camera(body, person, detail);
        break;
    case Role::Owner:
        companion(mesh, dog(course, person), seed, detail);
        break;
    default:
        break;
    }
}
inline unsigned append(Mesh &mesh, bool paris, F eye, F view, double seconds, int weather, int quality,
                       int light, bool variable, const Aircraft &drone, ActorRange routes = {}) {
    unsigned count = 0;
    visit(
        paris, eye, seconds, range(quality), weather, light, variable, drone,
        [&](const Course &c, const Person &p) {
            F v = p.place.point - eye;
            float d2 = glm::dot(v, v);
            if (v.x * view.x + v.z * view.z < -10.f - .7f * sqrtf(d2))
                return;
            // Stay inside both the angle and the opaque range of the bench.
            if (p.role == Role::Rest &&
                (d2 > sq(seatedRange) || glm::dot(v, view) < -.72f * sqrtf(d2) - 3.8f))
                return;
            int detail = paris_walk::figureDetail(quality, d2);
            draw(mesh, c, p, weather, detail);
            ++count;
        },
        routes);
    return count;
}
} // namespace ik::city_walks
