#pragma once
#include "resources.hpp"
#include <SDL3/SDL.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <turbojpeg.h>
#include <png.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace ik::menu {
// Compose the menu on the CPU. SDL presents the finished pixels through
// its own 2D renderer, independent of the selected 3D game engine.
using Color = uint32_t;
constexpr Color ink = 0x09131f, text = 0xf5f8fc, muted = 0xb3c3d5, quiet = 0x8798ab, mint = 0x77f1d8,
                amber = 0xffb661;
struct Rect {
    float x, y, w, h;
    bool contains(float u, float v) const { return u >= x && u < x + w && v >= y && v < y + h; }
};
inline Color blend(Color to, Color from, unsigned a) {
    constexpr unsigned mask = 0xff00ff;
    return (((to & mask) * a + (from & mask) * (256 - a)) >> 8 & mask) |
           (((to & 0xff00) * a + (from & 0xff00) * (256 - a)) >> 8 & 0xff00);
}
struct Photo {
    int w = 0, h = 0;
    std::vector<uint8_t> rgb;
    void read(const char *file) {
        std::ifstream in(resource(file), std::ios::binary);
        if (!in)
            return;
        const std::vector<unsigned char> data(std::istreambuf_iterator<char>(in), {});
        auto decoder = tjInitDecompress();
        if (!decoder)
            return;
        int sub = 0, space = 0;
        if (!data.empty() && !tjDecompressHeader3(decoder, data.data(), data.size(), &w, &h, &sub, &space) &&
            w > 0 && w <= 4096 && h > 0 && h <= 4096) {
            rgb.resize(w * h * 3);
            if (tjDecompress2(decoder, data.data(), data.size(), rgb.data(), w, 0, h, TJPF_RGB,
                              TJFLAG_FASTDCT))
                rgb.clear();
        }
        tjDestroy(decoder);
    }
    void readShot(const std::string &filename) {
        *this = {};
        png_image p{};
        p.version = PNG_IMAGE_VERSION;
        if (!png_image_begin_read_from_file(&p, filename.c_str()))
            return;
        // Never allocate from untrusted header dimensions without a bound.
        if (p.width && p.height && p.width <= 8192 && p.height <= 8192 &&
            uint64_t(p.width) * p.height <= 33554432) {
            p.format = PNG_FORMAT_RGB;
            rgb.resize(PNG_IMAGE_SIZE(p));
            if (png_image_finish_read(&p, nullptr, rgb.data(), 0, nullptr)) {
                w = int(p.width);
                h = int(p.height);
            } else
                rgb.clear();
        }
        png_image_free(&p);
    }
    Color at(float x, float y) const {
        if (rgb.empty())
            return 0x25445d;
        const auto i = (std::clamp(int(y), 0, h - 1) * w + std::clamp(int(x), 0, w - 1)) * 3;
        return (rgb[i] << 16) | (rgb[i + 1] << 8) | rgb[i + 2];
    }
};

enum Face { Regular, Bold, Mono, Light };
struct Artwork {
    FT_Library ft = nullptr;
    FT_Face faces[4]{};
    Photo photo[6];
    // Kept only in the launcher. Each flight builds a fresh window on return.
    Photo references, personal;
    std::string personalPath;
    bool attemptedReferences = false;
    const Photo &referenceSheet() {
        if (!attemptedReferences) {
            references.read("docs/v115/carnet.jpg");
            attemptedReferences = true;
        }
        return references;
    }
    const Photo &shot(const std::string &path) {
        if (path != personalPath) {
            personal.readShot(path);
            personalPath = path;
        }
        return personal;
    }
    // Load on first use, including the thumbnail. A missing chart must
    // not prevent using the named list in a partial installation.
    std::array<Photo, 2> charts;
    std::array<bool, 2> attempted{};
    const Photo &chart(int map) {
        if (!attempted.at(map)) {
            charts.at(map).read(map ? "assets/perth/launch.jpg" : "assets/paris/launch.jpg");
            // Lift road and water contrast once, before downsampling into either map size.
            auto &rgb = charts[map].rgb;
            constexpr int background[]{24, 42, 59};
            for (size_t i = 0; i < rgb.size(); ++i) {
                const int v = rgb[i];
                rgb[i] = uint8_t(std::clamp(v + (v - background[i % 3]) / 2, 0, 255));
            }
            attempted.at(map) = true;
        }
        return charts.at(map);
    }
    explicit Artwork(int onlyPhoto = -1) {
        if (FT_Init_FreeType(&ft))
            throw std::runtime_error("FreeType");
        const char *names[]{"OpenSans-Regular.ttf", "OpenSans-Bold.ttf", "FiraCode-Regular.ttf",
                            "OpenSans-Light.ttf"};
        for (unsigned i = 0; i < 4; i++) {
            auto path = resource("fonts") / names[i];
            if (FT_New_Face(ft, path.c_str(), 0, faces + i))
                throw std::runtime_error(path.string());
        }
        constexpr const char *photoFiles[] = {"docs/media/paris-eiffel.jpg", "docs/media/perth-blue-hour.jpg",
                                              "docs/media/val-d-or.jpg", "docs/media/premier-iena.jpg",
                                              "docs/media/premier-tunnel.jpg", "docs/media/premier-sprint.jpg"};
        for (int i = 0; i < int(std::size(photoFiles)); ++i)
            if (onlyPhoto == -1 || onlyPhoto == i)
                photo[i].read(photoFiles[i]);
    }
    ~Artwork() {
        for (auto face : faces)
            if (face)
                FT_Done_Face(face);
        FT_Done_FreeType(ft);
    }
    Artwork(const Artwork &) = delete;
};
struct Canvas {
    Artwork &art;
    int width, height;
    float scale, w, h, margin, top;
    std::vector<Color> pixels;
    Canvas(Artwork &a, int W, int H)
        : art(a), width(W), height(H), scale(std::min(W / 1220.f, H / 800.f)), w(W / scale), h(H / scale),
          margin(std::max(54.f, (w - 1280) / 2 + 64)), top((h - 800) * .5f), pixels(W * H, ink) {}
    int px(float x) const { return int(std::round(x * scale)); }
    void point(int x, int y, Color c, float opacity = 1) {
        if (unsigned(x) >= unsigned(width) || unsigned(y) >= unsigned(height) || opacity <= 0)
            return;
        Color &p = pixels[y * width + x];
        p = opacity >= 1 ? c : blend(c, p, unsigned(opacity * 256));
    }
    void box(Rect r, Color c, float alpha = 1, float radius = 0) {
        const float x0 = r.x * scale, y0 = r.y * scale, x1 = (r.x + r.w) * scale, y1 = (r.y + r.h) * scale;
        float rad = radius * scale;
        for (int y = std::max(0, px(r.y)); y < std::min(height, px(r.y + r.h)); y++)
            for (int x = std::max(0, px(r.x)); x < std::min(width, px(r.x + r.w)); x++) {
                const float dx = std::max(0.f, rad - std::min(x + .5f - x0, x1 - x - .5f));
                const float dy = std::max(0.f, rad - std::min(y + .5f - y0, y1 - y - .5f));
                float aa =
                    dx > 0 && dy > 0 ? std::clamp(rad + .5f - std::sqrt(dx * dx + dy * dy), 0.f, 1.f) : 1;
                point(x, y, c, alpha * aa);
            }
    }
    void rule(float x, float y, float length, float alpha = .14f) {
        box({x, y, length, std::max(1.f, 1.f / scale)}, text, alpha);
    }
    void line(float ax, float ay, float bx, float by, float weight, Color c) {
        ax *= scale;
        ay *= scale;
        bx *= scale;
        by *= scale;
        float dx = bx - ax, dy = by - ay, d2 = std::max(.01f, dx * dx + dy * dy),
              r = weight * scale * .5f + .5f;
        for (int y = int(std::min(ay, by) - r); y <= std::max(ay, by) + r; ++y)
            for (int x = int(std::min(ax, bx) - r); x <= std::max(ax, bx) + r; ++x) {
                float t = std::clamp(((x - ax) * dx + (y - ay) * dy) / d2, 0.f, 1.f);
                float u = x - ax - dx * t, v = y - ay - dy * t;
                point(x, y, c, r - std::sqrt(u * u + v * v));
            }
    }
    void chevron(float x, float y, int dir, Color c) {
        line(x - 2 * dir, y - 5, x + 3 * dir, y, 1.8f, c);
        line(x + 3 * dir, y, x - 2 * dir, y + 5, 1.8f, c);
    }
    void emblem(float x, float y) {
        for (int sign : {-1, 1}) {
            line(x, y + 6, x + sign * 21, y - 10, 2.1, text);
            line(x + sign * 4, y + 2, x + sign * 12, y - 2, 2.5, text);
            line(x + sign * 6, y + 7, x + sign * 15, y + 1, 1.9, mint);
        }
        box({x - 2.6f, y - 7, 5.2f, 5.2f}, amber, 1, 2.6f);
        line(x, y + 10, x, y + 14, 2.6, amber);
    }
    // Text positions are on the baseline. Fit long place names within the
    // value column, never truncate a multibyte character.
    float label(std::string_view s, float x, float y, float size, Color c = text, Face face = Regular,
                float align = 0, float spacing = 0, float limit = 0) {
        FT_Face font = art.faces[face];
        const char *start = s.data();
        if (!start || s.empty())
            return 0;
        auto pass = [&](bool draw, float from) {
            const char *p = start;
            size_t bytes = s.size();
            float advance = 0;
            while (bytes) {
                Uint32 cp = SDL_StepUTF8(&p, &bytes);
                if (!cp)
                    break;
                if (FT_Load_Char(font, cp, draw ? FT_LOAD_RENDER : FT_LOAD_DEFAULT))
                    continue;
                auto g = font->glyph;
                if (draw) {
                    auto &b = g->bitmap;
                    int a = px(from + advance) + g->bitmap_left, base = px(y) - g->bitmap_top;
                    for (unsigned j = 0; j < b.rows; j++)
                        for (unsigned i = 0; i < b.width; i++)
                            point(a + i, base + j, c, float(b.buffer[j * b.pitch + i]) / 255);
                }
                advance += g->advance.x / (64.f * scale) + spacing;
            }
            return advance - spacing;
        };
        FT_Set_Pixel_Sizes(font, 0, std::max(1, px(size)));
        float length = pass(false, 0);
        if (limit > 0 && length > limit) {
            FT_Set_Pixel_Sizes(font, 0, std::max(1, int(size * scale * limit / length)));
            length = pass(false, 0);
        }
        pass(true, x - align * length);
        return length;
    }
    void image(int id, Rect rect, bool background, bool shade = true) {
        const auto &pic = art.photo[id];
        const auto zoom = std::max(rect.w / std::max(1, pic.w), rect.h / std::max(1, pic.h));
        const float x0 = rect.x + (rect.w - pic.w * zoom) * .5f, y0 = rect.y + (rect.h - pic.h * zoom) * .5f;
        auto smooth = [](float x) {
            x = std::clamp(x, 0.f, 1.f);
            return x * x * (3 - 2 * x);
        };
        for (int y = std::max(0, px(rect.y)); y < std::min(height, px(rect.y + rect.h)); y++) {
            float v = y / scale;
            // The navigation bar is vertically centred with the rest of the
            // menu, even when the compositor tiles us beside a terminal.
            float fade = background ? (1 - .8f * smooth((210 - (v - top)) / 145)) *
                                          (1 - .98f * smooth((v - top - 385) / 375))
                                    : shade ? 1 - .84f * smooth((v - rect.y) / rect.h) : 1.f;
            for (int x = std::max(0, px(rect.x)); x < std::min(width, px(rect.x + rect.w)); x++) {
                float u = x / scale;
                Color src = pic.at((u - x0) / zoom, (v - y0) / zoom);
                float a = background ? smooth((u - rect.x) / std::min(450.f, rect.w * .56f)) * fade : fade;
                pixels[y * width + x] = blend(src, ink, unsigned(256 * a));
            }
        }
    }
    void makeOpaque() {
        for (auto &pixel : pixels)
            pixel |= 0xff000000;
    }
    void save(const std::filesystem::path &path) {
        png_image p{};
        p.version = PNG_IMAGE_VERSION;
        p.width = width;
        p.height = height;
        p.format = PNG_FORMAT_BGRA;
        makeOpaque();
        if (!png_image_write_to_file(&p, path.c_str(), 0, pixels.data(), 0, nullptr))
            throw std::runtime_error(p.message);
    }
};
} // namespace ik::menu
