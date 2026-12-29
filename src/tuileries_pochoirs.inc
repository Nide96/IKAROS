// Four cut-paper fantasies for the Louvre tunnel. Coordinates are in metres.
void pochoir(int variant, int lod) const {
    const F sun{1.f, .755f, .075f}, coral{1.f, .144f, .211f}, mint{.084f, .907f, .823f};
    const bool fine = lod == 2;
    auto band = [&](F2 a, F2 b, float width, F dye, int layer) {
        F2 n = glm::normalize(F2(a.y - b.y, b.x - a.x)) * (.5f * width);
        shape({a + n, b + n, b - n, a - n}, dye, layer);
    };
    auto box = [&](float x, float y, float w, float h, F dye, int layer) {
        shape({{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}}, dye, layer);
    };
    auto star = [&](float x, float y, float r, F dye, int layer) {
        float a = .13f * r;
        shape({{x - r, y}, {x, y + a}, {x + r, y}, {x, y - a}}, dye, layer);
        shape({{x, y - r}, {x + a, y}, {x, y + r}, {x - a, y}}, dye, layer);
    };
    auto disc = [&](float x, float y, float r, F dye, int layer) {
        circle(x, y, r, dye, layer, fine ? 16 : 9);
    };
    switch (variant) {
    case 0: { // Trois, deux, un... Paris ! The iron lady on twin boosters.
        disc(4, 2.54f, 1.14f, coral, 4);
        for (float s : {-1.f, 1.f}) {
            auto p = [&](float a, float b) { return F2(4 + s * a, b); };
            // Rolled clouds of exhaust and long tapered jets.
            for (int j = 0; j < (fine ? 7 : 4); ++j) {
                float a = 1.47f + j * (fine ? .30f : .54f);
                float r = .31f + .086f * cosf(j * 2.35f);
                disc(4 + s * a, .59f + r, r, mint, 4);
                if (fine)
                    disc(4 + s * (a + .06f), .61f + r, .67f * r, paper, 5);
            }
            shape({p(.72, 1.52), p(1.09, 1.52), p(2.56, .74), p(1.26, .59)}, sun, 6);
            shape({p(.79, 1.52), p(.99, 1.52), p(1.76, .94)}, coral, 7);
            shape({p(.79, 1.49), p(.77, .59), p(.99, 1.49)}, paper, 8);
            for (int j = -1; j < 3; ++j) {
                float y = 2.53f + .39f * j;
                shape({p(1.32f, y), p(2.96f, y + .21f * j), p(1.43f, y - .11f)}, sun, 5);
            }
            // Tapered cross-braced legs, flaring below the first platform.
            shape({p(.04, 3.55), p(.13, 3.54), p(.28, 2.58), p(.12, 2.58)}, carbon, 8);
            shape({p(.12, 2.58), p(.28, 2.58), p(.59, 1.98), p(.31, 1.98)}, carbon, 8);
            shape({p(.31, 1.98), p(.59, 1.98), p(1.04, 1.52), p(.68, 1.52)}, carbon, 8);
            shape({p(.15, 3.42), p(.31, 2.56), p(.24, 2.56)}, sun, 9);
            shape({p(.27, 2.56), p(1.05, 1.56), p(.49, 2.02)}, sun, 9);
            box(4 + s * .88f - .24f, 1.45f, .48f, .13f, sun, 9);
            if (fine) {
                band(p(.12, 2.78), p(-.12, 3.07), .033f, paper, 10);
                band(p(.25, 2.50), p(-.4, 2.06), .04f, paper, 10);
                band(p(.46, 1.96), p(.86, 1.59), .045f, paper, 10);
                star(4 + s * 2.07f, 1.66f, .22f, paper, 10);
                star(4 + s * 3.23f, 2.87f, .30f, paper, 10);
            }
        }
        // The circular cutout beneath the observation deck leaves the sky visible.
        // Arch spandrels follow the inner curve, one convex strip at a time.
        for (int k = 0; k < 10; ++k) {
            float a = float(pi * k / 10), b = float(pi * (k + 1) / 10);
            F2 p{4 + .67f * cosf(a), 1.47f + .44f * sinf(a)}, q{4 + .67f * cosf(b), 1.47f + .44f * sinf(b)};
            shape({p, q, {q.x, 1.98f}, {p.x, 1.98f}}, carbon, 8);
        }
        box(3.27f, 1.98f, 1.46f, .095f, sun, 9);
        box(3.60f, 2.53f, .8f, .096f, sun, 9);
        box(3.84f, 3.44f, .32f, .11f, sun, 9);
        box(3.97f, 3.53f, .06f, .32f, sun, 9);
        star(4, 3.77f, .15f, paper, 11);
        if (fine)
            for (int k = -4; k <= 4; k++)
                box(3.97f + .134f * k, 1.996f, .06f, .052f, carbon, 11);
        break;
    }
    case 1: { // Marée haute. A humpback floating between zinc roofs and a rising moon.
        const F blue{.088f, .477f, .997f};
        disc(5.77f, 2.75f, 1.08f, coral, 4);
        for (int k = 0; k < 7; ++k) {
            float x = .37f + k * 1.04f, y = .83f + .122f * cosf(1.9f * k);
            box(x, .57f, 1.01f, y - .57f, blue, 4);
            shape({{x, y}, {x + 1.01f, y}, {x + .81f, y + .30f}, {x + .16f, y + .30f}}, mint, 5);
            box(x + .56f, y + .24f, .105f, .26f, mint, 5);
            if (fine)
                for (float w : {.25f, .76f})
                    box(x + w, y + .028f, .105f, .119f, carbon, 6);
        }
        // Paired flukes, peduncle, dorsal ridge and the long rounded head.
        shape({{.37, 3.6}, {1.07, 3.42}, {1.49, 3.07}, {1.67, 2.63}, {.99, 2.91}}, mint, 6);
        shape({{1.42, 2.64}, {1.59, 3.32}, {2.11, 3.69}, {2.04, 3.18}, {1.78, 2.72}}, mint, 6);
        shape({{1.39, 2.85}, {3.47, 2.62}, {3.28, 1.83}, {1.99, 2.23}}, blue, 7);
        shape({{2.57, 2.49}, {2.96, 2.99}, {3.71, 2.65}}, mint, 6);
        shape({{2.15, 2.40},
               {3.78, 2.86},
               {5.52, 3.01},
               {6.27, 2.97},
               {6.73, 2.83},
               {6.98, 2.61},
               {7.02, 2.39},
               {6.88, 2.09},
               {6.43, 1.83},
               {5.57, 1.62},
               {4.32, 1.59},
               {3.41, 1.77}},
              blue, 7);
        shape({{1.58, 2.74},
               {3.82, 2.92},
               {5.69, 3.07},
               {6.35, 3.01},
               {6.78, 2.86},
               {6.97, 2.67},
               {5.23, 2.64},
               {2.97, 2.61}},
              mint, 8);
        shape({{3.11, 1.96}, {4.68, 1.90}, {4.38, 1.57}, {3.62, 1.73}}, paper, 8);
        shape({{4.68, 1.90}, {6.11, 2.00}, {5.69, 1.62}, {4.38, 1.57}}, paper, 8);
        shape({{6.11, 2.00}, {6.99, 2.39}, {6.85, 2.08}, {6.48, 1.81}, {5.69, 1.62}}, paper, 8);
        band({5.68, 1.92}, {6.42, 2.096}, .051f, carbon, 9);
        band({6.42, 2.096}, {6.96, 2.4}, .051f, carbon, 9);
        disc(5.36f, 2.30f, .145f, carbon, 9);
        disc(5.4f, 2.34f, .049f, paper, 10);
        if (fine) {
            for (int k = 0; k < 7; k++) {
                float x = 4.79f + .203f * k;
                band({x, 1.86f + .008f * k}, {x + .11f, 1.62f + .019f * k}, .029f, blue, 10);
            }
            for (int k = 0; k < 5; k++)
                circle(3.07f + k * .33f, 2.51f + .055f * k, .043f, paper, 11, 7);
            for (F2 a : {F2(2.76f, 3.5f), F2(7.19f, 3.15f)}) {
                shape({a, a + F2(-.42f, .18f), a + F2(-.17f, .15f)}, paper, 9);
                shape({a, a + F2(.39f, .04f), a + F2(.18f, .10f)}, paper, 9);
            }
        }
        shape({{4.68, 2.07}, {4.3, 1.64}, {3.45, 1.33}, {2.91, 1.4}, {3.79, 1.98}}, carbon, 10);
        shape({{4.39, 1.99}, {4.06, 1.64}, {3.18, 1.42}, {3.83, 1.88}}, mint, 11);
        // Three arcs of spray break free of the mask.
        shape({{4.55, 3.12}, {3.74, 3.69}, {4.04, 3.69}}, paper, 9);
        shape({{4.63, 3.15}, {4.42, 3.88}, {4.65, 3.8}}, paper, 9);
        shape({{4.7, 3.13}, {4.94, 3.64}, {5.25, 3.69}}, paper, 9);
        break;
    }
    case 2: { // Dernière rame pour Saturne. A mint Métro escapes the rails.
        const F violet{.68f, .27f, .99f};
        disc(1.58f, 3.04f, .59f, violet, 4);
        shape({{.34, 2.52}, {1.31, 3.07}, {2.85, 3.58}, {1.88, 3.03}}, sun, 5);
        for (int k = 0; k < 4; k++) {
            float y = 1.28f + .24f * k;
            shape({{.39f, y}, {3.29f, y + .15f}, {2.76f, y - .046f}}, k % 2 ? mint : coral, 4);
        }
        // Rails sweep below the train, converging in the distance.
        shape({{1.15, 1.36}, {5.87, 1.1}, {7.55, .61}, {5.94, .74}}, violet, 5);
        shape({{.53, 1.13}, {4.32, .93}, {6.36, .56}, {4.07, .75}}, coral, 6);
        for (float x : {3.28f, 4.52f, 6.20f, 7.36f})
            star(x, 3.51f + .16f * sinf(4 * x), .18f, paper, 6);
        star(1.23f, .84f, .195f, paper, 6);
        // Foreshortened side and the curved enamel cab.
        shape({{1.53, 1.49}, {1.53, 2.04}, {5.79, 3.21}, {5.79, 1.09}}, mint, 6);
        shape({{1.53, 1.49}, {1.53, 1.71}, {5.61, 1.71}, {5.61, 1.06}}, paper, 7);
        shape({{1.69, 2.08}, {1.92, 2.29}, {5.68, 3.29}, {6.33, 3.31}, {5.51, 3.02}}, paper, 7);
        for (int k = 0; k < 5; k++) {
            float x = 1.77f + .46f * k + .047f * k * k;
            float w = .37f + .091f * k;
            auto upper = [](float a) { return 1.94f + .248f * (a - 1.6f); };
            shape({{x, 1.8f}, {x, upper(x)}, {x + w, upper(x + w)}, {x + w, 1.8f}}, carbon, 8);
            if (fine) {
                float a = x + .068f, b = x + w - .055f;
                shape({{a, 1.9f}, {a, upper(a) - .084f}, {b, upper(b) - .084f}, {b, 1.9f}}, sun, 9);
                band({x + w * .48f, 1.83f}, {x + w * .48f, upper(a)}, .045f, carbon, 10);
            }
        }
        shape({{5.29, 1.09},
               {5.23, 2.74},
               {5.4, 3.13},
               {5.79, 3.31},
               {6.71, 3.31},
               {7.03, 3.15},
               {7.21, 2.75},
               {7.15, 1.29},
               {6.94, 1.02},
               {5.66, .97}},
              mint, 8);
        shape({{5.33, 1.83}, {5.41, 2.80}, {5.74, 2.98}, {6.76, 2.98}, {7.02, 2.74}, {7.08, 1.83}}, carbon,
              9);
        shape({{5.47, 1.37}, {7.03, 1.37}, {6.94, 1.09}, {5.61, 1.09}}, carbon, 9);
        box(6.14f, 1.82f, .085f, 1.14f, mint, 10);
        box(5.79f, 3.05f, .91f, .157f, sun, 10);
        for (float x : {5.61f, 6.87f}) {
            disc(x, 1.57f, .157f, sun, 10);
            if (fine)
                disc(x, 1.58f, .096f, paper, 11);
        }
        if (fine) {
            for (float x : {5.54f, 6.35f}) {
                shape({{x, 2.04f}, {x + .19f, 2.76f}, {x + .50f, 2.76f}, {x + .17f, 2.04f}}, violet, 10);
                band({x + .26f, 2.07f}, {x + .56f, 2.7f}, .047f, paper, 11);
            }
            for (int j = 0; j < 6; ++j)
                box(5.85f + .14f * j, 3.088f, .061f, .076f, carbon, 11);
            for (int j = 0; j < 3; ++j)
                box(5.90f, 1.134f + .076f * j, .66f, .033f, paper, 11);
            for (float x : {2.2f, 3.62f, 4.67f})
                disc(x, 1.36f - .086f * (x - 2.2f), .10f, carbon, 9);
        }
        break;
    }
    default: { // Battement de Seine. A clockwork heart with enamel feathers.
        const F ruby{.635f, .029f, .221f};
        for (float s : {-1.f, 1.f}) {
            auto p = [&](float a, float b) { return F2(4 + s * a, b); };
            // Each wing is cut from five separately tapered flight feathers.
            for (int k = 0; k < 5; ++k) {
                float t = 3.63f - .23f * k, x = .95f + .09f * k, y = 3.72f - .532f * k, b = 2.76f - .19f * k;
                shape({p(x, b), p(t, y), p(t - .57f, y - .43f), p(x, b - .27f)}, mint, 4);
                if (fine)
                    shape(
                        {p(x + .21f, b - .145f), p(t - .17f, y - .096f), p(t - .71f, y - .222f + .044f * k)},
                        carbon, 5);
            }
            shape({p(.88, 2.74), p(1.74, 3.25), p(3.54, 3.87), p(2.94, 3.42), p(1.34, 2.61)}, paper, 6);
            shape({p(1.35, 2.12), p(2.08, 1.38), p(1.50, 1.60)}, sun, 6);
            star(4 + 2.35f * s, 1.07f, .27f, sun, 7);
            disc(4 + .713f * s, 2.59f, .817f, coral, 7);
        }
        shape({{2.57, 2.20}, {3.22, 2.89}, {4.78, 2.89}, {5.43, 2.20}, {4, .62}}, coral, 7);
        shape({{4, .62}, {4.43, 1.64}, {5.46, 2.4}, {5.33, 2.08}}, ruby, 8);
        shape({{2.70, 2.66}, {2.9, 3.05}, {3.16, 3.21}, {3.39, 3.18}}, paper, 8);
        // Gear teeth, negative spaces and brass hub.
        for (int k = 0; k < 12; k++) {
            float a = float(k * pi / 6);
            F2 e{cosf(a), sinf(a)}, o{4.f, 2.17f};
            band(o + .63f * e, o + .91f * e, .213f, carbon, 9);
        }
        disc(4, 2.17f, .762f, carbon, 9);
        disc(4, 2.17f, .589f, sun, 10);
        disc(4, 2.17f, .43f, carbon, 11);
        if (fine)
            for (int j = 0; j < 8; j++) {
                float a = float(j * pi / 4);
                circle(4 + .516f * cosf(a), 2.17f + .516f * sinf(a), .045f, carbon, 11, 7);
            }
        shape({{4.13, 2.55}, {3.68, 2.1}, {4.02, 2.1}}, paper, 12);
        shape({{3.88, 1.78}, {4.32, 2.25}, {3.98, 2.23}}, paper, 12);
        for (int k = -1; k <= 1; ++k)
            shape({{3.93f + .28f * k, 3.48f},
                   {4.f + .42f * k, 3.91f - .1f * std::abs(k)},
                   {4.07f + .28f * k, 3.48f}},
                  sun, 10);
        break;
    }
    }
}
