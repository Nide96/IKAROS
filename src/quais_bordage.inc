// Lower shell of the moored vessels. The hull, the painted waterline and
// the portlights share a single local profile and one static world transform.
// Only the colour of the cabin light changes at dusk, never the outline.
void plating(bool blue) {
    // Keep paint and oxide distinct from dry actor surfaces. The river
    // receives oblique sunlight filtered by trees on the opposite quay.
    constexpr float hullPaint = 13, hullOxide = 14;
    const float top = h - .33f, boot = .154f, stripe = s.launch() ? .224f : .251f;
    const float mid = (stripe + top) * .5f;
    const float flare = .029f / (top - boot);
    const auto inset = [&](float y) { return .971f + flare * (y - boot); };
    const F oxide = {.392f, .117f, .067f};
    const F line = id == 1 || id == 7 ? petrol : glm::mix(chalk, brass, .28f);
    const F below = glm::mix(paint, F(.11f, .20f, .22f), .19f);
    const F above = .73f * paint;
    auto chine = [&](F p, F q, bool flank) {
        // Old station lines, including the submerged rust-red antifouling.
        // Cut the boot stripe into the plating so the joint cannot shimmer.
        m.quad(p * .89f - U * .74f, q * .89f - U * .74f, q * .971f + U * boot,
               p * .971f + U * boot, oxide, hullOxide);
        const F l = p * inset(stripe) + U * stripe, r = q * inset(stripe) + U * stripe;
        m.quad(p * .971f + U * boot, q * .971f + U * boot, r, l, line, hullPaint);
        if (!flank) {
            m.quad(l, r, q + U * top, p + U * top, below, hullPaint);
            m.v.back().c = m.v[m.v.size() - 2].c = above;
        }
    };
    if (detail) {
        // Four inset edge markers on the gangway. Align their upper faces
        // with the sloping non-slip deck, clear of the two guard rails.
        const float dz = s.reach() - s.entry(), dy = s.quay() - h;
        const auto rotation = turn(-atan2f(dy, dz), X);
        F middle{s.bridge, (s.quay() + h) * .5f, (s.entry() + s.reach()) * .5f};
        for (float side : {-1.f, 1.f})
            for (float end : {-1.f, 1.f}) {
                F position = middle + rotation * F(side * .669f, .046f, end * .291f * hypotf(dz, dy));
                m.box(position, {.114, .032, .226}, blue ? F(.67, .387, .151) : chalk,
                      blue ? 8 : 0, rotation);
            }
    }
    for (float side : {-1.f, 1.f}) {
        // Order the panels by their outward normals on both banks.
        for (float end : {-1.f, 1.f}) {
            F p(0, 0, side * b);
            for (unsigned j = 1; j < ribs.size(); ++j) {
                F q(a * end * ribs[j], 0, side * b * breadth[j]);
                if (end == side)
                    chine(p, q, j == 1);
                else
                    chine(q, p, j == 1);
                p = q;
            }
        }
        chine({side * a, 0, side * b * breadth.back()}, {side * a, 0, -side * b * breadth.back()}, false);

        const F normal = glm::normalize(F(0, -b * flare, side));
        const F rise = glm::normalize(F(0, 1, side * b * flare));
        const auto at = [&](float x, float y) { return F(x, y, side * b * inset(y)); };
        // At night the brass-rimmed lights cast a short, graded wash onto
        // the paint. The same vertices are used for the reflection pass.
        unsigned last = 0;
        auto station = [&](float x, float glow) {
            unsigned next = m.add(at(x * inset(stripe), stripe), normal,
                                  below + glow * F(.27, .114, .026), hullPaint);
            m.add(at(x * inset(mid), mid), normal, paint + glow * F(.48, .19, .035), hullPaint);
            m.add(at(x, top), normal, above + glow * F(.086, .039, .01), hullPaint);
            if (last)
                for (unsigned j : {0u, 1u}) {
                    unsigned l = (side > 0 ? last : next) + j, r = (side > 0 ? next : last) + j;
                    m.face(l, r, r + 1);
                    m.face(l, r + 1, l + 1);
                }
            last = next;
        };
        station(-a * ribs[1], 0);
        // Keep the boarding side clear under the ramp and stay between
        // the five rubber fenders. Only cabin windows face the river.
        if (detail && !s.launch()) {
            int bay = 0;
            for (float u : {-.645f, -.414f, -.132f, .136f, .416f, .642f}) {
                const float x = u * a;
                const float energy = .48f + .38f * float(unit(id * 71 + ++bay));
                if (side > 0 && (u > .2f || u < -.5f))
                    continue;
                const bool lit = blue && (bay + id) % 4 != 0;
                station(x - 1.52f, 0);
                station(x, lit ? energy : 0.f);
                station(x + 1.52f, 0);
                const F center = at(x * inset(mid), mid);
                const auto n = detail > 1 ? 16u : 9u;
                const float radius = std::min(.224f, (top - stripe) * .248f);
                const F light = lit ? energy * F(1.f, .627f, .299f) : glass * .42f;
                unsigned disk = m.add(center + normal * .035f, normal, light, lit ? 8 : 1);
                for (unsigned i = 0; i < n; ++i) {
                    const float angle = float(2. * pi * i / n), y = sinf(angle);
                    const F d = radius * (X * (side * cosf(angle)) + rise * y);
                    const F rim = glm::normalize(normal + .76f * d / radius);
                    unsigned v = m.add(center + d + normal * .004f, rim, brass * .63f, 4);
                    m.add(center + d * .745f + normal * .035f, rim, brass, 4);
                    m.add(center + d * .745f + normal * .035f, normal, light * (.77f + .21f * y), lit ? 8 : 1);
                    if (i) {
                        m.face(v - 3, v, v + 1);
                        m.face(v - 3, v + 1, v - 2);
                        m.face(disk, v - 1, v + 2);
                    }
                }
                unsigned v = disk + 1, end = v + 3 * (n - 1);
                m.face(end, v, v + 1);
                m.face(end, v + 1, end + 1);
                m.face(disk, end + 2, v + 2);
            }
        }
        station(a * ribs[1], 0);
    }
}
