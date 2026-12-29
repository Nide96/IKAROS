// Convex brush strokes, measured in a 100 × 140 design grid per letter.
// The outer keyline, extruded edge, fill and reflections wrap each bend together.
void lettres(int variant, int lod) const {
    struct Piece {
        std::string_view word;
        F rim, base, top;
        float rake, slash;
    };
    static constexpr Piece pieces[]{
        {"IKAROS", {.12, .99, 1}, {1, .19, .035}, {1, .77, .12}, .45, .075},
        {"FPV", {1, .87, .12}, {.95, .025, .27}, {1, .31, .59}, .58, -.12},
        {"SEINE", {1, .59, .10}, {.025, .22, .98}, {.10, .93, 1}, .24, .095},
        {"PARIS", {.98, .12, .43}, {.99, .31, .035}, {1, .93, .34}, -.25, -.10},
        {"REVE", {.35, 1, .75}, {.40, .06, .94}, {1, .39, .87}, .36, .085},
        {"ONDE", {1, .32, .055}, {.025, .59, .44}, {.77, 1, .16}, .09, -.065},
    };
    const auto &[word, rim, base, top, rake, slash] = pieces[variant];
    const F ink{.009, .008, .032}, gleam{1, .995, .91};
    const F depth = base * .23f + F(.05, .01, .085);
    // Bounce each baseline independently of the cap line. Leave room above
    // the first E of RÊVE for a wide, separate accent.
    static constexpr float floorY[][6]{
        {.97, 1.10, .99, 1.13, 1.04, 1.17}, {1.19, .96, 1.13},       {1.14, 1.03, .96, 1.14, 1.27},
        {1.23, 1.06, 1.16, .99, 1.05},      {.97, 1.13, 1.05, 1.19}, {1.07, 1.18, .98, 1.13}};
    static constexpr float capY[][6]{
        {3.41, 3.54, 3.34, 3.53, 3.40, 3.60}, {3.49, 3.26, 3.61},       {3.56, 3.28, 3.37, 3.57, 3.39},
        {3.62, 3.42, 3.35, 3.21, 3.48},       {3.39, 3.02, 3.39, 3.55}, {3.40, 3.55, 3.34, 3.53}};
    auto em = [](char c) { return c == 'I' ? .61f : c == 'A' || c == 'V' ? 1.13f : 1.f; };
    float units = 0;
    for (char c : word)
        units += em(c);
    const float gap = .105f, left = .55f + .5f * std::abs(rake);
    const float unit = (8.f - 2 * left - gap * (word.size() - 1)) / units;
    float x = left;
    for (size_t j = 0; j < word.size(); ++j) {
        char c = word[j];
        const float w = unit * em(c), low = floorY[variant][j], high = capY[variant][j];
        auto at = [&](F2 a) {
            float v = a.y / 140.f;
            return F2(x + w * a.x * .01f + rake * (v - .5f), std::lerp(low, high, v));
        };
        auto stroke = [&](std::initializer_list<F2> path, bool hole = false) {
            std::array<F2, 16> face{}, edge{}, outline{};
            int n = 0;
            for (F2 a : path)
                face[n++] = at(a);
            auto draw = [&](auto &v, F colour, int layer) { facet(std::span(v).first(n), colour, layer); };
            if (hole) {
                draw(face, ink, 10);
                return;
            }
            // Outward mitres along the two incident edges, in wall metres.
            // Cap the tips so narrow serifs don't stab the next letter.
            for (int i = 0; i < n; ++i) {
                F2 d = glm::normalize(face[(i + 1) % n] - face[i]);
                edge[i] = {d.y, -d.x};
            }
            auto spread = [&](float width, F2 offset, F dye, int layer) {
                for (int i = 0; i < n; ++i) {
                    F2 a = edge[i], b = edge[(i + n - 1) % n];
                    outline[i] = face[i] + offset + width * (a + b) / std::max(.70f, 1.f + glm::dot(a, b));
                }
                draw(outline, dye, layer);
            };
            spread(.165f, {.02f, -.044f}, rim, 4);
            if (lod == 2)
                spread(.087f, {.049f, -.079f}, depth, 5);
            spread(.077f, F2(0), ink, 6);
            draw(face, base, 7);
            // A single diagonal colour break crosses all the strokes.
            auto above = [&](float cut, F tint, int layer) {
                auto height = [&](F2 a) { return a.y - cut - slash * (a.x - 4); };
                F2 a = face[n - 1];
                int k = 0;
                for (int i = 0; i < n; ++i) {
                    F2 b = face[i];
                    float ha = height(a), hb = height(b);
                    if ((ha < 0) != (hb < 0))
                        outline[k++] = glm::mix(a, b, ha / (ha - hb));
                    if (hb >= 0)
                        outline[k++] = b;
                    a = b;
                }
                if (k >= 3)
                    facet(std::span(outline).first(k), tint, layer);
            };
            if (lod == 2)
                above(2.07f, glm::mix(base, top, .49f), 8);
            above(2.17f, top, 9);
            if (lod != 2)
                return;
            // Cut a narrow specular plane into each long upper edge.
            for (int i = 0; i < n; ++i) {
                F2 p = face[i], q = face[(i + 1) % n];
                float len = glm::length(q - p);
                if (len < .34f)
                    continue;
                F2 d = glm::mix(p, q, .12f), e = glm::mix(p, q, .91f);
                if (edge[i].y > .82f)
                    shape({d - .025f * edge[i], e - .025f * edge[i], e - .093f * edge[i]}, gleam, 11);
                if (edge[i].x < -.76f && len > .84f) {
                    F2 tip = glm::mix(p, q, .24f);
                    shape({d - .038f * edge[i], tip - .09f * edge[i], glm::mix(p, q, .56f) - .047f * edge[i]},
                          gleam, 11);
                }
            }
        };
        switch (c) {
        case 'I':
            stroke({{17, 0}, {79, 7}, {86, 134}, {25, 126}});
            stroke({{0, 110}, {95, 104}, {100, 140}, {5, 136}});
            stroke({{4, 0}, {96, 2}, {100, 32}, {0, 26}});
            break;
        case 'K':
            stroke({{3, 2}, {37, 9}, {35, 140}, {0, 129}});
            stroke({{18, 65}, {36, 49}, {100, 127}, {70, 140}});
            stroke({{22, 61}, {69, 0}, {100, 13}, {44, 83}});
            break;
        case 'A':
            stroke({{0, 7}, {31, 0}, {63, 139}, {39, 132}});
            stroke({{40, 133}, {68, 4}, {100, 0}, {65, 140}});
            stroke({{9, 27}, {87, 34}, {80, 61}, {17, 55}});
            break;
        case 'P':
        case 'R':
            stroke({{3, 0}, {38, 8}, {35, 134}, {0, 129}});
            if (c == 'R')
                stroke({{32, 57}, {69, 0}, {100, 14}, {57, 76}});
            stroke({{2, 52}, {58, 49}, {84, 58}, {98, 82}, {98, 115}, {77, 136}, {51, 140}, {0, 129}});
            stroke({{35, 78}, {59, 81}, {68, 92}, {66, 105}, {55, 111}, {35, 109}}, true);
            break;
        case 'O':
            stroke({{0, 32},
                    {17, 7},
                    {51, 0},
                    {85, 10},
                    {100, 39},
                    {98, 111},
                    {79, 135},
                    {43, 140},
                    {13, 129},
                    {1, 104}});
            stroke({{32, 44}, {44, 33}, {58, 36}, {68, 50}, {67, 98}, {55, 108}, {40, 105}, {31, 89}}, true);
            break;
        case 'S':
            stroke({{3, 91}, {29, 88}, {39, 116}, {31, 138}, {9, 124}});
            stroke({{15, 102}, {87, 100}, {100, 131}, {64, 140}, {29, 137}});
            stroke({{2, 81}, {67, 41}, {93, 54}, {89, 70}, {17, 108}, {3, 99}});
            stroke({{64, 16}, {93, 24}, {100, 50}, {88, 70}, {63, 51}});
            stroke({{0, 10}, {41, 0}, {76, 6}, {94, 26}, {76, 41}, {12, 36}});
            break;
        case 'F':
        case 'E':
            stroke({{3, 0}, {39, 8}, {36, 130}, {0, 137}});
            stroke({{1, 100}, {91, 110}, {100, 140}, {0, 137}});
            stroke({{19, 55}, {74, 49}, {87, 82}, {18, 86}});
            if (c == 'E')
                stroke({{3, 0}, {99, 6}, {85, 39}, {9, 31}});
            break;
        case 'V':
            stroke({{0, 133}, {36, 3}, {59, 0}, {39, 140}});
            stroke({{33, 4}, {63, 0}, {100, 138}, {62, 127}});
            break;
        case 'N':
            stroke({{3, 1}, {34, 8}, {33, 129}, {0, 139}});
            stroke({{0, 133}, {67, 3}, {98, 8}, {31, 131}});
            stroke({{66, 4}, {99, 8}, {100, 140}, {68, 132}});
            break;
        case 'D':
            stroke({{1, 0}, {57, 6}, {86, 23}, {100, 55}, {98, 102}, {78, 130}, {46, 140}, {0, 133}});
            stroke({{34, 36}, {51, 42}, {66, 62}, {66, 94}, {53, 105}, {34, 107}}, true);
            break;
        }
        if (variant == 4 && j == 1) {
            stroke({{7, 156}, {31, 153}, {60, 175}, {48, 189}});
            stroke({{41, 174}, {75, 153}, {97, 158}, {52, 189}});
        }
        x += w + gap;
    }

    // Each signature has its own flourish. Carry the large marks into
    // mid-distance, but drop the small glints and facets there.
    switch (variant) {
    case 0: // Flight feathers
        for (int i = 0; i < 3; i++) {
            float y = 1.77f + i * .31f;
            shape({{.25f, y}, {1.31f, y + .08f}, {1.16f, y + .19f}}, rim, 4);
        }
        shape({{.42f, .61f}, {5.87f, .68f}, {7.52f, .89f}, {3.74f, .79f}}, rim, 4);
        break;
    case 1: // Chequered speed trail below the bowl of the P
        for (int i = 0; i < 6; i++)
            for (int row = 0; row < 2; row++) {
                float a = 3.55f + i * .249f + row * .05f, b = 1.03f + row * .249f + i * .038f;
                shape({{a, b}, {a + .249f, b + .038f}, {a + .299f, b + .287f}, {a + .05f, b + .249f}},
                      (i + row) % 2 ? gleam : ink, (i + row) % 2 ? 12 : 10);
            }
        break;
    case 2: // The wake doubles back on itself
        shape({{.44f, .83f}, {2.25f, .59f}, {2.71f, .82f}}, rim, 4);
        shape({{2.25f, .59f}, {6.64f, .87f}, {2.71f, .82f}}, rim, 4);
        shape({{3.5f, .64f}, {6.84f, .72f}, {7.54f, 1.03f}}, rim, 4);
        break;
    case 3: // Three points of a crown
        shape({{4.48f, 3.54f}, {4.85f, 3.65f}, {4.37f, 3.86f}}, rim, 4);
        shape({{4.74f, 3.55f}, {5.19f, 3.48f}, {4.97f, 3.90f}}, rim, 4);
        shape({{5.06f, 3.51f}, {5.42f, 3.43f}, {5.62f, 3.82f}}, rim, 4);
        break;
    case 4: // Two comets
        shape({{.41f, 3.77f}, {1.03f, 3.55f}, {2.24f, 3.49f}}, rim, 4);
        shape({{4.04f, .68f}, {7.62f, .70f}, {6.29f, .92f}}, rim, 4);
        break;
    case 5: // A pulse under the lettering
        for (int i = 0; i < 25; i++) {
            float x = .64f + .278f * i;
            float h = .09f + .29f * std::abs(sinf(i * .69f));
            shape({{x, .59f}, {x + .112f, .59f}, {x + .19f, .59f + h}, {x + .078f, .59f + h}}, rim, 4);
        }
    }
    if (lod != 2)
        return;
    auto glint = [&](float cx, float cy, float r) {
        shape({{cx - r, cy}, {cx, cy - .21f * r}, {cx + r, cy}, {cx, cy + .21f * r}}, gleam, 12);
        shape({{cx - .19f * r, cy}, {cx + .16f * r, cy - r}, {cx + .19f * r, cy}, {cx - .16f * r, cy + r}},
              gleam, 12);
    };
    glint(left + .5f * rake + .09f, capY[variant][0] - .10f, .24f);
    glint(7.14f, variant == 1 ? 3.28f : 1.68f, .18f);
}
