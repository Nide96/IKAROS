// Original paintings for the Tuileries approach. The two retaining walls
// lean in opposite directions. Each painted field ends before the next
// break in the surveyed slope. Leave the new tunnel portal clear.
struct Mural {
    Mesh &m;
    float start, end;
    bool south, flip, close;
    F dark, blue, warm, paper;

    F at(F2 p, int layer) const {
        float u = std::lerp(start, end, (flip ? 3.f - p.x : p.x) / 3.f);
        float a = std::min(u, 24.f), b = u - a;
        float foot =
            south ? 4.80f - 1.07f * a / 24.f - .26f * b / 6.f : 4.66f - 1.08f * a / 24.f - .26f * b / 6.f;
        float head =
            south ? 7.73f + .2f * a / 24.f + .03f * b / 6.f : 7.56f + .29f * a / 24.f + .07f * b / 6.f;
        float y = foot + .185f + (head - foot - .47f) * p.y;
        float angle = (y - foot) / (head - foot);
        float v = south ? 9.28f - .16f * a / 24.f - .08f * b / 6.f + .10f * angle : .95f - .07f * angle;
        float relief = .013f + layer * .0045f;
        return tuileries.at(u, v + .003506f * u + (south ? -relief : relief), y);
    }
    void stroke(F2 a, F2 b, F2 c, F2 d, int z, F color) const {
        m.quad(at(a, z), at(b, z), at(c, z), at(d, z), color);
    }
    void facet(F2 a, F2 b, F2 c, int z, F color) const { m.tri(at(a, z), at(b, z), at(c, z), color); }
    void sun(float x, float y, float r, int z, F color, int segments = 20) const {
        // Preserve the circular shapes as the trench descends.
        float scale =
            (2.44f + .053f * std::lerp(start, end, (flip ? 3.f - x : x) / 3.f)) * 3.f / (end - start);
        F normal = tuileries.bank() * (south ? -1.f : 1.f);
        unsigned first = m.v.size();
        for (int i = 0; i < segments; ++i) {
            float a = float(2 * pi) * i / segments;
            auto id = m.add(at({x + r * scale * cosf(a), y + r * sinf(a)}, z), normal, color);
            if (i >= 2)
                m.face(first, id - 1, id);
        }
    }
    void water() const {
        wash(m, at({0, 0}, 0), at({3, 0}, 0), at({3, 1}, 0), at({0, 1}, 0), dark, blue);
        for (int i = 0; i < 3; ++i) {
            float y = .081f + i * .091f;
            F tint = i == 0 ? blue : i == 1 ? paper : dark;
            facet({0, y}, {2.69f - .21f * i, y + .18f}, {.32f + .19f * i, y - .05f}, 1, tint);
            facet({3, y - .035f}, {1.35f, y + .118f}, {3, y + .024f}, 2, tint);
        }
    }
    // A kingfisher in profile, with two sharply folded wings.
    void fisher() const {
        water();
        sun(2.03f, .59f, .362f, 2, warm);
        facet({.08f, .915f}, {1.45f, .68f}, {1.3f, .30f}, 3, dark);
        facet({.29f, .825f}, {1.16f, .60f}, {1.52f, .41f}, 4, blue);
        facet({.51f, .11f}, {1.48f, .25f}, {1.53f, .41f}, 3, paper);
        stroke({1.07f, .47f}, {1.58f, .72f}, {2.13f, .54f}, {1.66f, .167f}, 4, dark);
        facet({1.20f, .357f}, {2.075f, .518f}, {1.66f, .167f}, 5, warm);
        stroke({1.35f, .48f}, {1.82f, .83f}, {2.173f, .679f}, {2.07f, .451f}, 5, dark);
        facet({1.25f, .53f}, {1.823f, .83f}, {2.16f, .68f}, 6, blue);
        facet({1.621f, .413f}, {1.85f, .596f}, {2.035f, .44f}, 6, paper);
        facet({1.959f, .595f}, {2.149f, .698f}, {2.943f, .293f}, 7, dark);
        facet({2.095f, .591f}, {2.211f, .612f}, {2.772f, .379f}, 8, paper);
        sun(1.943f, .646f, .074f, 7, paper, 12);
        sun(1.96f, .647f, .053f, 8, dark, 12);
        if (!close)
            return;
        sun(1.976f, .659f, .014f, 9, paper, 7);
        for (int i = 0; i < 5; ++i) {
            float x = .21f + .119f * i, y = .903f - .053f * i;
            facet({x, y}, {x + .98f, y - .206f}, {x + .615f, y - .154f}, 7, i % 2 ? paper : blue);
        }
    }
    void fish(float x, float y, float s, F body, F fin) const {
        auto p = [&](float a, float b) { return F2(x + s * a, y + s * b); };
        facet(p(-.60f, .01f), p(-1.06f, .32f), p(-.89f, -.21f), 3, fin);
        facet(p(-.41f, .13f), p(-.35f, .40f), p(.21f, .17f), 3, fin);
        stroke(p(-.73f, .02f), p(.06f, .293f), p(.74f, .022f), p(.19f, -.32f), 4, body);
        facet(p(-.71f, .021f), p(.20f, -.05f), p(.18f, -.335f), 5, paper);
        facet(p(-.44f, -.228f), p(.171f, -.06f), p(-.12f, .08f), 6, fin);
        facet(p(.11f, .27f), p(.3f, .171f), p(.17f, -.295f), 6, fin);
        sun(x + s * .419f, y + s * .067f, .06f * s, 6, paper, 12);
        sun(x + s * .437f, y + s * .067f, .041f * s, 7, dark, 10);
        if (close) {
            for (int j = 0; j < 4; ++j)
                sun(x + s * (.10f - .14f * j), y + s * .11f, s * (.036f - .005f * j), 7, fin, 7);
            for (int j = 0; j < 3; ++j) {
                float h = .084f + j * .106f;
                sun(x + s * (.81f + .046f * (j % 2)), y + s * h, s * (.021f + .008f * j), 7, paper, 9);
            }
        }
    }
    void flight() const {
        water();
        sun(1.29f, .561f, .391f, 2, warm, 26);
        for (int j = 0; j < 3; ++j) {
            float x = .65f + j * .88f, y = j == 1 ? .374f : .64f;
            float s = j == 1 ? 1.f : .64f;
            auto p = [&](float a, float b) { return F2(x + s * a, y + s * b); };
            F tint = j == 1 ? dark : paper;
            stroke(p(-.87f, .167f), p(-.258f, .236f), p(.04f, 0), p(-.36f, .15f), 3, tint);
            stroke(p(-.028f, 0), p(.32f, .365f), p(.89f, .454f), p(.285f, .232f), 4, tint);
            facet(p(-.11f, -.089f), p(.01f, .077f), p(.254f, .06f), 5, tint);
        }
    }
};

inline void ramp(Mesh &m, bool close) {
    // Separate walls, alternating colour fields and wash directions.
    constexpr F petrol{.018f, .089f, .116f}, teal{.022f, .455f, .439f}, indigo{.047f, .052f, .129f},
        coral{.961f, .158f, .062f}, gold{.98f, .511f, .074f}, ivoryPaint{.925f, .828f, .62f};
    Mural{m, .63f, 7.61f, false, true, close, indigo, teal, gold, ivoryPaint}.flight();
    Mural left{m, 7.68f, 15.46f, false, false, close, petrol, teal, coral, ivoryPaint};
    left.water();
    left.fish(1.23f, .476f, 1.1f, coral, gold);
    left.fish(2.44f, .686f, .481f, ivoryPaint, teal);
    Mural{m, 15.53f, 23.92f, false, true, close, indigo, teal, gold, ivoryPaint}.fisher();
    Mural right{m, .93f, 10.94f, true, false, close, petrol, teal, coral, ivoryPaint};
    right.fisher();
    Mural{m, 11.02f, 17.90f, true, true, close, indigo, coral, gold, ivoryPaint}.flight();
    Mural school{m, 17.98f, 23.96f, true, true, close, indigo, teal, gold, ivoryPaint};
    school.water();
    school.fish(1.f, .64f, .755f, gold, coral);
    school.fish(1.99f, .378f, .558f, ivoryPaint, teal);
    school.fish(2.39f, .747f, .48f, coral, gold);
}
