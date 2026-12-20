#pragma once
#include "city_routes.hpp"
#include "gpu/device.hpp"
#include "i18n.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <string_view>

namespace ik::gpu {
// A single static glyph atlas and a single blended draw, including the panels.
// All layout is in logical pixels, anchored to the edges of the camera viewport.
struct HudLayout {
    // Like the display language, this is fixed for the lifetime of the game.
    static inline bool fromLauncher = false;
    using Color = glm::vec4;
    struct Point {
        F2 position, uv;
        Color tint;
    };
    struct Glyph {
        F2 origin, extent, uv;
        float advance;
    };
    static constexpr Color ink{.018f, .063f, .095f, .82f}, white{1, .991f, .95f, 1},
        pale{.74f, .813f, .86f, 1}, mint{.41f, .951f, .848f, 1}, orange{1, .68f, .32f, 1};
    static constexpr int side = 1024;
    static constexpr F2 solid{1.5f / side};
    static constexpr int sizes[]{22, 26, 44};
    Glyph glyphs[3][256]{};
    std::vector<Point> vertices;
    glm::vec4 extent{};

    // The two shipped typefaces cover the launch-site names, including the
    // typographic apostrophe in Orsay. Each size is baked only on startup.
    std::vector<Uint8> rasterize() {
        FT_Library library{};
        if (FT_Init_FreeType(&library))
            throw std::runtime_error(
                tr("HUD SDL GPU • FreeType indisponible", "SDL GPU HUD • FreeType unavailable"));
        std::unique_ptr<FT_LibraryRec_, decltype(&FT_Done_FreeType)> guard(library, FT_Done_FreeType);
        std::vector<Uint8> image(side * side);
        for (int j = 0; j < 3; ++j)
            std::fill_n(image.data() + j * side, 3, 255);
        int x = 5, y = 2, row = 0;
        for (int font = 0; font < 3; ++font) {
            auto path = resource(font ? "fonts/OpenSans-Bold.ttf" : "fonts/FiraCode-Regular.ttf");
            FT_Face face{};
            if (FT_New_Face(library, path.string().c_str(), 0, &face))
                throw std::runtime_error(
                    tr("HUD SDL GPU • Police introuvable ", "SDL GPU HUD • Missing font ") + path.string());
            std::unique_ptr<FT_FaceRec_, decltype(&FT_Done_Face)> release(face, FT_Done_Face);
            if (FT_Set_Pixel_Sizes(face, 0, sizes[font]))
                throw std::runtime_error(
                    tr("HUD SDL GPU • Corps de police invalide", "SDL GPU HUD • Invalid font size"));
            for (int code = 32; code < 256; ++code) {
                if (code > 128 && code < 160)
                    continue;
                if (FT_Load_Char(face, code == 127 ? 0x2019 : code == 128 ? 0x152 : code, FT_LOAD_RENDER))
                    throw std::runtime_error(
                        tr("HUD SDL GPU • Glyphe illisible", "SDL GPU HUD • Unreadable glyph"));
                const auto &g = *face->glyph;
                const auto &b = g.bitmap;
                if (x + int(b.width) + 2 > side) {
                    x = 2;
                    y += row + 3;
                    row = 0;
                }
                if (y + int(b.rows) + 2 > side)
                    throw std::runtime_error(
                        tr("HUD SDL GPU • Atlas de texte saturé", "SDL GPU HUD • Font atlas full"));
                for (int j = 0; j < int(b.rows); ++j)
                    std::copy_n(b.buffer + j * b.pitch, b.width, image.data() + x + (y + j) * side);
                glyphs[font][code] = {{g.bitmap_left, -g.bitmap_top},
                                      {b.width, b.rows},
                                      F2(x, y) / float(side),
                                      g.advance.x / 64.f};
                x += int(b.width) + 3;
                row = max(row, int(b.rows));
            }
        }
        return image;
    }
    void quad(F2 a, F2 b, Color tint, F2 uv = solid, F2 end = solid) {
        const Point corners[] = {{a, uv, tint},
                                 {{b.x, a.y}, {end.x, uv.y}, tint},
                                 {b, end, tint},
                                 {{a.x, b.y}, {uv.x, end.y}, tint}};
        for (int i : {0, 1, 2, 0, 2, 3})
            vertices.push_back(corners[i]);
    }
    void box(float x, float y, float w, float h, Color tint = ink) { quad({x, y}, {x + w, y + h}, tint); }
    void label(std::string_view text, float x, float y, float size, Color tint = white, int font = 0,
               float align = 0) {
        const float scale = size / sizes[font];
        auto next = [&](std::string_view &s) -> const Glyph & {
            const char *p = s.data();
            size_t n = s.size();
            Uint32 ch = SDL_StepUTF8(&p, &n);
            s = {p, ch ? n : 0};
            return glyphs[font][ch == 0x2019 ? 127 : ch == 0x152 ? 128 : ch <= 255 ? ch : '?'];
        };
        if (align) {
            auto copy = text;
            while (!copy.empty())
                x -= align * next(copy).advance * scale;
        }
        while (!text.empty()) {
            auto &g = next(text);
            if (g.extent.x > 0) {
                F2 a = F2(x, y) + scale * g.origin;
                quad(a, a + scale * g.extent, tint, g.uv, g.uv + g.extent / float(side));
            }
            x += g.advance * scale;
        }
    }
    void help(bool pad, bool xbox, bool dynamic, const char *music) {
        float height = 500.f + (dynamic ? 28.f : 0.f) + (fromLauncher ? 38.f : 0.f);
        float mid = extent.x * .5f, left = mid - 252, y = (extent.y - height) * .5f;
        box(0, 0, extent.x, extent.y, {.01, .036, .06, .52});
        box(left, y, 504, height, {.018, .063, .095, .97});
        box(left, y, 504, 3, mint);
        label(tr("Vol en pause", "Paused"), left + 24, y + 44, 24, white, 2);
        label(fromLauncher ? tr("Échap / P    Reprendre", "Esc / P    Resume")
              : xbox       ? tr("P  /  MENU    Reprendre", "P  /  MENU    Resume")
                           : tr("P  /  OPTIONS    Reprendre", "P  /  OPTIONS    Resume"),
              left + 480, y + 42, 13, mint, 0, 1);
        y += 62;
        if (fromLauncher) {
            box(left + 24, y, 456, 54, {.04f, .18f, .20f, 1});
            box(left + 24, y, 3, 54, mint);
            label(tr("Retour aux paramètres", "Back to settings"), left + 38, y + 22, 16, white, 1);
            label(tr("Met fin au vol en cours", "Ends this flight"), left + 38, y + 41, 13, pale);
            label(pauseSettingsKeys(pad, xbox), left + 466, y + 32, 15, mint, 1, 1);
            y += 66;
        }
        box(left + 24, y, 456, 1, {.26, .34, .37, 1});
        auto row = [&](const char *action, const char *keys) {
            y += 28;
            label(action, left + 24, y, 14, white, 1);
            label(keys, left + 480, y, 13, pale, 0, 1);
        };
        row(tr("Monter et descendre", "Climb / descend"),
            tr("Espace / Ctrl   ou   Stick G", "Space / Ctrl   or   Left stick"));
        row(tr("Mode de vol", "Flight mode"), tr("F   ou   Droite", "F   or   D-pad right"));
        row(tr("Sport / GPS en vol", "Sport / GPS in flight"),
            xbox ? tr("B   ou   LB + Haut", "B   or   LB + Up")
                 : tr("B   ou   L1 + Haut", "B   or   L1 + Up"));
        row(tr("Poursuite / FPV / Cinéma", "Chase / FPV / Cinema"),
            xbox ? tr("C   ou   Y", "C   or   Y") : tr("C   ou   Triangle", "C   or   Triangle"));
        row(tr("Vue verticale / Retour", "Top-down / Return"),
            xbox ? tr("V   ou   LB + Y", "V   or   LB + Y")
                 : tr("V   ou   L1 + Triangle", "V   or   L1 + Triangle"));
        row(tr("Site avant décollage", "Launch site"),
            xbox ? tr("N   ou   LB + Droite", "N   or   LB + Right")
                 : tr("N   ou   L1 + Droite", "N   or   L1 + Right"));
        char musical[96];
        std::snprintf(musical, sizeof musical, tr("Musique  /  %s", "Music  /  %s"),
                      music ? music : tr("Adaptative", "Adaptive"));
        row(musical, xbox ? tr("Maj + M   ou   LB + RS", "Shift + M   or   LB + RS")
                          : tr("Maj + M   ou   L1 + R3", "Shift + M   or   L1 + R3"));
        row(tr("Piste suivante", "Next track"),
            xbox ? tr("Maj + N   ou   LB + LS", "Shift + N   or   LB + LS")
                 : tr("Maj + N   ou   L1 + L3", "Shift + N   or   L1 + L3"));
        row(tr("Météo", "Weather"), xbox ? tr("F5   ou   LB + Bas", "F5   or   LB + Down")
                                         : tr("F5   ou   L1 + Bas", "F5   or   L1 + Down"));
        if (dynamic)
            row(tr("Décor de Noël", "Christmas lights"), tr("F6   Afficher / masquer", "F6   Show / hide"));
        row(tr("Lumière", "Lighting"), xbox ? tr("L   ou   LB + Gauche", "L   or   LB + Left")
                                            : tr("L   ou   L1 + Gauche", "L   or   L1 + Left"));
        row(tr("Démo / pilotage", "Demo / manual flight"),
            xbox ? tr("Entrée   ou   A", "Enter   or   A") : tr("Entrée   ou   Croix", "Enter   or   Cross"));
        if (fromLauncher)
            row(tr("Repartir", "Restart"), "R");
        else {
            row(tr("Repartir", "Restart"),
                xbox ? tr("R   ou   X", "R   or   X") : tr("R   ou   Carré", "R   or   Square"));
            row(tr("Quitter le vol", "Leave flight"),
                xbox ? tr("Échap   ou   B", "Esc   or   B") : tr("Échap   ou   Rond", "Esc   or   Circle"));
        }
        box(left + 24, y + 19, 456, 1, {.26, .34, .37, 1});
        label(tr("H  HUD     F9  FPS     T  TAA     M  Son     F11  Plein écran",
                 "H  HUD     F9  FPS     T  TAA     M  Sound     F11  Fullscreen"),
              mid, y + 49, 12, mint, 0, .5f);
    }

    static constexpr float tipWidth(bool pad) { return pad ? 544.f : 452.f; }
    static const char *flightTip(const Flight &f, bool demo, bool pad, bool xbox) {
        if (f.crashed || f.done) {
            if (!pad)
                return tr("R   Repartir    /    P   Commandes", "R   Restart    /    P   Controls");
            return xbox ? tr("X   Repartir    /    Menu   Commandes", "X   Restart    /    Menu   Controls")
                        : tr("Carré   Repartir    /    Options   Commandes",
                             "Square   Restart    /    Options   Controls");
        }
        if (demo) {
            if (!pad)
                return tr("Entrée   Revenir au pilotage     C   Caméra",
                          "Enter   Take control     C   Camera");
            return xbox ? tr("A   Revenir au pilotage     Y   Caméra", "A   Take control     Y   Camera")
                        : tr("Croix   Revenir au pilotage     Triangle   Caméra",
                             "Cross   Take control     Triangle   Camera");
        }
        if (f.grounded && f.started) {
            if (!pad)
                return tr("Espace   Redécoller     P   Commandes", "Space   Take off again     P   Controls");
            return xbox ? tr("Stick G   Redécoller     Menu   Aide",
                             "Left stick   Take off again     Menu   Help")
                        : tr("Stick G   Redécoller     Options   Aide",
                             "Left stick   Take off again     Options   Help");
        }
        if (f.grounded) {
            if (!pad)
                return tr("Espace   Décoller     N   Site     P   Commandes",
                          "Space   Take off     N   Site     P   Controls");
            return xbox ? tr("Stick G   Décoller     LB + Droite   Site     Menu   Aide",
                             "Left stick   Take off     LB + Right   Site     Menu   Help")
                        : tr("Stick G   Décoller     L1 + Droite   Site     Options   Aide",
                             "Left stick   Take off     L1 + Right   Site     Options   Help");
        }
        if (!pad)
            return tr("B  Sport / GPS    F  Mode    C  Caméra    P  Aide",
                      "B  Sport / GPS    F  Mode    C  Camera    P  Help");
        return xbox ? tr("LB + Haut  Sport    Droite  Mode    Y  Caméra    Menu  Aide",
                         "LB + Up  Sport    Right  Mode    Y  Camera    Menu  Help")
                    : tr("L1 + Haut  Sport   Droite  Mode   Triangle  Vue   Options  Aide",
                         "L1 + Up  Sport   Right  Mode   Triangle  View   Options  Help");
    }
    void layout(const Flight &f, int width, int height, int lighting, int weather, bool demo, bool paused,
                bool fpsVisible, float fps, bool rivoli, bool pad, bool xbox, bool taa = false,
                int level = -1, float cost = 0, int viewId = 1, const char *music = nullptr) {
        vertices.clear();
        float scale = min(width / 982.f, height / 660.f);
        if (scale <= 0)
            return;
        float w = width / scale, h = height / scale, x = w * .5f, y = h * .5f;
        extent = {w, h, 0, 0};
        const Color accent = f.mode == SPORT && !demo ? orange : mint;
        constexpr float panelWidth = 208, panelRight = 24 + panelWidth - 13;
        box(24, 24, panelWidth, 52);
        // Same wing and nose mark as the OpenGL flight instruments.
        auto mark = [&](float a, float b, Color c = white) {
            vertices.push_back({{52 + a, 49 + b}, solid, c});
        };
        for (float s : {-1.f, 1.f}) {
            mark(0, 5);
            mark(17 * s, -9);
            mark(3 * s, .6f);
            mark(s, 6);
            mark(11 * s, -1);
            mark(3 * s, 7);
        }
        mark(0, 12, orange);
        mark(-2, 5, orange);
        mark(2, 5, orange);
        const char *camera = viewId == 0   ? tr("POURSUITE", "CHASE")
                             : viewId == 2 ? tr("CINÉMA", "CINEMA")
                             : viewId == 4 ? tr("VERTICALE", "TOP-DOWN")
                                           : "FPV";
        const char *map = !f.perth ? "VAL D’OR" : f.paris ? "PARIS" : "PERTH";
        char value[96];
        std::snprintf(value, sizeof value, "%s / %s", map, camera);
        label(value, 81, 46, 12, white, 1);
        label(demo ? tr("DÉMO", "DEMO") : modes[f.mode], 81, 65, 13, accent);
        label(taa ? "TAA" : "SDL GPU", panelRight, 65, 11, taa ? mint : pale, 0, 1);

        if (!f.perth && f.countFreeGates) {
            const int count = int(gate.size());
            box(24, 82, panelWidth, 31);
            std::snprintf(value, sizeof value, tr("ANNEAUX  %d/%d", "RINGS  %d/%d"), f.passed, count);
            label(value, 36, 102, 12, white);
            if (f.passed < count) {
                if (f.a.p.z < f.target().z)
                    label(tr("SUD > NORD", "SOUTH > NORTH"), panelRight, 102, 11, orange, 0, 1);
                else {
                    std::snprintf(value, sizeof value, "%.0f m", glm::distance(f.a.p, f.target()));
                    label(value, panelRight, 102, 12, orange, 0, 1);
                }
            } else
                label(tr("VALIDÉ", "COMPLETE"), panelRight, 102, 12, mint, 0, 1);
            const float stride = (panelWidth + 2) / count;
            for (int i = 0; i < count; ++i)
                box(24 + i * stride, 110, stride - 2, 3, i < f.passed ? mint : i == f.passed ? orange : pale);
        }
        box(x - 132, 24, 264, 52);
        if (!demo) {
            const auto &site = f.perth ? f.sites()[f.departure] : alpineSites[f.departure];
            std::snprintf(value, sizeof value, "%02u  /  %s", f.departure + 1, siteText(site.name));
            label(value, x, 46, 13, white, 1, .5f);
        } else {
            label(!f.perth  ? tr("LAC ALPIN", "ALPINE LAKE")
                  : f.paris ? (rivoli ? "RIVOLI" : "SEINE")
                            : "ELIZABETH QUAY",
                  x, 46, 13, white, 1, .5f);
        }
        const char *light = lighting == 2   ? tr("Heure bleue", "Blue hour")
                            : lighting == 1 ? tr("Soleil", "Sun")
                                            : tr("Classique", "Classic");
        const char *weatherNames[] = {tr("Dégagé", "Clear"), tr("Pluie", "Rain"), tr("Neige", "Snow"),
                                      tr("Variable", "Changing")};
        std::snprintf(value, sizeof value, "%s   /   %s", light, weatherNames[weather]);
        label(value, x, 65, 12, mint, 0, .5f);

        box(w - 166, 24, 142, 52);
        int seconds = int(f.flying);
        std::snprintf(value, sizeof value, "%02d:%02d", seconds / 60, seconds % 60);
        label(value, w - 95, 57, 23, white, 0, .5f);
        if (fpsVisible) {
            const float panel = level < 0 ? 31 : cost > 0 ? 65 : 48;
            box(w - 166, 82, 142, panel);
            box(w - 166, 82, 3, panel, mint);
            std::snprintf(value, sizeof value, "%.1f FPS", fps);
            label(value, w - 95, 103, 14, mint, 1, .5f);
            if (level >= 0) {
                const char *effects = level == 0   ? tr("Effets allégés", "Light effects")
                                      : level == 1 ? tr("Effets normaux", "Normal effects")
                                                   : tr("Effets denses", "Dense effects");
                label(effects, w - 95, 121, 12, level == 0 ? orange : white, 0, .5f);
                if (cost > 0) {
                    // Estimated frame cost without the limiter, including CPU work.
                    std::snprintf(value, sizeof value, tr("Image ~ %.1f ms", "Frame ~ %.1f ms"), cost);
                    label(value, w - 95, 138, 12, pale, 0, .5f);
                }
            }
        }

        for (int j = 0; j < 2; ++j) {
            float left = j ? w - 166 : 24;
            box(left, h - 105, 142, 81);
            const char *altitude = !f.perth  ? tr("ALT. LAC", "ALT. LAKE")
                                   : f.paris ? "ALT. SEINE"
                                             : "ALT. SWAN";
            label(j ? altitude : tr("VITESSE", "SPEED"), left + 13, h - 85, 11, pale);
            std::snprintf(value, sizeof value, "%.1f", j ? f.a.p.y : glm::length(f.a.v) * 3.6);
            label(value, left + 12, h - 56, 24, white, 2);
            label(j ? "m" : "km/h", left + 128, h - 56, 13, pale, 0, 1);
            std::snprintf(value, sizeof value, j ? "%+.1f m/s" : tr("%05.0f tr/min", "%05.0f rpm"),
                          j ? f.a.v.y : f.a.rpm);
            label(value, left + 13, h - 36, 12, j && f.a.v.y < -1.65 ? orange : mint);
        }
        if (paused)
            return help(pad, xbox, level >= 0, music);
        if (music) {
            box(x - 150, 85, 300, 30);
            std::snprintf(value, sizeof value, tr("Musique  /  %s", "Music  /  %s"), music);
            label(value, x, 105, 13, mint, 1, .5f);
        }
        if (f.crashed || f.done || f.grounded || demo || f.flying < 5.) {
            float width = tipWidth(pad);
            box(x - width * .5f, h - 60, width, 36);
            label(flightTip(f, demo, pad, xbox), x, h - 38, 13, f.crashed ? orange : white, 1, .5f);
        }
        if (f.crashed || f.done) {
            const bool explain = f.crashed && !f.inWater() && !f.cause.empty();
            box(x - 150, y - 22, 300, explain ? 66 : 44);
            label(f.inWater() ? "IMMERSION"
                  : f.crashed ? "COLLISION"
                              : tr("FIN DU VOL", "FLIGHT COMPLETE"),
                  x, y + 6, 17, orange, 1, .5f);
            if (explain)
                label(causeText(f.cause), x, y + 29, 13, white, 0, .5f);
            return;
        }
        if (viewId == 0 || viewId == 2)
            return;
        for (float halo : {1.f, 0.f}) {
            auto c = halo ? ink : white;
            for (float sign : {-1.f, 1.f})
                box(x + sign * 11 - 6 - halo, y - .7f - halo, 12 + 2 * halo, 1.4f + 2 * halo, c);
            box(x - 1.6f - halo, y - 1.6f - halo, 3.2f + 2 * halo, 3.2f + 2 * halo, c);
        }
    }
};

struct Hud : private HudLayout {
    SDL_GPUDevice *device = nullptr;
    SDL_GPUTexture *atlas = nullptr;
    SDL_GPUSampler *sampler = nullptr;
    SDL_GPUGraphicsPipeline *pipeline = nullptr;
    SDL_GPUBuffer *buffer = nullptr;
    SDL_GPUTransferBuffer *staging = nullptr;
    static constexpr Uint32 capacity = 4096 * sizeof(Point);

    Hud() = default;
    Hud(const Hud &) = delete;
    Hud &operator=(const Hud &) = delete;
    ~Hud() {
        if (staging)
            SDL_ReleaseGPUTransferBuffer(device, staging);
        if (buffer)
            SDL_ReleaseGPUBuffer(device, buffer);
        if (pipeline)
            SDL_ReleaseGPUGraphicsPipeline(device, pipeline);
        if (sampler)
            SDL_ReleaseGPUSampler(device, sampler);
        if (atlas)
            SDL_ReleaseGPUTexture(device, atlas);
    }

    void init(SDL_GPUDevice *dev, SDL_GPUTextureFormat color, SDL_GPUTextureFormat depth,
              SDL_GPUSampleCount samples, SDL_GPUCopyPass *copy) {
        device = dev;
        auto pixels = rasterize();
        SDL_GPUTextureCreateInfo tex{};
        tex.type = SDL_GPU_TEXTURETYPE_2D;
        tex.format = SDL_GPU_TEXTUREFORMAT_R8_UNORM;
        tex.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
        tex.width = tex.height = side;
        tex.layer_count_or_depth = tex.num_levels = 1;
        atlas = requireGPU(SDL_CreateGPUTexture(dev, &tex), tr("Atlas du HUD", "HUD atlas"));
        Transfer initial(dev, pixels.size(), pixels.data());
        SDL_GPUTextureTransferInfo source{initial.buffer, 0, side, side};
        SDL_GPUTextureRegion target{atlas, 0, 0, 0, 0, 0, side, side, 1};
        SDL_UploadToGPUTexture(copy, &source, &target, false);
        SDL_GPUSamplerCreateInfo sample{};
        sample.min_filter = sample.mag_filter = SDL_GPU_FILTER_LINEAR;
        sample.address_mode_u = sample.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        sampler = requireGPU(SDL_CreateGPUSampler(dev, &sample), tr("Filtre du HUD", "HUD filtering"));

        SDL_GPUBufferCreateInfo gpu{SDL_GPU_BUFFERUSAGE_VERTEX, capacity, 0};
        SDL_GPUTransferBufferCreateInfo cpu{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, capacity, 0};
        buffer = requireGPU(SDL_CreateGPUBuffer(dev, &gpu), tr("Sommets du HUD", "HUD vertices"));
        staging = requireGPU(SDL_CreateGPUTransferBuffer(dev, &cpu), tr("Transfert du HUD", "HUD transfer"));

        SDL_GPUVertexBufferDescription layout{0, sizeof(Point), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
        SDL_GPUVertexAttribute format[]{
            {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(Point, position)},
            {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(Point, uv)},
            {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(Point, tint)},
        };
        SDL_GPUColorTargetDescription out{};
        out.format = color;
        auto &blend = out.blend_state;
        blend.enable_blend = true;
        blend.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        blend.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        blend.dst_color_blendfactor = blend.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        blend.color_blend_op = blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        SDL_GPUGraphicsPipelineCreateInfo spec{};
        spec.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        spec.vertex_input_state = {&layout, 1, format, 3};
        spec.multisample_state.sample_count = samples;
        spec.target_info.color_target_descriptions = &out;
        spec.target_info.num_color_targets = 1;
        spec.target_info.has_depth_stencil_target = depth != SDL_GPU_TEXTUREFORMAT_INVALID;
        spec.target_info.depth_stencil_format = depth;
        auto release = [dev](SDL_GPUShader *s) { SDL_ReleaseGPUShader(dev, s); };
        using Owned = std::unique_ptr<SDL_GPUShader, decltype(release)>;
        Owned vs(shader(dev, "hud.vert"), release), fs(shader(dev, "hud.frag", 1, 0), release);
        spec.vertex_shader = vs.get();
        spec.fragment_shader = fs.get();
        pipeline = requireGPU(SDL_CreateGPUGraphicsPipeline(dev, &spec),
                              tr("Composition du HUD", "HUD composition"));
    }

    void prepare(SDL_GPUCopyPass *copy, const Flight &f, int width, int height, int lighting, int weather,
                 bool demo, bool paused, bool fpsVisible, float fps, bool rivoli = false, bool pad = false,
                 bool xbox = false, bool taa = false, int level = -1, float cost = 0, int viewId = 1,
                 const char *music = nullptr) {
        layout(f, width, height, lighting, weather, demo, paused, fpsVisible, fps, rivoli, pad, xbox, taa,
               level, cost, viewId, music);
        if (vertices.empty())
            return;
        const size_t bytes = vertices.size() * sizeof(Point);
        if (bytes > capacity)
            throw std::runtime_error(tr("HUD SDL GPU • Trop de sommets", "SDL GPU HUD • Too many vertices"));
        // Cycle both resources to leave any earlier frame in flight untouched.
        auto *ptr =
            requireGPU(SDL_MapGPUTransferBuffer(device, staging, true), tr("Écriture du HUD", "Writing HUD"));
        std::memcpy(ptr, vertices.data(), bytes);
        SDL_UnmapGPUTransferBuffer(device, staging);
        SDL_GPUTransferBufferLocation src{staging, 0};
        SDL_GPUBufferRegion dst{buffer, 0, Uint32(bytes)};
        SDL_UploadToGPUBuffer(copy, &src, &dst, true);
    }
    void draw(SDL_GPUCommandBuffer *cmd, SDL_GPURenderPass *pass) {
        if (vertices.empty())
            return;
        SDL_BindGPUGraphicsPipeline(pass, pipeline);
        SDL_GPUBufferBinding binding{buffer, 0};
        SDL_BindGPUVertexBuffers(pass, 0, &binding, 1);
        SDL_GPUTextureSamplerBinding texture{atlas, sampler};
        SDL_BindGPUFragmentSamplers(pass, 0, &texture, 1);
        SDL_PushGPUVertexUniformData(cmd, 0, &extent, sizeof extent);
        SDL_DrawGPUPrimitives(pass, Uint32(vertices.size()), 1, 0, 0);
    }
};
} // namespace ik::gpu
