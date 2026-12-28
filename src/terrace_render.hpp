#pragma once
#include "terrace.hpp"
#include "paris_walk.hpp"

namespace ik::cafe {
// A row keeps its house colours. Use different settings on each table
// without changing the table, seat and canopy collision dimensions.
struct House {
    F canvas, enamel, weave;
    bool plain;
    static House choose(const Table &t, bool paris) {
        constexpr House cafes[]{{{.726, .124, .088}, {.108, .088, .079}, {.066, .084, .093}, false},
                                {{.089, .338, .233}, {.89, .837, .693}, {.065, .233, .186}, true},
                                {{.136, .235, .406}, {.318, .218, .173}, {.089, .214, .347}, false},
                                {{.515, .084, .185}, {.82, .748, .653}, {.385, .127, .148}, true},
                                {{.026, .452, .493}, {.072, .245, .254}, {.026, .26, .29}, false},
                                {{.887, .466, .163}, {.294, .169, .103}, {.247, .157, .109}, true},
                                {{.119, .354, .528}, {.779, .781, .694}, {.095, .192, .280}, false}};
        if (t.seed >= 24001u)
            return cafes[paris ? (t.seed / 137u) % 4 : 4 + (t.seed / 137u) % 3];
        if (!paris)
            return cafes[4];
        if (!t.parasol)
            return cafes[t.seed < butte[3].seed ? 1 : 3];
        if (t.seed >= tertre[0].seed && t.seed <= std::end(tertre)[-1].seed) {
            // Separate establishments along the three edges. Muted
            // vermilion parasols, claret, and a pale striped return.
            if (t.seed < tertre[6].seed)
                return {{.733,.164,.174},{.899,.644,.519},{.149,.215,.345},true};
            if (t.seed < tertre[10].seed)
                return cafes[1];
            if (t.seed >= tertre[15].seed)
                return cafes[2];
            return {{.628,.112,.103},{.917,.663,.639},{.458,.102,.094},true};
        }
        return cafes[t.seed >= 9104 ? 1 : t.seed >= 4832 ? 2 : 0];
    }
};

inline void pastry(paris_walk::Dress plate, bool paris, unsigned order, F stripe) {
    const F butter(.945, .692, .289), crust(.718, .309, .099), chocolate(.279, .117, .075);
    plate.loft({{{}, .083, .083, .84f * ivory},
                {{0, .008, 0}, .102, .102, ivory},
                {{0, .013, 0}, .103, .103, stripe},
                {{0, .014, 0}, .095, .095, ivory},
                {{0, .009, 0}, .081, .081, ivory}},
               12);
    if (order == 0 && paris) {
        // A crescent with the narrow ends turned toward the diner.
        plate.loft({{{.047, .015, -.069}, .005, .006, crust},
                    {{.019, .021, -.063}, .015, .014, butter},
                    {{.009, .021, -.055}, .012, .013, crust},
                    {{-.014, .028, -.043}, .021, .021, butter},
                    {{-.021, .029, -.033}, .019, .019, crust},
                    {{-.029, .036, 0}, .031, .026, butter},
                    {{-.021, .029, .033}, .019, .019, crust},
                    {{-.014, .028, .043}, .021, .021, butter},
                    {{.009, .021, .055}, .012, .013, crust},
                    {{.019, .021, .063}, .015, .014, butter},
                    {{.047, .015, .069}, .005, .006, crust}},
                   6, true);
    } else if (order == 0) {
        // A square lamington with a cream layer and coconut flakes.
        glm::mat3 basis(plate.x, plate.y, plate.z);
        for (float h : {.021f, .046f})
            plate.m.box(plate.at({0, h, 0}), {.103, .023, .091}, chocolate, 0, basis);
        plate.m.box(plate.at({0, .0335f, 0}), {.101, .004, .089}, ivory, 0, basis);
        for (unsigned j = 0; j < 15; ++j) {
            F p(.088 * unit(7 * j + 5) - .044, .059, .074 * unit(j + 13) - .037);
            plate.panel(p - .003f * X, p + .005f * Z, p + .006f * X, p - .003f * Z, ivory);
        }
    } else {
        plate.loft({{{0, .009, 0}, .055, .055, crust},
                    {{0, .031, 0}, .067, .067, butter},
                    {{0, .033, 0}, .059, .059, ivory}},
                   12);
        for (int i = 0; i < 5; ++i) {
            F berry = radial(float(i * 2. * pi / 5)) * .033f + .043f * U;
            F colour = i % 2 ? F(.647, .058, .127) : F(.218, .107, .253);
            plate.loft({{berry - .011f * U, .016, .016, .7f * colour},
                        {berry, .019, .019, colour},
                        {berry + .015f * U, .008, .008, colour}},
                       6);
        }
    }
}

inline void menu(paris_walk::Dress table, F stripe) {
    // Thin open menu with a bound spine, two columns and gilt headings.
    auto card = table.local({.205, .008, 0}, {.988, 0, -.153}, U, {.153, 0, .988});
    card.m.box(card.at({}), {.204, .015, .202}, .68f * stripe, 0, glm::mat3(card.x, U, card.z));
    for (float sign : {-1.f, 1.f}) {
        auto page = card.local({sign * .047f, .010, 0});
        auto mark = [&](float x, float z, float h, float w, float d, F col) {
            page.panel({x - w, h, z - d}, {x - w, h, z + d}, {x + w, h, z + d}, {x + w, h, z - d}, col);
        };
        mark(0, 0, 0, .046, .09, ivory);
        mark(0, -.064, .0017, .027, .007, stripe);
        for (int i = 0; i < 4; i++) {
            mark(-.009, -.026f + .028f * i, .0017, .022, .003, slate);
            mark(.026, -.026f + .028f * i, .0017, .005, .003, .71f * stripe);
        }
    }
}

// Both the vacant and occupied places share these saucers. The cup
// remains here until the hand closes around the handle.
inline void service(Mesh &mesh, const Table &t, F stripe, bool paris, bool close) {
    auto basis = t.basis();
    paris_walk::Dress table{mesh, t.center + .779f * U, basis[0], U, basis[2], 1.f};
    constexpr F glaze(.96, .935, .87), metal(.71, .67, .57);
    for (float s : {-1.f, 1.f}) {
        F p{s * .126f, .003f, s * .297f};
        if (close) {
            auto cloth = table.local(p - .002f * U);
            cloth.panel({-.103, 0, -.077}, {-.103, 0, .077}, {.103, 0, .077}, {.103, 0, -.077}, .93f * glaze);
            cloth.panel({-.103, .001, -.077}, {-.103, .001, .077}, {.103, .001, .077}, {-.080, .001, -.077},
                        glaze);
            cloth.panel({-.098, .002, -.077}, {-.098, .002, .077}, {-.089, .002, .077}, {-.089, .002, -.077},
                        stripe);
        }
        table.loft({{p, .066, .066, .8f * glaze},
                    {p + .006f * U, .079, .079, glaze},
                    {p + .011f * U, .080, .080, glaze},
                    {p + .012f * U, .073, .073, stripe},
                    {p + .009f * U, .063, .063, glaze}},
                   8);
        F spoon = p + .055f * s * X + .014f * U;
        table.panel(spoon - .004f * X - .057f * Z, spoon + .004f * X - .057f * Z,
                    spoon + .004f * X + .043f * Z, spoon - .004f * X + .043f * Z, metal, 4);
    }
    // A bud vase on some tables, a small carafe on others.
    bool flowers = unit(t.seed + 31) < .57;
    F p{-.226f, 0, 0};
    F glaze2 = flowers ? stripe : F(.23, .51, .49);
    table.loft({{p, .045, .045, .75f * glaze2},
                {p + .051f * U, .048, .048, glaze2},
                {p + .105f * U, .031, .031, glaze2},
                {p + (flowers ? .122f : .171f) * U, .023, .023, 1.13f * glaze2}});
    if (flowers) {
        for (int i = -1; i <= 1; ++i) {
            F tip = p + F(.029 * i, .239 - .042 * std::abs(i), -.041 * i);
            F stem = table.at(p + .117f * U);
            mesh.tubeBetween(stem, table.at(tip), .003f, F(.11, .38, .19), 4);
            F blossom = i == 0 ? ivory : F(.98, .46, .22);
            table.loft({{tip - .019f * U, .009, .009, .69f * blossom},
                        {tip, .024, .023, blossom},
                        {tip + .014f * U, .019, .017, blossom}},
                       6);
        }
    }
    if (t.seed % 3 == 2)
        menu(table, stripe);
    else if (close)
        pastry(table.local({.225, 0, 0}), paris, t.seed % 3, stripe);
    else
        mesh.disk(table.at({.225, .007, 0}), .102, .013, glaze, 8);
}

// Curved cane back, kept inside the existing chair envelope. The weave
// is geometric, so the outside and inside agree under the canopy.
inline void bistroBack(Mesh &mesh, const Table &t, float side, F cane, F dark) {
    auto basis = t.basis();
    auto point = [&](float u, float v) {
        float arch = .82f + .076f * sqrtf(max(0.f, 1.f - u * u));
        float h = std::lerp(.70f, arch, v);
        float depth = seat + .16f + .012f * (1.f - 2.f * u * u);
        return t.center + basis * F(.194f * u, h, side * depth);
    };
    constexpr int cols = 10, rows = 5;
    for (int j = 0; j < cols; ++j) {
        float u = 2.f * j / cols - 1.f, next = 2.f * (j + 1) / cols - 1.f;
        for (int i = 0; i < rows; ++i) {
            float v = float(i) / rows, above = float(i + 1) / rows;
            int pattern = t.seed % 2 ? (i + j) % 2 : (i + std::min(j, cols - 1 - j)) % 3;
            F straw = pattern ? F(.91, .84, .71) : dark;
            mesh.quad(point(u, v), point(next, v), point(next, above), point(u, above), straw);
        }
        F a = point(u, 1), b = point(next, 1);
        mesh.quad(a - .006f * U, b - .006f * U, b + .014f * U, a + .014f * U, cane);
    }
    for (float a : {-1.f, 1.f})
        mesh.tubeBetween(point(a, 0), point(a, 1), .012f, cane, 5);
}

inline void inset(Mesh &mesh, F center, float r, int sides, F colour, float mat = 0.f) {
    unsigned start = mesh.v.size();
    for (int i = 0; i < sides; ++i) {
        mesh.add(center + r * radial(float(2. * i * pi / sides)), U, colour, mat);
        if (i >= 2)
            mesh.face(start, start + i, start + i - 1);
    }
}

#include "quais_rambuteau_terrasses.hpp"

inline void furniture(Mesh &mesh, const Table &t, bool paris, bool detail, bool close = true) {
    if (paris)
        if (int id = lescot::index(t); id >= 0)
            return lescot::append(mesh, unsigned(id), detail, close);
    const bool painters = paris && t.seed >= tertre[0].seed && t.seed <= std::end(tertre)[-1].seed;
    const F cane = painters && (t.seed % 3) ? F(.873,.812,.697) : F(.79,.53,.28);
    const F iron(.082, .098, .103), linen(.97, .87, .675);
    auto house = House::choose(t, paris);
    const F enamel = house.enamel, weave = house.weave, stripe = house.canvas;
    auto basis = t.basis();
    auto at = [&](F p) { return t.center + basis * p; };
    const F copper(.84, .52, .29);
    paris_walk::Dress frame{mesh, t.center, basis[0], U, basis[2], 1.f};
    if (detail) {
        mesh.disk(at({0, .034, 0}), .237, .068, iron, 10);
        mesh.tubeBetween(t.center, at({0, t.pole(), 0}), .026, iron, 6);
    } else {
        mesh.disk(at({0, .034, 0}), .237, .068, iron, 6);
        frame.loft({{F(0), .026, .026, iron}, {t.pole() * U, .026, .026, iron}}, 4);
    }
    // Keep a single copper cylinder, with a thin inset enamel face.
    int sides = detail ? 24 : 8;
    mesh.disk(at({0, top, 0}), radius, .044, copper, sides, 4);
    const bool cloth = painters && (t.seed % 4 != 0);
    inset(mesh, at({0, top + .0235f, 0}), .441f, sides, enamel, cloth ? 0 : 4);
    if (cloth) {
        // Pleats and contrasting hems stay within the physical tabletop.
        // No coplanar decals. Only the closest tables have a woven runner.
        auto fold = [&](int i, float end) {
            double a = 2.*pi*i/sides;
            float r = radius - end*(i%2?.014f:.023f);
            return at({r*float(cos(a)), top+.024f-end*(i%2?.184f:.151f),r*float(sin(a))});
        };
        for (int i=0;i<sides;++i) {
            F c = (i%2?.96f:.83f)*enamel;
            mesh.quad(fold(i,0),fold(i+1,0),fold(i+1,.89f),fold(i,.89f),c);
            if(detail) mesh.quad(fold(i,.89f),fold(i+1,.89f),fold(i+1,1),fold(i,1),linen);
        }
        if(detail && close) {
            constexpr float y=top+.025f;
            for(int i=-5;i<5;++i)for(int j=-2;j<2;++j) {
                float x=.072f*i,z=.072f*j;
                F c=(i&1)&&(j&1)?stripe:(i+j)&1?glm::mix(stripe,linen,.57f):linen;
                mesh.quad(at({x,y,z}),at({x,y,z+.072f}),at({x+.072f,y,z+.072f}),at({x+.072f,y,z}),c);
            }
        }
    }
    if (detail)
        service(mesh, t, stripe, paris, close);
    for (float s : {-1.f, 1.f}) {
        mesh.box(at({0, .433, s * seat}), {.436, .044, .392}, cane, 0, basis);
        if (detail) {
            mesh.box(at({0, .452f, s * seat}), {.408, .013, .355}, weave, 0, basis);
            bistroBack(mesh, t, s, cane, weave);
        } else
            mesh.box(at({0, .802, s * (seat + .16f)}), {.42, .22, .036}, .57f * cane, 0, basis);
    }
    legs(t, [&](F a, F b, float r) {
        if (detail)
            mesh.tubeBetween(at(a), at(b), r, .84f * cane, 5);
        else
            frame.loft({{a, r, r, .84f * cane}, {b, r, r, .84f * cane}}, 3);
    });
    if (!t.parasol)
        return;
    awning([&](F a, F b, F c, bool light) {
        F col = light ? (house.plain ? .91f * stripe : linen) : stripe;
        F low = .09f * U;
        mesh.tri(at(a), at(b), at(c), col);
        mesh.tri(at(a), at(c), at(b), .77f * col);
        if (detail) {
            F l = at(c), r = at(b), mid = .5f * (l + r);
            float edge = house.plain ? .79f : .54f;
            mesh.quad(l, mid, mid - .85f * low, l - edge * low, col);
            mesh.quad(mid, r, r - edge * low, mid - .85f * low, col);
            mesh.quad(l - edge * low, mid - .85f * low, mid - low, l - (edge + .15f) * low, linen);
            mesh.quad(mid - .85f * low, r - edge * low, r - (edge + .15f) * low, mid - low, linen);
        } else
            mesh.quad(at(c), at(b), at(b) - low, at(c) - low, col);
        if (detail && light)
            mesh.tubeBetween(at(a) - .016f * U, at(b) - .016f * U, .01f, iron, 4);
    });
}

// Paint and foam move in the wrist frame, even when tipping the cup.
inline void finishCup(paris_walk::Dress cup, unsigned seed, bool paris) {
    bool milk = unit(seed + 40) < (paris ? .52 : .78);
    F glaze = milk ? F(.097, .45, .43) : F(.586, .164, .102);
    cup.loft({{{0, .021, 0}, .046, .046, glaze}, {{0, .031, 0}, .047, .047, glaze}}, 12);
    if (!milk)
        return;
    unsigned start = cup.m.v.size();
    for (int i = 0; i < 12; ++i) {
        F p = .048f * U + .034f * radial(float(2. * i * pi / 12));
        cup.m.add(cup.at(p), cup.y, F(.703, .404, .18));
        if (i >= 2)
            cup.m.face(start, start + i - 1, start + i);
    }
    for (float s : {-1.f, 1.f})
        cup.panel({0, .049, -.022}, {s * .021f, .049, .004}, {s * .014f, .049, .016}, {0, .049, .011}, ivory);
}

// On departure the furniture takes over the cup without changing its
// position, orientation or level of detail. A bit belongs to a seat index.
inline void vacantCups(Mesh &mesh, const Table &t, bool paris, F eye, int quality, unsigned vacant) {
    using namespace paris_walk;
    for (unsigned i = 0; i < 2; ++i) {
        if (!(vacant & (1u << i)))
            continue;
        F forward = i ? -t.axis : t.axis;
        F point = t.center - seat * forward;
        Dress body{mesh, point, glm::cross(forward, U), U, forward, 1.f};
        Dress cup = body.local(saucerCup);
        float d2 = glm::dot(point - eye, point - eye);
        int detail = figureDetail(quality, d2);
        cup.cup(detail);
        if (detail == 2 && d2 <= sq(7.f))
            finishCup(cup, visitorSeed(paris), paris);
    }
}

// Keep the same articulated pose as contacts, including interruptions by
// the aircraft. A close-up can distinguish milk foam from dark espresso.
inline void guest(Mesh &mesh, bool paris, F eye, const paris_walk::Place &p, double walk, unsigned seed,
                  int weather, int quality, bool covered, const paris_walk::Aircraft &aircraft) {
    using namespace paris_walk;
    F delta = p.point - eye;
    float d2 = glm::dot(delta, delta);
    int detail = figureDetail(quality, d2);
    Outfit clothes(seed, weather, true);
    if (weather == 0 && unit(seed + 43) < (paris ? .33 : .69)) {
        clothes.style = Outfit::Jersey;
        clothes.coat = glm::mix(clothes.coat, ivory, .23f);
        clothes.scarf = false;
        clothes.cap = false;
    } else if (seed % 4 == 0) {
        clothes.style = Outfit::Blazer;
        clothes.scarf = weather == 2;
    }
    float phase = phaseFor(walk, seed);
    auto pose = react(p, aircraft, seed, covered);
    F right = glm::cross(p.forward, U);
    Figure figure{mesh, p.point + pose.floorOffset * U, right, p.forward, p.gradient, 1.f, detail};
    figure.shadow();
    Dress body{mesh, p.point, right, U, p.forward, 1.f};
    const F hip = hipAt(phase, pose);
    const F slope(glm::dot(p.gradient, right), 0.f, glm::dot(p.gradient, p.forward));
    const bool umbrella = hasUmbrella(seed, weather, covered);
    F hand = body.draw(seed, clothes, hip, phase, strideFor(seed), slope, umbrella, weather, pose, detail);
    if (umbrella)
        figure.canopy(hand, clothes.accent);
    if (pose.hasCup() && detail == 2 && d2 <= sq(7.f)) {
        const auto drink = cupAt(hip, pose);
        finishCup(body.local(drink.center, X, drink.up, drink.forward), seed, paris);
    }
}

inline unsigned append(Mesh &mesh, bool paris, F eye, double time, int weather, int quality,
                       const paris_walk::Aircraft &aircraft, int light = 1, bool variableWeather = false,
                       bool quayOnly = false) {
    unsigned count = 0;
    float limit = quality == 0 ? 57.f : quality == 1 ? 89.f : 117.f;
    float serviceRange = quality == 0 ? 12.f : quality == 1 ? 16.f : 20.f;
    visit(
        paris, eye, limit, time,
        [&](const Table &t, unsigned vacant) {
            float d = glm::distance(eye, t.center);
            furniture(mesh, t, paris, d < serviceRange, d < (quality == 2 ? 10.f : quality ? 8.f : 0.f));
            if (vacant)
                vacantCups(mesh, t, paris, eye, quality, vacant);
        },
        [&](const auto &p, double walk, unsigned seed, bool covered) {
            guest(mesh, paris, eye, p, walk, seed, weather, quality, covered, aircraft);
            ++count;
        },
        weather, light, variableWeather, quayOnly);
    return count;
}
} // namespace ik::cafe
