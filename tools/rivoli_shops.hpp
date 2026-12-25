#pragma once
#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string_view>

// The three window layers have equal UV rectangles. Draw the gilt lettering
// on clear glass, the rear room and an independent near display. The shader
// projects these at different depths and clips them to the window recess.
class GalleryArt {
  protected:
    FT_Library lib{};
    FT_Face font{};
    uint8_t *pixels{};
    unsigned seed{};
    using RGB = uint32_t;
    static constexpr int width = 1024;
    int roll(int n) {
        seed = 1664525u * seed + 1013904223u;
        return int((seed >> 8) % unsigned(n));
    }
    void dot(int x, int y, RGB color, float light = 1.f, int alpha = 255) {
        if (x < 0 || y < 0 || x >= width || y >= width)
            return;
        auto p = pixels + (width * y + x) * 4;
        for (int i = 0; i < 3; i++) {
            int c = int((color >> (16 - i * 8)) & 255);
            int v = std::clamp(int(c * light + .5f), 0, 255);
            p[i] = uint8_t((v * alpha + p[i] * (255 - alpha) + 127) / 255);
        }
        p[3] = uint8_t(alpha + (p[3] * (255 - alpha) + 127) / 255);
    }
    void box(int x, int y, int w, int h, RGB color, float light = 1.f) {
        for (int j = y; j < y + h; j++)
            for (int i = x; i < x + w; i++)
                dot(i, j, color, light);
    }
    void oval(int x, int y, int a, int b, RGB color) {
        for (int j = -b; j <= b; j++)
            for (int i = -a; i <= a; i++) {
                float u = float(i) / a, v = float(j) / b;
                float d = 1.f - u * u - v * v;
                if (d >= 0)
                    dot(x + i, y + j, color, .63f + .42f * std::sqrt(d) - .15f * (u + v));
            }
    }
    void text(std::u32string_view title, int x, int y, int height, int tracking, RGB ink) {
        if (FT_Set_Pixel_Sizes(font, 0, height))
            throw std::runtime_error("Shop type size");
        int length = 0;
        for (auto c : title) {
            if (FT_Load_Char(font, c, FT_LOAD_RENDER))
                throw std::runtime_error("Shop lettering");
            length += int(font->glyph->advance.x >> 6) + tracking;
        }
        x -= (length - tracking) / 2;
        for (auto c : title) {
            if (FT_Load_Char(font, c, FT_LOAD_RENDER))
                throw std::runtime_error("Shop lettering");
            auto glyph = font->glyph;
            const auto &mask = glyph->bitmap;
            for (int j = 0; j < int(mask.rows); ++j)
                for (int i = 0; i < int(mask.width); ++i)
                    dot(x + i + glyph->bitmap_left, y + j - glyph->bitmap_top, ink, 1.f,
                        mask.buffer[j * mask.pitch + i]);
            x += int(glyph->advance.x >> 6) + tracking;
        }
    }
    void book(int x, int y, int w, int h) {
        constexpr RGB leather[]{0x7d3228, 0x964635, 0x284344, 0x274445, 0xbc7439, 0xc0ad7d,
                                0x453340, 0x525738, 0xc08d50, 0x93492e, 0x323441};
        RGB color = leather[roll(11)];
        for (int i = 0; i < w; i++) {
            float f = float(i) / w;
            box(x + i, y - h, 1, h, color, .42f + .66f * std::sin((f + .05f) * 3.05f));
        }
        int margin = h / 11;
        for (int k : {h - margin, margin, margin + 4, h * 2 / 3})
            box(x + 1, y - k, w - 3, 2, 0xd3a968);
        box(x + 2, y - h + margin + 4, w - 4, h / 6, 0x241815);
        for (int j = 0; j < 2; j++)
            box(x + w / 4, y - h + margin + 7 + j * h / 14, w / 2, 1, 0xe6d4a0);
    }
    void bottle(int x, int y, int w, int h) {
        constexpr RGB liquid[]{0xf3b24c, 0x789797, 0xd0a47c, 0xc57859, 0x568b74, 0xc29d69};
        RGB color = liquid[roll(6)];
        int edge = w / 2, top = y - h;
        oval(x, y + 1, edge + 3, 4, 0x3b2218);
        box(x - edge, top, w, h, 0x3c2a22);
        box(x - edge + 2, top + 2, w - 4, h - 6, color);
        box(x - edge + 5, top + 2, w - 9, 3, 0xffdb9e);
        box(x + edge - 7, top + 3, 3, h - 6, 0x96643e);
        box(x - edge + 4, top + 2, 3, h - 9, 0xffe6c6);
        box(x - edge + 3, y - 4, w - 6, 3, 0xc3ac81);
        box(x - w / 6, top - 5, w / 3, 6, 0xebc584);
        box(x - w / 4, top - h / 4, w / 2, h / 4 - 4, roll(3) ? 0x342622 : 0xc39d59);
        box(x - w / 4 + 2, top - h / 4 + 1, 2, h / 4 - 5, 0xf6d792);
        box(x - w / 3, top + h / 4, w * 2 / 3, h / 2, 0xf8e8cb);
        box(x - w / 5, top + h / 2, w * 2 / 5, 1, 0x39211d);
        oval(x, top + h / 2 - 5, 2, 2, 0x705631);
    }
    void tart(int x, int y, int w) {
        int h = w / 4;
        oval(x, y + 2, w + 5, h, 0xd2c3ad);
        oval(x, y - h, w, h + 1, 0xcc8139);
        oval(x, y - h - 5, w - 2, h, 0xffde9b);
        for (int i = 0; i < 9; i++) {
            float t = i * .69813f;
            oval(x + int(.64f * w * std::cos(t)), y - h - 8 + int(.75 * h * std::sin(t)), w / 6, w / 5,
                 roll(4) ? 0xbe2730 : 0x594463);
        }
        oval(x, y - h - 10, w / 4, w / 4, 0xffecd4);
        oval(x + 4, y - h - 17, w / 10, w / 7, 0xea4738);
    }
    void goods(unsigned type, int x, int y, int span, bool near) {
        if (!type) {
            for (int j = 1; j + 20 < span;) {
                int w = (near ? 22 : 14) + roll(10), h = (near ? 122 : 65) + roll(near ? 42 : 25);
                if (j + w > span)
                    break;
                book(x + j, y, w, h);
                j += w + 1;
            }
        } else if (type == 1) {
            int count = near ? 3 : 4;
            int w = span / (2 * count) - 5;
            for (int i = 0; i < count; i++) {
                int at = x + (2 * i + 1) * span / (2 * count);
                if (i % 2 == 0)
                    tart(at, y - 8, w);
                else {
                    RGB shades[]{0xe7a192, 0xaec580, 0xc5915d, 0xe6b552};
                    for (int j = 0; j < (near ? 5 : 3); j++) {
                        int h = w / 2;
                        RGB c = shades[(i + j) % 4];
                        int v = y - (j * 2 + 1) * h;
                        oval(at, v, w, h, c);
                        box(at - w + 4, v - 2, 2 * w - 8, 5, 0xf3dbbb);
                    }
                }
            }
        } else {
            int count = near ? 4 : 6;
            for (int i = 0; i < count; i++)
                bottle(x + (2 * i + 1) * span / (2 * count), y, span / count - 11,
                       (near ? 78 : 39) + roll(near ? 38 : 29));
        }
    }
    void room(unsigned type) {
        RGB panel = type == 0 ? 0x513129 : type == 1 ? 0x746550 : 0x373936;
        box(0, 132, width, 596, panel);
        for (int k = 0; k < 4; k++) {
            int x = 28 + 244 * k;
            box(x, 160, 236, 546, 0x201610);
            box(x + 3, 164, 230, 535, 0xc3975d);
            box(x + 6, 166, 224, 531, 0x452a18);
            for (int j = 0; j < 4; j++) {
                int y = 310 + j * 118;
                box(x + 10, y - 103, 216, 103, panel, 1.08f);
                for (int l = 0; l < 36; l++)
                    box(x + 11, y - 101 + l, 213, 1, 0xedb568, .41f + .43f * std::exp(-l * .07f));
                goods(type, x + 10, y - 4, 215, false);
                box(x + 9, y - 4, 218, 10, 0x331d15);
                box(x + 9, y - 3, 218, 3, 0xe0ae63);
                box(x + 93, y - 3, 49, 10, 0xe2c189);
                box(x + 101, y + 1, 31, 2, 0x573721);
            }
            box(x + 27, 184, 182, 2, 0xa77842);
            oval(x + 118, 184, 9, 7, 0xf9cb72);
        }
        // Pools from recessed brass spotlights, with falloff at the
        // bookcase uprights and towards the skirting.
        for (int y = 132; y < 728; ++y)
            for (int x = 0; x < width; x++) {
                float h = float(y - 132) / 596;
                float u = float((x + 227) % 244 - 122) / (66.f + 92.f * h);
                float lamp = .60f + .76f * std::exp(-u * u);
                float value = lamp * (1.15f - .42f * h) + .013f * (roll(7) - 3);
                auto pixel = pixels + (y * width + x) * 4;
                for (int c = 0; c < 3; c++)
                    pixel[c] = uint8_t(std::clamp(int(pixel[c] * value * (1.f - .064f * c)), 0, 255));
            }
        // Display island, below a separate, transparent near plane.
        for (int x : {145, 386, 638, 879}) {
            int y = x == 386 || x == 638 ? 928 : 962;
            box(x - 117, y, 234, 1006 - y, 0x392b24);
            box(x - 116, y + 5, 232, 3, 0xe1b671);
            box(x - 114, y + 11, 228, 1001 - y, 0x72452b);
            goods(type, x - 104, y - 1, 208, true);
            box(x - 36, y + 11, 72, 23, 0xf4e1b4);
            box(x - 25, y + 18, 50, 2, 0x704826);
            box(x - 17, y + 24, 34, 2, 0xb3835a);
        }
        box(13, 997, 998, 12, 0x40291b);
        box(13, 997, 998, 3, 0xecc88a);
    }

  public:
    GalleryArt() {
        if (FT_Init_FreeType(&lib))
            throw std::runtime_error("FreeType");
        if (FT_New_Face(lib, "fonts/OpenSans-Bold.ttf", 0, &font)) {
            FT_Done_FreeType(lib);
            throw std::runtime_error("Open Sans");
        }
    }
    ~GalleryArt() {
        FT_Done_Face(font);
        FT_Done_FreeType(lib);
    }
    GalleryArt(const GalleryArt &) = delete;
    void paint(uint8_t *target, unsigned type) {
        constexpr std::u32string_view titles[] = {U"LIBRAIRIE", U"PÂTISSERIE", U"PARFUMERIE"};
        pixels = target;
        seed = 15 + type * 103;
        room(type);
        text(titles[type], 512, 96, 79, 21, 0xffdf98);
        for (int x : {91, 933}) {
            box(x - 51, 67, 103, 2, 0xd1a465);
            oval(x, 68, 9, 9, 0xffde8a);
        }
    }
};
