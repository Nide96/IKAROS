// Illustrative enamel and ceramic installations for IKAROS. The motifs and
// colours are original. All coordinates are local to an existing solid face.
namespace louvre {
constexpr F midnight{.027f, .078f, .155f}, cream{.94f, .845f, .64f}, gilt{.91f, .588f, .195f},
    sea{.032f, .404f, .436f}, rust{.774f, .216f, .093f};

struct Panel {
    Mesh &m;
    F anchor, tangent, normal;
    float layer;
    F p(float x, float y, int z) const { return anchor + x * tangent + y * U + float(z) * layer * normal; }
    void slab(float x, float y, float a, float b, int z, F colour, float mat = 0) const {
        m.quad(p(x, y, z), p(a, y, z), p(a, b, z), p(x, b, z), colour, mat);
    }
    void tri(F2 a, F2 b, F2 c, int z, F colour) const {
        m.tri(p(a.x, a.y, z), p(b.x, b.y, z), p(c.x, c.y, z), colour);
    }
    void strip(F2 a, F2 b, float half, int z, F colour) const {
        F2 n = glm::normalize(F2(a.y - b.y, b.x - a.x)) * half;
        auto at = [&](F2 v) { return p(v.x, v.y, z); };
        m.quad(at(a - n), at(b - n), at(b + n), at(a + n), colour);
    }
    void disk(float x, float y, float radius, int z, F colour, int sides) const {
        unsigned start = m.v.size();
        for (int i = 0; i < sides; i++) {
            float a = float(2 * pi) * i / sides;
            unsigned id = m.add(p(x + radius * cosf(a), y + radius * sinf(a), z), normal, colour);
            if (i >= 2)
                m.face(start, id - 1, id);
        }
    }
};

// A gilt lily on each end of the blue enamel nameplate. The plaque is
// parallel to the abutment rather than to the towpath.
inline void royalName(Mesh &m, float u, bool close) {
    F n = glm::normalize(royal.bank() + .0182f * royal.axis);
    F h = glm::cross(U, n);
    Panel a{m, royal.at(u, -.299f - u * .0182f + .021f, 3.54f), h, n, .0025f};
    a.slab(-1.99f, -.41f, 1.99f, .41f, 0, gilt);
    a.slab(-1.95f, -.37f, 1.95f, .37f, 1, midnight);
    for (float side : {-1.f, 1.f}) {
        float x = side * 1.63f;
        a.tri({x - .082f, .064f}, {x, .289f}, {x + .082f, .064f}, 2, gilt);
        a.tri({x - .082f, .064f}, {x + .082f, .064f}, {x, -.223f}, 2, gilt);
        for (float sign : {-1.f, 1.f}) {
            a.tri({x, -.079f}, {x + sign * .136f, .12f}, {x + sign * .22f, .054f}, 2, gilt);
            a.tri({x + sign * .136f, .12f}, {x + sign * .22f, .054f}, {x + sign * .183f, -.049f}, 2, gilt);
            a.tri({x, -.073f}, {x + sign * .153f, -.155f}, {x + sign * .09f, -.168f}, 2, gilt);
        }
        a.slab(x - .118f, -.088f, x + .118f, -.046f, 3, cream);
        if (close)
            for (float y : {-.305f, .305f})
                a.disk(side * 1.876f, y, .023f, 2, gilt, 8);
    }
    furniture::Item plate{a.p(0, 0, 2), n, furniture::Kind::Kiosk};
    furniture::type::write(m, U"PONT ROYAL", F(0), .306f, 2.52f, cream, &plate, 0);
    // Hood and warm, steady grazing strip on the wall.
    a.slab(-1.85f, .55f, 1.85f, .656f, 0, iron);
    a.slab(-1.79f, .566f, 1.79f, .604f, 2, {.76f, .58f, .302f}, 8);
}

// Six stills of a carousel in motion. The alternating phases are fixed to
// the bridge, so the sequence works in either direction without animation.
inline void carousel(Mesh &m, int i, bool close) {
    float u = 5.13f * (i - 2.5f);
    Panel a{m, carrousel.at(u, 4.018f, 3.85f), carrousel.axis, carrousel.bank(), .006f};
    a.slab(-2.218f, -1.109f, 2.218f, 1.109f, 0, gilt);
    F sky = i % 2 ? F(.046f, .226f, .251f) : midnight;
    wash(m, a.p(-2.18f, -1.071f, 1), a.p(2.18f, -1.071f, 1), a.p(2.18f, 1.071f, 1), a.p(-2.18f, 1.071f, 1),
         sky * .52f, sky);
    a.disk(.35f, .159f, .862f, 2, i % 2 ? rust : sea, 22);
    a.slab(-.036f, -1.05f, .036f, 1.05f, 3, gilt);
    float phase = float(i * pi / 3.);
    float lift = .106f * cosf(phase);
    auto p = [&](float x, float y) { return F2(x, y + lift); };
    // Tail and mane, facets of the rump, withers and breast.
    a.tri(p(-.67f, .18f), p(-1.13f, .26f), p(-1.62f, -.23f), 4, gilt);
    a.tri(p(-.67f, .18f), p(-1.62f, -.23f), p(-.97f, -.07f), 4, rust);
    a.tri(p(.22f, .11f), p(.44f, .56f), p(.884f, .625f), 4, gilt);
    a.tri(p(-.89f, .086f), p(-.61f, .247f), p(.63f, .109f), 5, cream);
    a.tri(p(-.89f, .086f), p(.63f, .109f), p(-.23f, -.27f), 5, cream);
    a.tri(p(-.89f, .086f), p(-.23f, -.27f), p(-.68f, -.21f), 5, cream);
    a.tri(p(-.23f, -.27f), p(.63f, .109f), p(.43f, -.23f), 5, cream);
    a.tri(p(.21f, .106f), p(.847f, .678f), p(.625f, .033f), 6, cream);
    a.tri(p(.847f, .678f), p(1.285f, .345f), p(.749f, .391f), 6, cream);
    a.tri(p(.749f, .391f), p(1.285f, .345f), p(1.168f, .196f), 6, cream);
    a.tri(p(.74f, .553f), p(.766f, .865f), p(.9f, .562f), 7, cream);
    for (float s : {-1.f, 1.f}) {
        float stretch = .195f * s * sinf(phase);
        for (float end : {-1.f, 1.f}) {
            F2 hip = p(end * .531f, -.128f), knee = p(end * (.821f + stretch), -.346f + .095f * s),
               hoof = p(end * (.889f + 2.f * stretch), -.72f + .087f * s);
            int z = s > 0 ? 7 : 3;
            F c = s > 0 ? cream : gilt;
            a.strip(hip, knee, .082f, z, c);
            a.strip(knee, hoof, .046f, z, c);
            if (close)
                a.strip(hoof, hoof + F2(.118f, -.025f), .054f, z + 1, midnight);
        }
    }
    a.tri(p(-.411f, .256f), p(.205f, .194f), p(-.162f, -.056f), 7, rust);
    a.disk(.911f, .504f + lift, .036f, 7, midnight, 8);
    if (close) {
        a.strip(p(.885f, .393f), p(.154f, .32f), .014f, 8, midnight);
        a.strip(p(1.184f, .429f), p(1.088f, .232f), .023f, 8, rust);
        for (float x : {-1.865f, -1.346f, 1.357f, 1.865f}) {
            float y = .66f + .18f * cosf(x * 5.f + phase);
            a.tri({x - .096f, y}, {x, y + .144f}, {x + .096f, y}, 3, gilt);
            a.tri({x - .096f, y}, {x, y - .144f}, {x + .096f, y}, 3, gilt);
        }
    }
    a.slab(-1.95f, 1.149f, 1.95f, 1.218f, 0, iron);
    a.slab(-1.895f, 1.158f, 1.895f, 1.184f, 2, {.71f, .49f, .286f}, 8);
}

// Five small enamel landscapes, each a different moment of the same
// sunset. Pier faces only; no plane spans the openings between the shoes.
inline void artsSun(Mesh &m, float u, float v, int i, bool close) {
    Panel a{m, arts.at(u, v + .019f, 2.977f), arts.axis, arts.bank(), .004f};
    a.slab(-.428f, -.166f, .428f, .166f, 0, gilt);
    a.slab(-.405f, -.145f, .405f, .145f, 1, glm::mix(sea, midnight, i * .25f));
    a.disk(-.239f + .12f * i, .018f + .013f * (4 - i), .064f, 2, cream, 16);
    a.tri({-.405f, .012f}, {-.213f, .074f}, {.21f, -.056f}, 3, midnight);
    a.tri({.405f, .081f}, {.405f, -.044f}, {-.111f, -.044f}, 3, midnight);
    a.slab(-.405f, -.145f, .405f, -.039f, 4, sea * .6f);
    if (close)
        for (int j = 0; j < 4; j++) {
            float x = -.239f + .12f * i + .011f * (j % 2), y = -.063f - j * .022f;
            a.slab(x - .094f + j * .013f, y, x + .084f - j * .014f, y + .009f, 5, gilt);
        }
    a.slab(-.307f, .181f, .307f, .204f, 2, {.73f, .505f, .261f}, 8);
}
} // namespace louvre
