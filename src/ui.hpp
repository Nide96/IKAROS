#pragma once
#include "resources.hpp"
#include "render.hpp"
#include "gl_text.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <map>
#include <cstdarg>
namespace ik {
inline std::string fmt(const char *pat, ...) {
    va_list args;
    va_start(args, pat);
    char line[384];
    vsnprintf(line, sizeof line, glText(pat), args);
    va_end(args);
    return line;
}
using C = glm::vec4;
constexpr C white{.994, .979, .932, 1}, dim{.695, .768, .79, 1}, gold{1, .653, .295, 1},
    aqua{.41, .951, .848, 1}, dark{.021, .067, .092, 1}, glass{.021, .069, .10, .78}, warn{1, .383, .226, 1};
inline C fade(C c, float a) {
    c.a = a;
    return c;
}
struct UI {
    struct Dot {
        F2 p, uv;
        C rgba;
    };
    struct Glyph {
        F2 a, b, off, size;
        float advance;
    };
    std::vector<Dot> v;
    std::map<int, Glyph> chars;
    FT_Library ft = nullptr;
    FT_Face face[4]{};
    GLuint tex = 0, vao = 0, vbo = 0;
    Shader s;
    float w = 1200, h = 750, scale = 1;
    int penX = 3, penY = 3, row = 0;
    void init() {
        if (FT_Init_FreeType(&ft))
            throw std::runtime_error("FreeType");
        const char *names[] = {"OpenSans-Regular.ttf", "OpenSans-Bold.ttf", "FiraCode-Regular.ttf",
                               "OpenSans-Light.ttf"};
        for (int i = 0; i < 4; i++) {
            for (const auto &path : std::array<std::string, 5>{
                     resource("fonts").string() + "/", "/usr/share/fonts/TTF/", "/usr/share/fonts/truetype/dejavu/",
                     "/usr/share/fonts/dejavu-sans-fonts/", "/usr/share/fonts/dejavu-sans-mono-fonts/"}) {
                if (!FT_New_Face(ft, (path + names[i]).c_str(), 0, face + i) ||
                    !FT_New_Face(ft,
                                 (path + (i == 2   ? "DejaVuSansMono.ttf"
                                          : i == 1 ? "DejaVuSans-Bold.ttf"
                                                   : "DejaVuSans.ttf"))
                                     .c_str(),
                                 0, face + i))
                    break;
            }
            if (!face[i])
                throw std::runtime_error("Police Open Sans ou DejaVu introuvable");
        }
        s.make(R"GL(#version 330 core
layout(location=0)in vec2 p;layout(location=1)in vec2 tc;layout(location=2)in vec4 col;
out vec2 uv;out vec4 c;uniform vec2 size;
void main(){gl_Position=vec4((2.*p/size-1.)*vec2(1,-1),0,1);uv=tc;c=col;})GL",
               R"GL(#version 330 core
in vec2 uv;in vec4 c;uniform sampler2D atlas;out vec4 rgba;
void main(){rgba=vec4(c.rgb,c.a*(uv.x<0.?1.:texture(atlas,uv).r));})GL");
        glGenTextures(1, &tex);
        bindTexture(tex);
        sampling();
        std::vector<unsigned char> data(2048 * 2048, 0);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 2048, 2048, 0, GL_RED, GL_UNSIGNED_BYTE, data.data());
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        for (unsigned i = 0; i < 3; i++) {
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i, i == 2 ? 4 : 2, GL_FLOAT, GL_FALSE, sizeof(Dot),
                                  reinterpret_cast<void *>(i * sizeof(F2)));
        }
    }
    ~UI() {
        if (ft) {
            for (auto f : face)
                if (f)
                    FT_Done_Face(f);
            FT_Done_FreeType(ft);
        }
    }
    void begin(int width, int height) {
        scale = min(width / 1140.f, height / 750.f);
        w = width / scale;
        h = height / scale;
        v.clear();
        bindTexture(tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    }
    void end() {
        s.use();
        s.set("size", F2(w, h));
        s.set("atlas", 0);
        bindTexture(tex);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(Dot), v.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, v.size());
        glDisable(GL_BLEND);
    }
    Glyph glyph(int ch, int font, int pixels) {
        int key = ch + font * 65536 + pixels * 262144;
        if (auto it = chars.find(key); it != chars.end())
            return it->second;
        FT_Face a = face[font];
        FT_Set_Pixel_Sizes(a, 0, pixels);
        if (FT_Load_Char(a, ch, FT_LOAD_RENDER))
            return {};
        auto g = a->glyph;
        auto &b = g->bitmap;
        if (penX + int(b.width) + 3 >= 2048) {
            penX = 3;
            penY += row + 3;
            row = 0;
        }
        if (penY + int(b.rows) + 3 >= 2048)
            throw std::runtime_error("Atlas de texte saturé");
        if (b.width && b.rows)
            glTexSubImage2D(GL_TEXTURE_2D, 0, penX, penY, b.width, b.rows, GL_RED, GL_UNSIGNED_BYTE,
                            b.buffer);
        Glyph letter{F2(penX, penY) / 2048.f, F2(penX + b.width, penY + b.rows) / 2048.f,
                     F2(g->bitmap_left, -g->bitmap_top), F2(b.width, b.rows), g->advance.x / 64.f};
        penX += b.width + 3;
        row = max(row, int(b.rows));
        return chars[key] = letter;
    }
    void tri(F2 a, F2 b, F2 c, C color) {
        for (F2 pos : {a, b, c})
            v.push_back({pos, F2(-1), color});
    }
    void box(float x, float y, float a, float b, C c) {
        tri({x, y}, {x + a, y}, {x + a, y + b}, c);
        tri({x, y}, {x + a, y + b}, {x, y + b}, c);
    }
    void line(F2 a, F2 b, float width, C c) {
        if (glm::length(b - a) < .001f)
            return;
        F2 p = glm::normalize(F2(a.y - b.y, b.x - a.x)) * width * .5f;
        tri(a - p, b - p, b + p, c);
        tri(a + p, a - p, b + p, c);
    }
    void circle(F2 p, float r, C c, float thickness = 0, int n = 48) {
        F2 last(r, 0);
        for (int i = 1; i <= n; i++) {
            float a = i * 2 * pi / n;
            F2 t(cosf(a) * r, sinf(a) * r);
            if (thickness)
                line(p + last, p + t, thickness, c);
            else
                tri(p, p + last, p + t, c);
            last = t;
        }
    }
    float label(std::string text, float x, float y, float size, C color = white, int font = 0,
                float tracking = 0, float align = 0) {
        glTranslate(text);
        int pixels = size > 46 ? 154 : size > 26 ? 64 : size > 16 ? 36 : 24;
        float f = size / pixels;
        std::vector<Glyph> g;
        float width = 0;
        for (size_t i = 0; i < text.size();) {
            int c = (unsigned char)text[i++];
            int k = c < 128 ? 0 : c < 224 ? 1 : c < 240 ? 2 : 3;
            if (k)
                c &= (1 << (6 - k)) - 1;
            while (k-- && i < text.size())
                c = c * 64 + (text[i++] & 63);
            auto l = glyph(c, font, pixels);
            g.push_back(l);
            width += l.advance * f + tracking;
        }
        x -= (width - tracking) * align;
        for (auto &q : g) {
            F2 a = F2(x, y) + q.off * f, b = a + q.size * f;
            Dot d[] = {{a, q.a, color},
                       {{b.x, a.y}, {q.b.x, q.a.y}, color},
                       {b, q.b, color},
                       {{a.x, b.y}, {q.a.x, q.b.y}, color}};
            if (q.size.x > 0)
                for (int j : {0, 1, 2, 0, 2, 3})
                    v.push_back(d[j]);
            x += q.advance * f + tracking;
        }
        return width;
    }
    void symbol(float x, float y, float span, C c) {
        auto p = [&](float a, float b) { return F2(x + span * a, y + span * b); };
        for (float i : {-1.f, 1.f}) {
            tri(p(0, .15), p(.5 * i, -.26), p(.086 * i, .017), c);
            tri(p(.017, .19), p(.32 * i, -.035), p(.081 * i, .212), c);
        }
        tri(p(0, .35), p(-.05, .15), p(.055, .15), gold);
    }
    void key(std::string k, std::string action, float x, float y) {
        glTranslate(k);
        float d = k.size() * 7 + 16;
        box(x, y - 16, d, 22, fade(white, .13));
        label(k, x + d / 2, y, 11.3, white, 2, 0, .5);
        label(action, x + d + 9, y, 13, dim, 0, .18);
    }
};
} // namespace ik
