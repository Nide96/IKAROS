// Author the small bilingual shop atlas. All marks are original drawings.
// The three bands are lit lettering, the room and a clear foreground shelf.
#include "rivoli_shops.hpp"
#include <iostream>
#include <png.h>
#include <vector>

struct StoreArt : private GalleryArt {
    // Each channel stores an independent lettering mask. The game tints
    // the selected one, so eight names per language fit in the original strip.
    void signs(int type) {
        constexpr std::u32string_view labels[5][16] = {
            {U"CAFÉ DE L'AUBE", U"LE PETIT CAFÉ", U"LE MATIN", U"CAFÉ CRÈME", U"À LA TERRASSE", U"CAFÉ BLEU",
             U"L'ARABICA", U"LA TASSE D'OR", U"RIVER COFFEE", U"ROASTERS", U"THE EARLY BIRD", U"SUNDAY BREW",
             U"COFFEE HOUSE", U"DAYBREAK", U"THE BEAN", U"FLAT WHITE"},
            {U"BRASSERIE", U"LE COMPTOIR", U"CHEZ LÉONIE", U"LA COCOTTE", U"LE BISTROT", U"À MIDI",
             U"LA BONNE TABLE", U"LE RENDEZ-VOUS", U"LOCAL TABLE", U"KITCHEN", U"HARBOUR GRILL", U"BLUE SWAN",
             U"THE PANTRY", U"THE TERRACE", U"SALT & SAGE", U"THE PEPPER POT"},
            {U"BOULANGERIE", U"PAIN & LEVAIN", U"L'ÉPI D'OR", U"LE FOURNIL", U"AU BON PAIN", U"LA BRIOCHE",
             U"LE CROISSANT", U"BLÉ DORÉ", U"BAKEHOUSE", U"DAILY BREAD", U"FLOUR MILL", U"THE LOAF",
             U"GOLDEN CRUST", U"PASTRY SHOP", U"CRUMB & CO", U"SOURDOUGH"},
            {U"FLEURISTE", U"FLEURS & CIE", U"LES PIVOINES", U"ROSE ET LYS", U"AU BOUQUET", U"FLEUR DE MAI",
             U"LES LILAS", U"LE JARDINET", U"FLOWERS", U"BOTANICS", U"THE GREENERY", U"NATIVE BLOOM",
             U"WILDFLOWERS", U"PETALS", U"FLOWER BAR", U"LEAF & STEM"},
            {U"LIBRAIRIE", U"LIVRES RARES", U"LE MARQUE-PAGE", U"À LA PAGE", U"LA PLUME", U"LE BOUQUIN",
             U"BELLES LETTRES", U"LE CHAPITRE", U"BOOKSHOP", U"BOOKS & CO", U"THE READER", U"THE LAST PAGE",
             U"INK & PAPER", U"BOOK NOOK", U"BOOK ROOM", U"CHAPTER ONE"}};
        auto *atlas = pixels;
        std::vector<uint8_t> masks(4 * width * width);
        pixels = masks.data();
        for (int channel = 0; channel < 4; ++channel) {
            std::fill(masks.begin(), masks.end(), 0);
            for (int lang = 0; lang < 2; ++lang)
                for (int col = 0; col < 2; ++col) {
                    auto name = labels[type][8 * lang + 2 * channel + col];
                    text(name, 256 + col * 512, 49 + lang * 62, name.size() > 12 ? 39 : 42, 4, 0xffffff);
                }
            for (int i = 0; i < width * 124; ++i) {
                uint8_t alpha = masks[4 * i + 3];
                int x = i % 512, y = (i / width) % 62;
                if (alpha && (x < 12 || x >= 500 || y < 2 || y > 59))
                    throw std::runtime_error("Sign outside its padded cell");
                atlas[4 * i + channel] = alpha;
            }
        }
        pixels = atlas;
    }
    void espresso(int x, int y) {
        box(x - 81, y - 97, 162, 94, 0x2d2726);
        box(x - 76, y - 93, 152, 74, 0x77645a);
        box(x - 80, y - 100, 160, 50, 0x982e23);
        box(x - 73, y - 95, 145, 4, 0xe68c65);
        box(x - 78, y - 52, 156, 6, 0xe7d0ac);
        oval(x, y - 75, 17, 17, 0x392b24);
        oval(x, y - 75, 13, 13, 0xffedbe);
        box(x - 1, y - 83, 3, 10, 0x4c3728);
        for (int i : {-1, 1}) {
            box(x + i * 46 - 8, y - 48, 16, 10, 0xbca484);
            oval(x + i * 46, y - 75, 7, 7, 0xf5c783);
            cup(x + i * 46, y - 10, 10);
            cup(x + i * 25, y - 99, 13);
        }
        box(x - 85, y - 9, 170, 7, 0xcdb89d);
    }
    void placeSetting(int x, int y) {
        for (int i = 0; i < 5; ++i) {
            oval(x, y - 8 * i, 53, 10, 0xb5a68e);
            oval(x, y - 8 * i - 3, 52, 9, 0xf4e4bc);
        }
        oval(x, y - 36, 40, 6, 0xc6b591);
        for (int i : {-1, 1}) {
            int gx = x + i * 78;
            oval(gx, y, 17, 4, 0xcab693);
            box(gx - 2, y - 39, 4, 39, 0xd1bb93);
            oval(gx, y - 58, 21, 24, 0xab9a84);
            oval(gx, y - 61, 18, 24, 0x7d6250);
            oval(gx, y - 52, 17, 15, 0x812d27);
            oval(gx, y - 60, 16, 5, 0xc6543e);
            box(gx - 13, y - 71, 3, 24, 0xffebce);
            oval(gx, y - 79, 18, 4, 0xe0c49f);
            oval(gx, y - 79, 15, 2, 0x745139);
        }
    }
    void cup(int x, int y, int r) {
        oval(x, y, r + 9, 6, 0xead8b1);
        oval(x + r, y - r, r / 2 + 2, r / 2 + 2, 0xe7d5b6);
        oval(x + r, y - r, r / 2 - 2, r / 2 - 2, 0x68411e);
        oval(x, y - r, r, r, 0xf1dec1);
        box(x - r, y - r - 6, r * 2, 8, 0xf4e2c4);
        oval(x, y - r - 6, r, 6, 0xffedc9);
        oval(x, y - r - 6, r - 3, 4, 0x643414);
    }
    void plant(int x, int y, int r, bool rose) {
        const RGB blooms[] = {0xda5252, 0xf0b14f, 0xe48596, 0xebe1af, 0x96527a, 0xff8673};
        for (int i = 0; i < 32; ++i) {
            float a = i * 2.396f, l = (.29f + .71f * roll(100) / 100.f) * r;
            int u = x + int(std::cos(a) * l), v = y - r - int((.6f + .77f * std::sin(a)) * l);
            oval(u, v, r / 3, r / 4, i % 3 ? 0x577534 : 0x9ca150);
            if (rose && !(i % 3)) {
                oval(u, v - 6, r / 4, r / 4, blooms[roll(6)]);
                oval(u + 1, v - 5, r / 12, r / 12, 0xffca4e);
            }
        }
        box(x - r / 2, y - r, r, r, 0x8c4e31);
        box(x - r / 2 + 3, y - r, r / 4, r, 0xc3794d);
        box(x - r / 2 - 4, y - r, r + 8, 8, 0xecac71);
    }
    void stock(int type, int x, int y, int w, bool front) {
        if (type == 3)
            plant(x + w / 2, y, front ? 77 : 50, true);
        else if (type == 0) {
            if (front && x < 260)
                espresso(x + w / 2, y);
            else if (front || roll(3) == 0) {
                tart(x + w / 4, y - 3, front ? 47 : 36);
                cup(x + w * 3 / 4, y - 8, front ? 33 : 20);
            } else
                for (int i = 0; i < 4; ++i)
                    cup(x + w * (1 + 2 * i) / 8, y - roll(7), 18);
        } else if (type == 1) {
            if ((front && x < 520) || (!front && !roll(4)))
                placeSetting(x + w / 2, y - 5);
            else if (front) {
                bottle(x + 48, y, 46, 129);
                plant(x + 150, y, 53, true);
            } else
                for (int i = 0; i < 5; ++i)
                    bottle(x + w * (1 + 2 * i) / 10, y, 24, 64 + roll(27));
        } else
            goods(type == 2 ? 1 : 0, x, y, w, front);
    }
    void plate(uint8_t *dst, int type) {
        pixels = dst;
        seed = 19397 + 117 * type;
        signs(type);

        // Timber shelves, tiled splashback, warm lights, a ceiling frieze.
        box(0, 132, 1024, 595, 0x402218);
        constexpr RGB back[] = {0x967043, 0x8a5234, 0xb47d56, 0x77835c, 0x76513a};
        for (int j = 0; j < 18; ++j)
            for (int i = -1; i < 19; ++i)
                box(i * 61 + (j % 2) * 30, 138 + j * 30, 59, 28, back[type], .86f + .0017f * roll(120));
        for (int i = 0; i < 4; ++i) {
            int x = 25 + i * 246;
            if (i == 1 && type < 3) {
                box(x, 235, 237, 245, 0x4d3025);
                box(x + 7, 242, 223, 231, 0x20312c);
                text(type == 0   ? U"ESPRESSO"
                     : type == 1 ? U"MENU"
                                 : U"BRIOCHE",
                     x + 119, 284, 25, 3, 0xf9dda2);
                for (int n = 0; n < 6; ++n) {
                    box(x + 26, 305 + n * 27, 107 + roll(31), 4, 0xcac59a);
                    box(x + 183, 305 + n * 27, 20, 4, 0xcac59a);
                }
            } else {
                for (int row = 0; row < 2; ++row) {
                    const int y = 342 + row * 138;
                    box(x, y - 118, 238, 119, 0x381f14);
                    box(x + 9, y - 113, 220, 110, back[type], .65);
                    stock(type, x + 11, y - 6, 213, false);
                    box(x, y, 238, 9, 0x4b2e22);
                    box(x, y + 6, 238, 3, 0xffbe6e);
                }
            }
            int cx = x + 118;
            box(cx - 2, 135, 4, 62, 0x231e14);
            oval(cx, 197, 36, 22, 0x46342a);
            oval(cx, 209, 36, 9, 0xffaf55);
            oval(cx, 208, 26, 8, 0xffedaf);
        }
        for (int x : {12, 263, 509, 755, 1002})
            box(x, 132, 10, 581, 0x382016);
        box(0, 575, 1024, 152, 0x522d1b);
        for (int i = 0; i < 38; ++i)
            box(i * 27, 581, 23, 138, 0xbb7449, .75f + .002f * roll(100));
        box(0, 568, 1024, 14, 0x331c10);
        box(0, 568, 1024, 4, 0xeebe78);
        for (int i = 0; i < 4; ++i)
            if (i == 3 || (i == 0 && type != 4))
                plant(138 + i * 246, 567, 40, type == 3);
            else
                stock(type, 31 + i * 244, 563, 213, false);
        for (int y = 133; y < 726; ++y)
            for (int x = 0; x < 1024; ++x) {
                float u = (x - 512.f) / 532.f, v = (y - 404.f) / 362.f;
                const float beam = (std::cos(float(x - 141) * .0255f) + 1) * .5f;
                const float value = .83f + .29f * beam - .23f * (u * u + v * v) + roll(10) * .008f;
                auto p = pixels + (y * 1024 + x) * 4;
                for (int c = 0; c < 3; c++)
                    p[c] = uint8_t(std::clamp(p[c] * value, 0.f, 255.f));
            }
        for (int i = 0; i < 4; ++i) {
            int x = 20 + i * 248;
            int y = (i == 0 || i == 3) ? 966 : 927;
            box(x, y, 237, 1015 - y, 0x6a381e);
            box(x, y + 5, 237, 4, 0xedb568);
            box(x + 81, y + 16, 75, 22, 0xe4c89e);
            box(x + 95, y + 24, 46, 3, 0x59351f);
            stock(type, x + 6, y - 2, 226, true);
        }
        box(0, 1007, 1024, 4, 0xf9bf73);
    }
};

int main(int argc, char **argv) {
    if (argc != 2)
        return 2;
    constexpr int width = 1024, size = 608, layers = 5;
    StoreArt art;
    std::vector<uint8_t> result(size * size * 4 * layers);
    for (int layer = 0; layer < layers; ++layer) {
        std::vector<uint8_t> pixels(width * width * 4);
        art.plate(pixels.data(), layer);
        // Integrate an exact area in common 1/19-pixel units (1024/608=32/19).
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x) {
                int rgb[4]{};
                for (int j = y * 32 / 19; j * 19 < (y + 1) * 32; ++j)
                    for (int i = x * 32 / 19; i * 19 < (x + 1) * 32; ++i) {
                        auto weight = [](int a, int b) {
                            return std::min((a + 1) * 32, (b + 1) * 19) - std::max(a * 32, b * 19);
                        };
                        const int w = weight(y, j) * weight(x, i);
                        for (int c = 0; c < 4; ++c)
                            rgb[c] += w * pixels[4 * (j * width + i) + c];
                    }
                for (int c = 0; c < 4; ++c)
                    result[4 * ((layer * size + y) * size + x) + c] = uint8_t((rgb[c] + 512) / 1024);
            }
    }
    png_image out{};
    out.version = PNG_IMAGE_VERSION;
    out.width = size;
    out.height = size * layers;
    out.format = PNG_FORMAT_RGBA;
    if (!png_image_write_to_file(&out, argv[1], 0, result.data(), 0, nullptr))
        throw std::runtime_error(out.message);
}
