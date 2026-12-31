#pragma once
#include "mesh.hpp"
#include "street_motion.hpp"

namespace ik::paris_walk {
// The same choices are used at every distance. The geometry can simplify
// without changing the owner of the jacket, hair colour or bag.
struct Outfit {
    F coat, jeans, skin, hair, accent, shoe;
    float fit, hem;
    bool bag, cap, scarf;
    enum Style { Trench, Hood, Blazer, Field, Jersey } style;
    bool shorts = false;
    Outfit(unsigned seed, int weather, bool seated) {
        constexpr F jackets[]{{.09, .18, .27}, {.76, .29, .145}, {.23, .33, .31}, {.81, .68, .49},
                              {.24, .27, .39}, {.18, .42, .52},  {.45, .14, .18}, {.22, .21, .23},
                              {.78, .53, .17}, {.57, .49, .42},  {.80, .77, .71}, {.26, .34, .23}};
        constexpr F trousers[]{
            {.10, .14, .20}, {.18, .25, .35}, {.23, .22, .21}, {.35, .38, .42}, {.46, .39, .31}};
        constexpr F tones[]{
            {.84, .59, .42}, {.48, .29, .20}, {.73, .46, .32}, {.92, .70, .54}, {.34, .20, .14}};
        constexpr F colours[]{
            {.18, .13, .10}, {.12, .09, .08}, {.71, .56, .35}, {.38, .22, .13}, {.56, .54, .50}};
        // The seeds of adjacent companions have opposite parity.
        coat = jackets[2 * unsigned(unit(seed + 1) * 6) + (seed & 1u)];
        jeans = trousers[unsigned(unit(seed + 2) * 5)];
        skin = tones[unsigned(unit(seed + 3) * 5)];
        hair = colours[unsigned(unit(seed + 4) * 5)];
        bag = !seated && unit(seed + 6) < .39;
        cap = weather == 2 || unit(seed + 7) < .18;
        accent = jackets[unsigned(unit(seed + 8) * 12)];
        shoe = unit(seed + 9) < .48 ? F(.81, .8, .76) : F(.12, .115, .115);
        bool longCoat = !seated && unit(seed + 10) < (weather == 2 ? .59 : .25);
        style = longCoat ? Trench : Style(1 + unsigned(unit(seed + 100) * 3));
        scarf = weather == 2 || (cap && longCoat) || unit(seed + 11) < .39;
        fit = .91f + .16f * float(unit(seed + 101));
        hem = longCoat ? -.20f : -.088f;
    }
};

// All measurements are in body space, even for the eyes, and rounded to
// world coordinates once. The distant models share the same local frames.
struct Dress {
    Mesh &m;
    F origin, x, y, z;
    float size;
    F axis(F v) const { return x * v.x + y * v.y + z * v.z; }
    F at(F v) const { return origin + size * axis(v); }
    Dress local(F p, F r = X, F u = U, F f = Z) const { return {m, at(p), axis(r), axis(u), axis(f), size}; }
    void panel(F a, F b, F c, F d, F tint, float material = 0) {
        // A blink or a zip is only millimetres wide. Compute the normal
        // before adding the map origin so poses stay stable across town.
        F normal = glm::normalize(glm::cross(axis(b - a), axis(c - a)));
        unsigned i = m.add(at(a), normal, tint, material);
        m.add(at(b), normal, tint, material);
        m.add(at(c), normal, tint, material);
        m.add(at(d), normal, tint, material);
        m.face(i, i + 1, i + 2);
        m.face(i, i + 2, i + 3);
    }

    struct Cut {
        F p;
        float width, depth;
        F tint;
    };

    // Emit one continuous skin through bent joints. Each section is
    // perpendicular to the bisector of the adjacent bones. At rest or
    // during a step the knee and the elbow share the same seam.
    void loft(std::initializer_list<Cut> cuts, int sides = 8, bool bend = false) {
        constexpr float a = .9659258f, b = .8660254f, c = .7071068f, d = .2588190f;
        constexpr F2 ring[]{{1, 0},    {a, d},   {b, .5},  {c, c},  {.5, b},  {d, a},   {0, 1},    {-d, a},
                            {-.5, b},  {-c, c},  {-b, .5}, {-a, d}, {-1, 0},  {-a, -d}, {-b, -.5}, {-c, -c},
                            {-.5, -b}, {-d, -a}, {0, -1},  {d, -a}, {.5, -b}, {c, -c},  {b, -.5},  {a, -d}};
        unsigned start = m.v.size();
        for (auto k = cuts.begin(); k != cuts.end(); ++k) {
            const Cut &prev = k == cuts.begin() ? *k : k[-1];
            const Cut &next = k + 1 == cuts.end() ? *k : k[1];
            F along = U, front = Z, side = X;
            if (bend) {
                along = glm::normalize(next.p - prev.p);
                front = glm::normalize(glm::cross(X, along));
                side = glm::cross(along, front);
            }
            float distance = glm::dot(next.p - prev.p, along);
            float dw = (prev.width - next.width) / distance, dd = (prev.depth - next.depth) / distance;
            for (int j = 0; j < sides; ++j) {
                // Keep the triangular section symmetric left to right.
                F2 uv = ring[j * (24 / sides) + (sides == 3 ? 6 : 0)];
                F pos = k->p + side * (uv.x * k->width) + front * (uv.y * k->depth);
                float aspect = k->width / k->depth;
                F normal = uv.x * side + uv.y * aspect * front +
                           (dw * uv.x * uv.x + dd * aspect * uv.y * uv.y) * along;
                m.add(at(pos), glm::normalize(axis(normal)), k->tint);
            }
            if (k != cuts.begin()) {
                unsigned i = m.v.size() - 2 * sides;
                for (int j = 0; j < sides; ++j) {
                    unsigned l = i + j, r = i + (j + 1) % sides;
                    m.face(l, r, r + sides);
                    m.face(l, r + sides, l + sides);
                }
            }
        }
        unsigned end = m.v.size() - sides;
        for (int j = 2; j < sides; ++j) {
            m.face(start, start + j, start + j - 1);
            m.face(end, end + j - 1, end + j);
        }
    }

    void face(unsigned seed, const Outfit &s, Manner pose, float sway) {
        F skin = s.skin, shade = skin * F(.81, .72, .69), hair = s.hair;
        bool beard = unit(seed + 104) < .22;
        F jaw = beard ? glm::mix(skin, hair, .75f) : shade;
        // Change the silhouette below the eyes, preserving the lip / cup contact.
        float chin = float(unit(seed + 108)) - .5f;
        float cheek = float(unit(seed + 109)) - .5f;
        unsigned base = m.v.size();
        loft({{{0, -.112f - .009f * chin, .034}, .034f + .022f * chin, .043, jaw},
              {{0, -.093, .018}, .061f + .017f * chin, .073, beard ? jaw : skin},
              {{0, -.060, .008}, .076f + .012f * chin, .088, beard ? glm::mix(jaw, skin, .57f) : skin},
              {{0, -.042, .006}, .081f + .011f * cheek, .093, skin},
              {{0, -.023, .006}, .086f + .009f * cheek, .096, skin},
              {{0, -.001, .005}, .084, .092, .89f * skin},
              {{0, .021, .004}, .086, .096, skin},
              {{0, .060, 0}, .082, .087, skin},
              {{0, .093, -.012}, .063, .063, shade}},
             12);
        // Warm cheekbones, hollow temples and a softer shadow under the eyes.
        // Ring index 3 looks forward. Reuse the cheek vertices on either side.
        for (int side : {-1, 1}) {
            unsigned front = base + 3;
            m.v[front + 3 * 12 + side].c *= F(1.02, .958, .952);
            m.v[front + 4 * 12 + side].c *= F(1.045, .957, .936);
            m.v[front + 5 * 12 + side].c *= F(.96, .918, .902);
            m.v[front + 5 * 12 + 2 * side].c *= .91f;
        }
        // Blend the root into the brow. The lower wings turn back towards
        // the cheeks instead of ending in a horizontal ledge in profile.
        float nose = .012f + .005f * float(unit(seed + 110));
        loft({{{0, -.046, .093}, .010, .008, shade},
              {{0, -.041, .095}, .015, .014, .86f * skin},
              {{0, -.037, .099}, nose, .017, .94f * skin},
              {{0, -.032, .103}, .011, .015, 1.025f * skin},
              {{0, -.025, .100}, .010, .014, skin},
              {{0, -.009, .094}, .009, .011, skin},
              {{0, .012, .089}, .013, .010, skin}},
             8);
        // Brief, asynchronous blinks. Keep pupils and eyelids within the
        // skin plane, including during a reaction to the aircraft.
        double t = pose.seconds * (.20 + .143 * unit(seed + 105)) + unit(seed + 106);
        float open = .08f + .92f * float(sm(.004, .027, std::abs(t - std::round(t))));
        bool glasses = unit(seed + 103) < .23;
        float expression = (pose.phone ? 0.f : pose.gesture) * (.5f + .5f * pose.emphasis);
        // The gaze settles after a blink. Fade small eye movements while tracking
        // a phone, a companion or the aircraft. Both irises move together.
        float focus = std::clamp(std::abs(pose.gaze) + pose.photo + pose.sip +
                                     (pose.phone ? pose.gesture : 0.f), 0.f, 1.f);
        double cycle = t - std::floor(t);
        float glance = float(sm(.06, .12, cycle) - sm(.25, .31, cycle));
        float shift = .005f * std::clamp(pose.gaze, -1.f, 1.f) +
                      (1.f - focus) * glance * (.006f * float(unit(seed + 111)) - .003f);
        float arch = .005f * float(unit(seed + 112));
        F dark = glm::mix(hair, ink, .6f);
        for (float a : {-1.f, 1.f}) {
            F ear(a * .082f, -.022f, .001f);
            loft({{ear - .029f * U + .008f * Z, .006, .008, shade},
                  {ear - .018f * U + .004f * Z, .010, .012, skin},
                  {ear, .013, .016, skin},
                  {ear + .020f * U - .006f * Z, .014, .016, skin},
                  {ear + .029f * U - .009f * Z, .008, .010, skin}},
                 6);
            // A narrow lock in front of the ear breaks up the helmet-like
            // silhouette. It follows the head, not the torso animation.
            float tip = -.008f - .023f * float(unit(seed + 117));
            loft({{{a * .079f, tip, .031f}, .004, .008, .72f * hair},
                  {{a * .079f, .010f, .030f}, .008, .016, .88f * hair},
                  {{a * .075f, .034f, .024f}, .012, .035, hair},
                  {{a * .065f, .060f, .016f}, .011, .033, hair}},
                 6);
            auto eye = [a](float w, float h, float inset = 0.f) {
                return F(a * w, h, .102f - w * .30f + inset);
            };
            float h = open * (.0054f - .0017f * pose.flinch - .0006f * expression);
            float pupil = .033f + a * shift;
            // The lid and iris share one blink envelope. Recess the socket,
            // keep the lash line smooth, and cap contrast below a pixel.
            panel(eye(.018, 0), eye(.033, -h), eye(.048, .0005), eye(.033, h), .83f * ivory);
            panel(eye(pupil - .004f, -.72f * h, .0015), eye(pupil + .004f, -.72f * h, .0015),
                  eye(pupil + .005f, .9f * h, .0015), eye(pupil - .005f, .9f * h, .0015), dark * .53f);
            panel(eye(.017, 0, .0026), eye(.028, h, .0026), eye(.028, h + .002f, .0026),
                  eye(.017, .0018, .0026), dark);
            panel(eye(.028, h, .0026), eye(.039, .96f * h, .0026),
                  eye(.039, .96f * h + .002f, .0026), eye(.028, h + .002f, .0026), dark);
            panel(eye(.039, .96f * h, .0026), eye(.049, .0003, .0026), eye(.049, .0021, .0026),
                  eye(.039, .96f * h + .002f, .0026), dark);
            float brow = .014f + expression * .004f + .003f * pose.flinch;
            float peak = brow + .002f + .61f * arch;
            panel(eye(.015, brow, .002), eye(.038, peak, .002), eye(.038, peak + .004f, .002),
                  eye(.019, brow + .005f, .002), dark);
            panel(eye(.038, peak, .002), eye(.053, brow - .002f, .002), eye(.050, brow + .001f, .002),
                  eye(.038, peak + .004f, .002), dark);
            if (glasses) {
                // Slim tortoiseshell frames conform to the temple.
                F frame = glm::mix(ink, F(.43, .27, .15), .41f);
                constexpr F2 rim[]{{.009, .008},  {.019, .013},  {.050, .013},  {.061, .007},
                                   {.056, -.011}, {.045, -.017}, {.022, -.017}, {.011, -.011}};
                for (int j = 0; j < 8; ++j) {
                    auto point = [&](int i, float r) {
                        F2 p = glm::mix(F2(.034, -.001), rim[i % 8], r);
                        return eye(p.x, p.y, .010);
                    };
                    panel(point(j, 1), point(j + 1, 1), point(j + 1, .84), point(j, .84), frame);
                }
                panel(eye(.058, .006, .010), {a * .092f, .003f, .003f}, {a * .092f, .009f, .005f},
                      eye(.059, .011, .010), frame);
            }
        }
        if (glasses)
            panel({-.012, .005, .111}, {.012, .005, .111}, {.012, .011, .111}, {-.012, .011, .111}, ink);
        float smile = .004f + .006f * expression - pose.flinch * .009f;
        for (float side : {-1.f, 1.f}) {
            panel({0, -.074f, .098f}, {side * .024f, -.072f + smile, .091f},
                  {side * .015f, -.068f + .35f * smile, .095f}, {0, -.067f, .098f}, skin * F(.73, .40, .37));
            panel({0, -.071f - .005f * expression, .099f}, {side * .016f, -.070f + .5f * smile, .095f},
                  {side * .024f, -.072f + smile, .092f}, {0, -.069f, .100f}, skin * F(.37, .21, .23));
        }

        if (s.cap) {
            loft({{{0, -.072, -.056}, .072, .053, .71f * hair},
                  {{0, .020, -.022}, .092, .086, hair},
                  {{0, .049, -.009}, .086, .092, hair}});
            loft({{{0, .021, 0}, .097, .108, .62f * s.accent},
                  {{0, .025, 0}, .101, .113, .94f * s.accent},
                  {{0, .034, 0}, .102, .113, s.accent},
                  {{0, .043, 0}, .101, .112, .96f * s.accent},
                  {{0, .049, 0}, .101, .111, glm::mix(s.accent, s.coat, .56f)},
                  {{0, .054, 0}, .096, .106, .70f * s.accent},
                  {{0, .103, -.012}, .082, .090, s.accent},
                  {{.011, .133, -.023}, .047, .060, s.accent},
                  {{.016, .140, -.028}, .018, .027, .91f * s.accent}},
                 12);
        } else {
            // A swept crown, then a short cut, bob or tied hair.
            float part = unit(seed + 113) < .5 ? -1.f : 1.f;
            float lift = .017f * float(unit(seed + 114));
            loft({{{0, .029f + lift, -.005}, .090, .104, .74f * hair},
                  {{part * .004f, .049f + .5f * lift, -.005}, .095, .110, .94f * hair},
                  {{part * .008f, .061, -.006}, .093, .113, hair},
                  {{part * .012f, .096f + lift, -.010}, .078, .084, 1.08f * hair},
                  {{part * .010f, .116f + lift, -.015}, .042, .045, hair}},
                 12);
            // Follow the sweep across the forehead instead of a straight
            // horizontal edge over both temples.
            loft({{{part * .067f, .014f + lift, .058}, .007, .011, .72f * hair},
                  {{part * .056f, .038f + lift, .071}, .022, .021, .93f * hair},
                  {{part * .034f, .062f + .5f * lift, .079}, .038, .025, 1.06f * hair},
                  {{part * .009f, .091f + .5f * lift, .054}, .040, .028, hair}},
                 8);
            bool longHair = unit(seed + 12) < .44;
            float drop = longHair ? -.138f - .057f * float(unit(seed + 115)) : -.072f;
            loft({{{longHair ? .012f * sway : 0.f, drop, -.077}, longHair ? .105f : .07f, .041, .72f * hair},
                  {{0, -.016, -.053}, .094, .067, hair},
                  {{0, .077, -.036}, .089, .071, hair}});
            if (!longHair && unit(seed + 107) < .3)
                loft({{{0, .022, -.122}, .028, .024, hair},
                      {{0, .076, -.121}, .051, .045, 1.06f * hair},
                      {{0, .117, -.115}, .024, .027, hair}});
        }
    }

    void jacket(unsigned seed, const Outfit &s, Manner pose, float sway) {
        F cloth = s.coat;
        // Contrast yoke on some casual jackets. Keep the primary colour at
        // the chest so the outfit still matches both simplified meshes.
        bool contrast = (s.style == Outfit::Field || s.style == Outfit::Hood) && unit(seed + 116) < .54;
        F shoulder = contrast ? glm::mix(cloth, s.accent, .62f) : cloth;
        F lining = glm::mix(cloth, s.accent, .34f);
        float w = s.fit;
        float chest = .439f + .005f * pose.breath;
        float hem = s.hem, length = s.style == Outfit::Trench ? .240f : .171f;
        float flutter = pose.moving * .011f * pose.emphasis;
        // A long coat, a zipped jacket, a blazer or a field jacket.
        // Match the neck and collar to the breathing channel of the rig.
        float drift = (s.style == Outfit::Trench ? .019f : .007f) * sway;
        loft({{{drift, hem, .025f + flutter}, .218f * w, length, .66f * cloth},
              {{drift, hem + .023f, .025f + flutter}, .225f * w, length, cloth},
              {{0, .039, .011}, .199f * w, .152, cloth},
              {{0, .142, .009}, .175f * w, .134, .87f * cloth},
              {{0, .179, .012}, .173f * w, .132, cloth},
              {{0, .286, .018}, .186f * w, .138, cloth},
              {{0, chest, .038}, .213f * w, .143, 1.04f * cloth},
              {{0, chest + .063f, .045}, .207f * w, .117, shoulder},
              {{0, chest + .090f, .048}, .161f * w, .102, .97f * shoulder},
              {{0, chest + .109f, .052}, .096f * w, .084, .73f * cloth}},
             12);
        F neck = headAt(F(0), pose);
        loft({{{0, .481, .042}, .071, .073, .64f * s.skin},
              {neck - .115f * U, .065, .060, .82f * s.skin},
              {neck - .074f * U, .063, .054, s.skin}});
        F trim = glm::mix(.42f * cloth, ink, .24f);
        bool lapel = s.style == Outfit::Blazer || s.style == Outfit::Trench;
        if (lapel) {
            // Shirt and folded lapels. The jacket closes at the waist.
            F knot(0, .271, .162);
            for (float a : {-1.f, 1.f}) {
                F edge(a * .052f, chest, .181f);
                panel(knot, {a * .015f, .319, .170}, edge, {0, chest, .188f}, .80f * ivory);
                panel({0, chest, .188f}, edge, {a * .066f, chest + .097f, .149f}, {0, chest + .097f, .155f},
                      .85f * ivory);
                panel(knot, {a * .116f, chest - .013f, .157f}, {a * .082f, chest, .180f},
                      {a * .037f, chest - .047f, .186f}, 1.20f * cloth);
                panel({a * .036f, chest - .047f, .186f}, {a * .082f, chest, .180f},
                      {a * .104f, chest + .054f, .155f}, {a * .069f, chest + .103f, .150f}, .80f * cloth);
                panel({a * .074f, .101, .144}, {a * .155f, .148, .098}, {a * .150f, .164, .099},
                      {a * .070f, .116, .147}, trim);
            }
            for (float h : {.062f, .154f, .239f}) {
                F button(.018f, h, .155f + (h < .1f ? .010f : 0.f));
                loft({{button - .009f * U, .008, .004, trim},
                      {button, .011, .008, slate},
                      {button + .009f * U, .008, .004, trim}},
                     4);
            }
        } else if (s.style == Outfit::Jersey) {
            loft({{{0, .508, .057}, .116, .106, s.accent},
                  {{0, .545, .064}, .092, .087, s.accent},
                  {{0, .551, .067}, .078, .079, trim}});
        } else {
            auto zip = [&](F a, F b) {
                panel(a - .009f * X, a + .009f * X, b + .009f * X, b - .009f * X, trim);
                panel(a - .002f * X + .002f * Z, a + .002f * X + .002f * Z, b + .002f * X + .002f * Z,
                      b - .002f * X + .002f * Z, chrome);
            };
            F a(0, .042, .167), b(0, .154, .147), c(0, .29, .161), d(0, chest, .185);
            zip({drift, hem, .201f + flutter}, a);
            zip(a, b);
            zip(b, c);
            zip(c, d);
            zip(d, {0, chest + .082f, .167f});
            if (s.style == Outfit::Hood)
                loft({{{0, .362, -.091}, .077, .041, .72f * cloth},
                      {{0, .478, -.047}, .167, .121, shoulder},
                      {{0, .558, -.033}, .15, .095, .64f * lining}});
            else {
                for (float a : {-1.f, 1.f}) {
                    panel({a * .026f, .317, .160}, {a * .146f, .317, .115}, {a * .156f, .398, .129},
                          {a * .030f, .398, .176}, .86f * cloth);
                    panel({a * .022f, .381, .180}, {a * .154f, .381, .132}, {a * .15f, .405, .137},
                          {a * .026f, .405, .183}, 1.13f * cloth);
                }
            }
        }
        if (s.scarf) {
            F c = s.accent;
            loft({{{0, .467, .093}, .111, .103, .58f * c},
                  {{0, .513, .083}, .137, .130, c},
                  {{0, .537, .064}, .128, .128, .81f * c},
                  {{0, .560, .064}, .132, .123, 1.09f * c},
                  {{0, .586, .062}, .094, .109, c}});
            panel({-.062, .305, .178}, {.012, .309, .183}, {.040, .505, .218}, {-.057, .498, .215}, .93f * c);
            panel({-.059, .320, .183}, {.013, .323, .187}, {.014, .338, .191}, {-.058, .335, .188},
                  glm::mix(c, ivory, .52f));
        }
        if (s.bag) {
            F pack = .81f * s.accent;
            loft({{{0, .069, -.143}, .12, .071, .60f * pack},
                  {{0, .131, -.144}, .153, .103, pack},
                  {{0, .359, -.119}, .151, .107, pack},
                  {{0, .483, -.094}, .126, .074, pack}});
            loft({{{0, .104, -.219}, .098, .041, .70f * pack},
                  {{0, .202, -.224}, .114, .049, pack},
                  {{0, .229, -.219}, .106, .037, ink}});
            for (float a : {-1.f, 1.f}) {
                loft({{{a * .159f, .117, .046}, .026, .018, ink},
                      {{a * .142f, .285, .119}, .024, .016, slate},
                      {{a * .133f, .477, .139}, .026, .017, ink},
                      {{a * .127f, .534, .046}, .027, .023, ink}},
                     6);
            }
        }
    }

    static F seam(const Outfit &s, F hip, const Manner &pose) {
        return hip +
               glm::mix(F(0, s.hem + .032f, .024f), F(-.14f * hip.x, .006f, .034f), pose.seatedFraction());
    }

    Dress shoeAt(F f, Manner pose, float phase, F slope) const {
        // Preserve the runner's flight phase. A walker rolls the free sole
        // through the angle sampled alongside the ankle position.
        phase -= floorf(phase);
        float pitch;
        if (pose.running) {
            float lift = clamp((phase - runStance) / (1.f - runStance), 0.f, 1.f);
            float arc = sinf(float(pi) * lift);
            pitch = -.31f * pose.moving * arc * arc * sinf(2.f * float(pi) * lift);
        } else
            pitch = pose.sideOffset != 0.f ? 0.f : pose.moving * gesture::swing(phase).z;
        return local(f, X + slope.x * U, U - pitch * Z, Z + (slope.z + pitch) * U);
    }

    void leg(const Outfit &s, const Limbs &l, Manner pose, float phase, F slope) {
        F t = s.jeans;
        F hip = seam(s, l.socket, pose), k = l.knee, f = l.ankle;
        // Keep a soft crease on either side of the knee and the cuff.
        if (s.shorts) {
            loft({{hip, .066, .068, .68f * t},
                  {glm::mix(hip, k, .31f), .091, .093, t},
                  {glm::mix(hip, k, .56f), .087, .091, t},
                  {glm::mix(hip, k, .61f), .087, .09, s.accent},
                  {glm::mix(hip, k, .62f), .073, .076, .77f * s.skin},
                  {k, .061, .067, s.skin},
                  {glm::mix(k, f, .23f), .062, .069, .91f * s.skin},
                  {glm::mix(k, f, .67f), .047, .049, s.skin},
                  {glm::mix(k, f, .68f), .052, .053, ivory},
                  {f, .046, .047, .88f * ivory}},
                 8, true);
        } else
            loft({{hip, .066, .068, .68f * t},
                  {glm::mix(hip, k, .38f), .085, .087, t},
                  {glm::mix(hip, k, .84f), .070, .072, t},
                  {k, .066, .070, .87f * t},
                  {glm::mix(k, f, .19f), .068, .071, t},
                  {glm::mix(k, f, .70f), .051, .053, t},
                  {glm::mix(k, f, .84f), .055, .054, .78f * t},
                  {glm::mix(k, f, .91f), .054, .058, t},
                  {f - .009f * U, .043, .046, .62f * t}},
                 8, true);
        Dress shoe = shoeAt(f, pose, phase, slope);
        F sole = glm::mix(s.shoe, ivory, .42f);
        shoe.loft({{{0, -.084, .069}, .060, .137, .43f * sole},
                   {{0, -.079, .069}, .064, .142, sole},
                   {{0, -.058, .069}, .064, .142, sole},
                   {{0, -.055, .069}, .063, .139, .78f * s.shoe},
                   {{0, -.026, .061}, .062, .129, s.shoe},
                   {{0, .001, .024}, .055, .086, s.shoe},
                   {{0, .020, 0}, .053, .066, .77f * s.shoe}});
        for (float a : {-1.f, 1.f})
            shoe.panel({a * .049f, -.049f, .140f}, {a * .061f, -.049f, .088f}, {a * .057f, -.014f, .056f},
                       {a * .057f, -.018f, .094f}, sole);
    }

    void cup(int detail) {
        if (detail < 2) {
            loft({{-.046f * U, .035, .035, ivory},
                  {.044f * U, .047, .047, ivory},
                  {.046f * U, .038, .038, F(.34, .14, .05)}},
                 detail ? 6 : 4);
            return;
        }
        F glaze(.96, .935, .87);
        loft({{-.047f * U, .031, .031, .77f * glaze},
              {-.038f * U, .037, .037, glaze},
              {.036f * U, .047, .047, glaze},
              {.046f * U, .047, .047, glaze},
              {.047f * U, .040, .040, F(.34, .14, .05)}},
             12);
        for (float side : {-1.f, 1.f})
            panel(F(.039f, side * .025f, 0), F(.070f, side * .017f, 0), F(.070f, side * .007f, 0),
                  F(.039f, side * .016f, 0), glaze);
    }

    // Small local coordinates keep the fingers attached to the wrist on
    // both platforms. Curl the last two fingers further than the index.
    void relaxedHand(F wrist, F arm, float sign, F skin) {
        const F back = glm::normalize(glm::cross(X, arm));
        auto hand = local(wrist, glm::cross(arm, back), arm, back);
        hand.loft({{{0, -.036, 0}, .029, .030, .66f * skin},
                   {{0, .003, 0}, .025, .033, skin},
                   {{0, .039, 0}, .020, .041, skin},
                   {{0, .060, 0}, .015, .038, .95f * skin}},
                  6);
        for (int i = 0; i < 4; ++i) {
            const float across = .018f * (i - 1.5f);
            constexpr float tip[]{.123f, .128f, .118f, .102f};
            const float curl = -sign * (.020f + .004f * i);
            hand.loft({{{0, .049f, across}, .011, .011, .94f * skin},
                       {{.25f * curl, .58f * tip[i] + .019f, across}, .010, .010, skin},
                       {{curl, tip[i], .94f * across}, .006, .007, .82f * skin}},
                      3);
        }
        hand.loft({{{-.009f * sign, .010f, -.018f}, .015, .014, .81f * skin},
                   {{-.020f * sign, .038f, -.041f}, .013, .013, skin},
                   {{-.027f * sign, .069f, -.046f}, .008, .008, .94f * skin}},
                  4);
    }

    // Orient the screen, thumb and grip as one rigid frame. Turning the
    // phone towards the leg when lowered keeps the edge clear of the cuff.
    void metroPhone(F wrist, const Manner &pose, F skin, bool fine) {
        const float tilt = .44f * pose.gesture;
        const float turn = .83f * (1.f - pose.gesture);
        const F up = cosf(tilt) * U + sinf(tilt) * Z;
        const F rear = cosf(turn) * (cosf(tilt) * Z - sinf(tilt) * U) - sinf(turn) * X;
        const F side = glm::cross(up, rear);
        const F center = wrist + .077f * side - .015f * up;
        const glm::mat3 basis(-axis(side), axis(up), axis(rear));
        m.box(at(center), size * F(.071f, .137f, .014f), ink, 0, basis);
        if (!fine)
            return;
        m.box(at(center - .009f * rear), size * F(.061f, .117f, .005f), F(.23, .51, .59), 1, basis);

        // Fingers reach across the back of the case. The pad of the
        // thumb slides over the glass only while reading.
        auto grip = local(wrist, up, side, -rear);
        grip.loft({{{0, -.028, 0}, .026, .016, .72f * skin},
                   {{0, -.005, 0}, .041, .023, skin},
                   {{0, .015, -.004}, .038, .016, skin}},
                  4);
        for (int i = 0; i < 4; ++i) {
            const float h = .018f * (1.5f - i);
            const float reach = i == 3 ? .066f : .083f;
            grip.loft({{{h, .003, -.010}, .010, .011, .84f * skin},
                       {{h, .042, -.018}, .010, .011, skin},
                       {{h, reach, -.013}, .007, .006, .90f * skin}},
                      4);
        }
        const float scroll = pose.gesture * (.014f + .010f * pose.emphasis);
        grip.loft({{{-.014, 0, .010}, .014, .015, .80f * skin},
                   {{0, .023, .026}, .012, .012, skin},
                   {{scroll, .064f, .019f}, .009, .008, skin}},
                  4);
    }

    void sleeve(const Outfit &s, const Limbs &l, Manner pose, bool rightHand, int weather) {
        F a = l.shoulder, b = l.elbow, c = l.hand;
        F arm = glm::normalize(c - b);
        F fabric = s.coat, cuff = glm::mix(ink, fabric, .68f);
        bool shortSleeve = s.style == Outfit::Jersey;
        F forearm = shortSleeve ? s.skin : fabric;
        if (shortSleeve)
            cuff = s.skin;
        float sign = rightHand ? 1.f : -1.f;
        float half = s.style == Outfit::Blazer ? .057f : .064f;
        loft({{a + .020f * U - .043f * sign * X, .026, .037, fabric},
              {a + .010f * U - .023f * sign * X, .050, .057, fabric},
              {glm::mix(a, b, .086f) - .010f * sign * X, half, half, 1.04f * fabric},
              {glm::mix(a, b, shortSleeve ? .50f : .34f), half, half, fabric},
              {glm::mix(a, b, shortSleeve ? .54f : .78f), .053, .056, .91f * forearm},
              {b, .051, .059, forearm},
              {glm::mix(b, c, .22f), .050, .054, .86f * forearm},
              {glm::mix(b, c, .40f), .051, .054, forearm},
              {c - .061f * arm, .044, .045, forearm},
              {c - .053f * arm, .041, .042, cuff},
              {c - .020f * arm, .038, .039, cuff}},
             8, true);
        F skin = weather == 2 ? ink : s.skin;
        if (pose.metroPassenger) {
            if (!rightHand && pose.phone)
                metroPhone(c, pose, skin, true);
            else
                relaxedHand(c, arm, sign, skin);
            return;
        }
        F grip = glm::normalize(arm + .21f * Z);
        loft({{c - .038f * arm, .033, .031, .69f * skin},
              {c, .036, .041, skin},
              {c + .036f * grip, .030, .037, skin},
              {c + .072f * grip - .008f * sign * X, .017, .024, .88f * skin}},
             6, true);
        F thumb = c - .025f * sign * X + .023f * Z;
        loft({{thumb - .011f * U, .012, .017, .82f * skin},
              {thumb + .007f * U, .018, .024, skin},
              {thumb + .024f * U, .009, .012, skin}},
             6);
        if (!rightHand && pose.phone) {
            // Held low between stops, even when a fly-by interrupts a glance.
            float tilt = .44f * pose.gesture;
            F u = cosf(tilt) * U + sinf(tilt) * Z;
            F v = cosf(tilt) * Z - sinf(tilt) * U;
            F p = c + .034f * X + .029f * u;
            glm::mat3 basis(-x, axis(u), axis(v));
            m.box(at(p), size * F(.071f, .137f, .014f), ink, 0, basis);
            m.box(at(p - .009f * v), size * F(.061f, .117f, .005f), F(.23, .51, .59), 1, basis);
        }
    }

    // Share each ring across both bones. Even at long range the elbows
    // and knees bend, the feet follow the slope and hands reach their props.
    void simpleLimbs(const Outfit &s, const Limbs &l, Manner pose, float phase, F slope, bool right,
                     int weather, bool medium) {
        const int n = medium ? 4 : 3;
        const float width = medium ? 1.f : 1.15f;
        F t = s.jeans;
        if (s.shorts) {
            F hip = seam(s, l.socket, pose);
            loft({{hip, .081f * width, .082, t},
                  {glm::mix(hip, l.knee, .59f), .092f * width, .088, t},
                  {glm::mix(hip, l.knee, .62f), .071f * width, .071, s.skin},
                  {l.knee, .063f * width, .064, s.skin},
                  {l.ankle, .046f * width, .049, .91f * s.skin}},
                 n, true);
        } else
            loft({{seam(s, l.socket, pose), .081f * width, .082, t},
                  {l.knee, .070f * width, .073, t},
                  {l.ankle, .052f * width, .053, .82f * t}},
                 n, true);
        Dress shoe = shoeAt(l.ankle, pose, phase, slope);
        shoe.loft({{{0, -.084, medium ? .067f : .020f}, .064f * width, medium ? .139f : .181f, .83f * s.shoe},
                   {{0, .010, medium ? .025f : .000f}, .056f * width, medium ? .090f : .115f, s.shoe}},
                  n);

        F wrist = glm::normalize(l.hand - l.elbow);
        F glove = weather == 2 ? ink : s.skin;
        F sleeve = s.style == Outfit::Jersey ? s.skin : s.coat;
        F a = l.shoulder - (right ? .011f : -.011f) * X;
        if (!medium) {
            loft({{a, .078, .074, s.coat},
                  {l.elbow, .066, .064, sleeve},
                  {l.hand + .048f * wrist, .047, .047, sleeve}},
                 n, true);
            return;
        }
        loft({{a, .063, .065, s.coat},
              {l.elbow, .056, .064, sleeve},
              {l.hand - .024f * wrist, .045, .045, .78f * sleeve},
              {l.hand, .040, .041, glove},
              {l.hand + .065f * wrist, .023, .033, glove}},
             n, true);
        if (!right && pose.phone) {
            if (pose.metroPassenger) {
                metroPhone(l.hand, pose, glove, false);
                return;
            }
            F p = l.hand + F(.034, .029, 0);
            m.box(at(p), size * F(.071f, .137f, .016f), ink, 0, glm::mat3(-x, y, z));
        }
    }

    void simpleJacket(const Outfit &s, Manner pose, bool medium) {
        float hem = s.hem, w = s.fit, d = s.style == Outfit::Trench ? .240f : .171f;
        float chest = .439f + .005f * pose.breath;
        F c = s.coat, neck = headAt(F(0), pose) - .087f * U;
        if (medium) {
            loft({{{0, hem, .025}, .225f * w, d, .86f * c},
                  {{0, .169, .012}, .178f * w, .133, c},
                  {{0, chest, .038}, .216f * w, .143, c},
                  {{0, chest + .069f, .045}, .203f * w, .117, c},
                  {{0, chest + .108f, .052}, .107f * w, .088, .76f * c}},
                 4);
        } else {
            loft({{{0, hem, .025}, .218f * w, d, .86f * c},
                  {{0, chest + .037f, .035}, .231f * w, .149, c},
                  {neck, .104f, .097, s.scarf ? s.accent : c}},
                 4);
        }
        if (s.bag) {
            F colour = .81f * s.accent;
            loft({{{0, .068, -.144}, .14, .11, .75f * colour}, {{0, .469, -.113}, .14, .10, colour}},
                 medium ? 4 : 3);
        }
        if (medium) {
            F trim = s.scarf ? s.accent : .73f * c;
            loft({{{0, .497, .082}, .137, .13, trim}, {neck, .110, .11, trim}}, 4);
        }
    }

    void simpleHead(const Outfit &s, bool medium) {
        F crown = s.cap ? s.accent : s.hair;
        float height = s.cap ? .14f : .122f;
        if (medium) {
            loft({{{0, -.113, .034}, .048, .052, s.skin},
                  {{0, -.059, .008}, .078, .093, s.skin},
                  {{0, .022, 0}, .093, .101, s.skin},
                  {{0, .030, -.006}, .099, .111, crown},
                  {{0, .080, -.009}, .092, .104, crown},
                  {{0, height, -.015}, .048, .051, crown}},
                 4);
        } else {
            loft({{{0, -.129, .023}, .061, .061, s.skin},
                  {{0, .011, .005}, .094, .109, s.skin},
                  {{0, .047, -.009}, .098, .114, crown},
                  {{0, height, -.017}, .059, .065, crown}},
                 4);
        }
    }

    F draw(unsigned seed, const Outfit &s, F hip, float phase, float stride, F slope, bool umbrella,
           int weather, Manner pose, int detail) {
        F grip(0);
        for (int i = 0; i < 2; ++i) {
            auto l = limbs(i, hip, phase, stride, slope, umbrella, pose);
            if (detail == 2) {
                leg(s, l, pose, phase + i * .5f, slope);
                sleeve(s, l, pose, i, weather);
            } else
                simpleLimbs(s, l, pose, phase + i * .5f, slope, i, weather, detail == 1);
            if (i)
                grip = l.hand;
        }
        if (pose.hasCup()) {
            auto drink = cupAt(hip, pose);
            local(drink.center, X, drink.up, drink.forward).cup(detail);
        }
        const auto look = faceAt(pose);
        auto head = local(headAt(hip, pose), look.side, look.up, look.forward);
        // Carry the shoulders through the jacket and backpack together.
        // The small counter-rotation follows the opposing arm, never the
        // camera or the mesh detail level. Feet and cup keep their anchors.
        float twist = .107f * pose.gaze + .073f * pose.gestureSide * pose.gesture -
                      .131f * pose.moving * pose.swing *
                          cosf(2.f * float(pi) * (phase - .05f - pose.armLag));
        float c = cosf(twist), a = sinf(twist);
        auto torso = local(hip, F(c, 0, -a), U, F(a, 0, c));
        if (detail == 2) {
            // Trailing cloth and hair respond to the stride, not elapsed
            // frames. The envelope vanishes on stopping or taking a seat.
            float sway = pose.moving * (1.f - pose.seatedFraction()) *
                         sinf(2.f * float(pi) * (phase - pose.armLag));
            torso.jacket(seed, s, pose, sway);
            head.face(seed, s, pose, sway);
        } else {
            torso.simpleJacket(s, pose, detail == 1);
            head.simpleHead(s, detail == 1);
        }
        return grip;
    }
};
} // namespace ik::paris_walk
