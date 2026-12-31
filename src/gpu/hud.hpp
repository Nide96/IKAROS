#pragma once
#include "flight_map.hpp"
#include "gpu/train_hud.hpp"
#include "gpu/failure_replay_hud.hpp"
#include "gpu/reward_hud.hpp"
#include "gpu/blue_hud.hpp"
#include "gpu/mystery_hud.hpp"
#include <turbojpeg.h>
#include <fstream>
#include "city_routes.hpp"
#include "gpu/device.hpp"
#include "gpu/trial_session.hpp"
#include "i18n.hpp"
#include "iena_guide.hpp"
#include "radio.hpp"
#include "trial_guidance.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <string_view>

namespace ik::gpu {
// A single static glyph atlas and a single blended draw, including the panels.
// All layout is in logical pixels, anchored to the edges of the camera viewport.
struct HudLayout {
    // Like the display language, this is fixed for the lifetime of the game.
    static inline bool fromLauncher = false;
    const TrainSession *follow = nullptr;
    const FailureReplay *replay = nullptr;
    const PhotoSession *photo = nullptr;
    const MysterySession *mysteryGame = nullptr;
    nav::FlightMap *navigation = nullptr;
    const char *streetName = nullptr;
    const char *radioNotice = nullptr;
    const char *armStatus = nullptr;
    bool mappedRadio = false, radioOnly = false;
    bool inputInterrupted = false;
    iena::RadioTakeoff takeoff = iena::RadioTakeoff::Locked;
    bool ienaGuide = true;
    M guideVP{0.f};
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
    struct TourTitle {
        const char *place = nullptr;
        int number = 0, count = 0;
        bool paused = false;
        explicit operator bool() const { return place || paused; }
    } tour;

    // Place 50 monochrome postcards in the unused bottom of the glyph texture.
    // The photograph is only decoded on startup. A missing sheet or a taller
    // font leaves the pause screen fully usable with just the written clue.
    static constexpr int cardsTop = 420, cardWidth = 120, cardHeight = 75;
    bool hasPostcards = false;
    static constexpr int cardX(int id) { return (id % 8) * (cardWidth + 1); }
    static constexpr int cardY(int id) { return cardsTop + (id / 8) * (cardHeight + 1); }
    bool loadPostcards(std::vector<Uint8> &image) {
        static_assert(cardY(MysterySession::count - 1) + cardHeight <= side);
        std::ifstream in(resource("docs/v115/carnet.jpg"), std::ios::binary);
        if (!in)
            return false;
        const std::vector<unsigned char> data(std::istreambuf_iterator<char>(in), {});
        constexpr int width = 5 * 240, height = 10 * 150;
        std::vector<Uint8> sheet(width * height);
        auto decoder = tjInitDecompress();
        if (!decoder)
            return false;
        int w = 0, h = 0, sub = 0, space = 0;
        const bool ok = !data.empty() &&
                        !tjDecompressHeader3(decoder, data.data(), data.size(), &w, &h, &sub, &space) &&
                        w == width * 2 && h == height * 2 &&
                        !tjDecompress2(decoder, data.data(), data.size(), sheet.data(), width, 0, height,
                                       TJPF_GRAY, TJFLAG_FASTDCT);
        tjDestroy(decoder);
        if (!ok)
            return false;
        // Downsample each tile independently, leaving the glyph atlas at 1024².
        for (int i = 0; i < MysterySession::count; ++i) {
            const int origin = (i / 5 * 150) * width + (i % 5) * 240;
            for (int y = 0; y < cardHeight; ++y) {
                auto *row = image.data() + (cardY(i) + y) * side + cardX(i);
                const auto *pixels = sheet.data() + origin + y * 2 * width;
                for (int x = 0; x < cardWidth; ++x) {
                    const auto *sample = pixels + x * 2;
                    row[x] = Uint8((sample[0] + sample[1] + sample[width] + sample[width+1] + 2) / 4);
                }
            }
        }
        return true;
    }
    void postcard(int id, float x, float y) {
        const F2 origin(x, y), tile(cardX(id), cardY(id));
        box(x - 4, y - 4, 328, 208, white);
        box(x, y, 320, 200, {0, 0, 0, 1});
        quad(origin, origin + F2(320, 200), white, (tile + F2(.5f)) / float(side),
             (tile + F2(cardWidth - .5f, cardHeight - .5f)) / float(side));
    }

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
                if (code > 129 && code < 160)
                    continue;
                if (FT_Load_Char(face,
                                 code == 127   ? 0x2019
                                 : code == 128 ? 0x152
                                 : code == 129 ? 0x153
                                               : code,
                                 FT_LOAD_RENDER))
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
        hasPostcards = y + row + 2 < cardsTop && loadPostcards(image);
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
    void line(F2 a, F2 b, float width, Color tint) {
        if (glm::distance(a, b) < .001f)
            return;
        auto side = glm::normalize(F2(a.y - b.y, b.x - a.x)) * (.5f * width);
        for (auto v : {a - side, b - side, b + side, a - side, b + side, a + side})
            vertices.push_back({v, solid, tint});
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
            return glyphs[font][ch == 0x2019  ? 127
                                : ch == 0x152 ? 128
                                : ch == 0x153 ? 129
                                : ch <= 255   ? ch
                                              : '?'];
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
    void radioState(const Radio &radio, bool demo, bool paused, bool interrupted) {
        inputInterrupted = paused && interrupted;
        mappedRadio = radio.mapped();
        radioNotice = radio.notice();
        armStatus = nullptr;
        takeoff = iena::RadioTakeoff::Locked;
        if (!demo && radio.armRequired())
            armStatus = radio.armLocked() ? tr("Drone désarmé", "Drone disarmed")
                        : paused || radioNotice
                            ? tr("Drone armé", "Drone armed")
                            : tr("Drone armé     Gaz   Décoller", "Drone armed     Throttle   Take off");
        else if (!demo && radio.missing() && paused)
            armStatus = radioNotice;
        else if (inputInterrupted)
            armStatus = radioNotice ? radioNotice
                        : radio.active()
                            ? tr("Manette reconnectée", "Controller reconnected")
                            : tr("Manette déconnectée · Clavier actif", "Controller lost · Keyboard active");
        // Never replace a neutral-stick, throttle or arming warning with a
        // takeoff instruction. An armed transmitter still names its state.
        if (mappedRadio && !radioNotice && !radio.armLocked())
            takeoff = radio.armRequired() ? iena::RadioTakeoff::Armed : iena::RadioTakeoff::Ready;
    }
    void help(bool pad, bool xbox, bool dynamic, const char *music, bool atIena = false) {
        float height = 500.f + (dynamic ? 28.f : 0.f) + (fromLauncher ? 38.f : 0.f);
        if (armStatus)
            height += 28;
        if (atIena)
            height += 28;
        float mid = extent.x * .5f, left = mid - 252, y = (extent.y - height) * .5f;
        box(0, 0, extent.x, extent.y, {.01, .036, .06, .52});
        box(left, y, 504, height, {.018, .063, .095, .97});
        box(left, y, 504, 3, mint);
        label(tr("Vol en pause", "Paused"), left + 24, y + 44, 24, white, 2);
        label(fromLauncher ? tr("Échap / P    Reprendre", "Esc / P    Resume")
              : !pad       ? tr("P    Reprendre", "P    Resume")
              : xbox       ? tr("P  /  MENU    Reprendre", "P  /  MENU    Resume")
                           : tr("P  /  OPTIONS    Reprendre", "P  /  OPTIONS    Resume"),
              left + 480, y + 42, 13, mint, 0, 1);
        y += 62;
        if (armStatus) {
            label(armStatus, left + 24, y + 9, 14, pale, 1);
            y += 28;
        }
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
            mappedRadio ? tr("Espace / Ctrl   ou   Gaz", "Space / Ctrl   or   Throttle")
                        : tr("Espace / Ctrl   ou   Stick G", "Space / Ctrl   or   Left stick"));
        if (atIena)
            row(tr("Guide GPS à Iéna", "Iéna GPS guide"),
                !pad || mappedRadio ? "G"
                : xbox              ? tr("G   ou   LB + B", "G   or   LB + B")
                                    : tr("G   ou   L1 + Rond", "G   or   L1 + Circle"));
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
        row(inputInterrupted ? tr("Reprendre le vol", "Resume flight")
                             : tr("Démo / pilotage", "Demo / manual flight"),
            !pad   ? tr("Entrée", "Enter")
            : xbox ? tr("Entrée   ou   A", "Enter   or   A")
                   : tr("Entrée   ou   Croix", "Enter   or   Cross"));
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
            return xbox ? tr("X / R   Repartir    /    Menu / P   Commandes", "X / R   Restart    /    Menu / P   Controls")
                        : tr("Carré / R   Repartir    /    Options / P   Commandes",
                             "Square / R   Restart    /    Options / P   Controls");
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
    void flightStatus(const Flight &f, int lighting, int weather, bool demo, bool rivoli, bool taa,
                      int viewId) {
        const float w = extent.x, x = w * .5f;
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
        if (!demo && streetName)
            label(streetName, x, 46, 13, white, 1, .5f);
        else if (!demo) {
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
    }

    // Only completed sectors can be compared. A restart skips the preceding
    // sectors of the rival and never compares its partial time to a full lap.
    static double trialDelta(const TrialClock &clock, const trial::Splits &reference) {
        return trial::splitDelta(clock, reference);
    }
    void trialStatus(const Flight &f, const TrialSession &race) {
        const auto &clock = f.rush;
        const auto &track = clock.route();
        const float w = extent.x, x = w * .5f;
        const bool start = clock.start < 0;
        const Color tone = start || clock.complete() ? mint
                           : track.timedGate(clock.nextMark()) < 0 ? Color(.36, .82, 1., 1.)
                                                                   : orange;
        char value[96];
        box(24, 24, 222, 52);
        box(24, 24, 3, 52, tone);
        if (track.circuit()) {
            const int i = std::min(clock.nextMark(), track.markCount() - 1);
            std::snprintf(value, sizeof value, "%d/%d   %s", i + 1, track.markCount(), track.markName(i));
            label(value, 39, 43, 12, tone);
        } else
            label(track.badge, 39, 43, 12, tone);
        label(track.name(), 39, 65, 16, white, 1);
        box(x - 151, 24, 302, 52);
        std::snprintf(value, sizeof value, tr("SECTEUR %d / 3", "SECTOR %d / 3"),
                      std::min(3, clock.cleared() + 1));
        label(value, x - 136, 45, 13, white, 1);
        label(race.assisted      ? tr("HORS CLASSEMENT", "PRACTICE")
              : start            ? tr("DÉPART", "START")
              : clock.complete() ? tr("ARRIVÉE", "FINISH")
                                 : "SPORT",
              x - 136, 64, 11, tone);
        const auto ms = std::llround(clock.elapsed(f.flying) * 1000.);
        std::snprintf(value, sizeof value, "%02lld:%02lld.%03lld", ms / 60000, ms / 1000 % 60, ms % 1000);
        label(value, x + 136, 58, 24, white, 0, 1);
        for (int i = 0; i < 3; ++i) {
            const Color tint = i < clock.first        ? Color(.20, .25, .31, .75)
                               : clock.split[i] > 0   ? mint
                               : i == clock.cleared() ? orange
                                                      : Color(.51, .58, .63, .80);
            box(x - 151 + i * 102, 73, 98, 3, tint);
        }

        box(w - 246, 24, 222, 52);
        const auto ref = race.ghost == trial::Off ? 0. : trial::total(race.reference);
        const bool imported = race.ghost == trial::Imported;
        // Short split confirmation on the same axis as the timer.
        const int count = clock.cleared();
        if (track.circuit() && !clock.complete() && !f.crashed && !f.drillMiss &&
            count > clock.first && f.flying - clock.last < 1.65) {
            box(x - 84, 80, 168, 28);
            std::snprintf(value, sizeof value, "S%d   %.3f s", count, clock.split[count - 1]);
            label(value, x, 99, 14, mint, 0, .5f);
        }
        if (const auto pace = race.pace(f)) {
            const Color tint = pace->delta < 0. ? mint : pace->delta > 0. ? orange : white;
            box(w - 27, 24, 3, 52, tint);
            label(pace->caption(imported), w - 39, 43, 12, pale, 0, 1);
            pace->describe(value);
            label(value, w - 39, 65, 16, tint, 0, 1);
            return;
        }
        const char *caption = imported && !ref ? tr("IMPORT INDISPONIBLE", "IMPORT UNAVAILABLE")
                              : imported       ? tr("FANTÔME IMPORTÉ", "IMPORTED GHOST")
                              : ref > 0.       ? tr("FANTÔME PERSO", "PERSONAL GHOST")
                              : track.circuit() ? tr("CIRCUIT SPORT", "SPORT CIRCUIT")
                                                : tr("OBJECTIF OR", "GOLD TARGET");
        label(caption, w - 39, 43, 12, pale, 0, 1);
        if (ref > 0.) {
            double remaining = ref;
            for (int i = 0; i < clock.first; ++i)
                remaining -= race.reference[i];
            std::snprintf(value, sizeof value, "%.3f s", remaining);
        } else if (track.circuit() && !race.assisted && !start && track.medals.gold > 0.)
            std::snprintf(value, sizeof value, tr("Or   %.1f s", "Gold   %.1f s"), track.medals.gold);
        else if (track.circuit())
            std::snprintf(value, sizeof value, tr("%d balises   %.0f m", "%d gates   %.0f m"),
                          track.markCount() - track.markForGate(clock.first), track.length(clock.first));
        else
            std::snprintf(value, sizeof value, imported ? tr("Or  %.1f s", "Gold  %.1f s") : "%.1f s",
                          track.medals.gold);
        label(value, w - 39, 65, 17, ref > 0. ? mint : orange, 0, 1);
    }

    struct TrialKeys {
        const char *sector, *restart, *leave, *share;
        TrialKeys(bool pad, bool xbox)
            : sector(!pad   ? "R"
                     : xbox ? "X/R"
                            : tr("Carré/R", "Square/R")),
              restart(!pad   ? tr("Entrée", "Enter")
                      : xbox ? tr("A/Entrée", "A/Enter")
                             : tr("Croix/Entrée", "Cross/Enter")),
              leave(!pad   ? "F4"
                    : xbox ? "LB+X/F4"
                           : tr("L1+Carré/F4", "L1+Square/F4")),
              share(!pad   ? "E"
                    : xbox ? "RB/E"
                           : "R1/E") {}
    };
    void trialGuide(const Flight &f, bool pad, bool xbox, bool fpv) {
        const auto &clock = f.rush;
        const auto &track = clock.route();
        const float x = extent.x * .5f, h = extent.y;
        const bool start = clock.start < 0;
        const TrialKeys keys(pad, xbox);
        // The cyan ring sits directly behind the cyan start cue at Iéna.
        // Keep this small text panel solid even over bright gates and water.
        constexpr Color guideInk{ink.x, ink.y, ink.z, 1.f};
        char value[112];
        if (start) {
            box(x - 278, h - 105, 556, 81, guideInk);
            label(tr("Franchis la porte turquoise pour lancer le chrono",
                     "Fly through the turquoise gate to start the clock"),
                  x, h - 82, 16, mint, 1, .5f);
            label(track.circuit() ? tr("Bleu   passage obligatoire     Or   fin de secteur",
                                      "Blue   required gate     Gold   sector finish") : track.hint(),
                  x, h - 60, 14, white, 1, .5f);
        } else if (track.circuit()) {
            trial::CircuitCue cue(clock, f.a.p, Flight::flatForward(f.a.q), horiz(f.a.v));
            const Color tint = track.timedGate(cue.index) < 0 ? Color(.36, .82, 1., 1.) : orange;
            box(x - 278, h - 92, 556, 68, guideInk);
            // Keep the outside of the bend and the reticle clear. Only a
            // confirmed change of course earns the amber braking cue.
            const trial::Sight sight(guideVP, cue.target);
            if (fpv && cue.waypoint && abs(cue.turn) <= 125.)
                sight.waypoint(*this, F2(extent), mint, ink);
            if (cue.bend) {
                box(x + 63, h - 92, 215, 37, {.26, .15, .06, .98});
                const float anchor = x + (cue.bend < 0 ? 85 : 256);
                const auto point = [&](float dx, float dy) {
                    vertices.push_back({{anchor + cue.bend * dx, h - 73.f + dy}, solid, orange});
                };
                box(anchor - 7, h - 75, 14, 4, orange);
                point(11, 0);
                point(1, -8);
                point(1, 8);
                label(cue.steering(), x + (cue.bend < 0 ? 184 : 157), h - 68, 16, orange, 1, .5f);
            } else {
                Color text = white;
                if (fpv)
                    text.a = sight.opacity(cue);
                label(fpv ? sight.label(cue) : cue.steering(), x + 260, h - 68, 16, text, 1, 1);
            }
            const auto target = cue.crossing() ? tr("Rue", "Street")
                                : !cue.waypoint ? tr("Balise", "Gate")
                                : fpv           ? tr("Repère", "Point")
                                                : tr("Virage", "Turn");
            std::snprintf(value, sizeof value, "%s  %.1f m", target, cue.gap);
            label(value, x - 260, h - 68, 16, tint, 1);
            if (std::abs(cue.height) < .25)
                label(tr("Altitude OK", "Height OK"), x - 34, h - 68, 15, mint, 1, .5f);
            else {
                std::snprintf(value, sizeof value,
                              cue.height > 0 ? tr("Monte  %.1f m", "Climb  %.1f m")
                                              : tr("Descends  %.1f m", "Drop  %.1f m"), std::abs(cue.height));
                label(value, x - 34, h - 68, 15, white, 1, .5f);
            }
        } else {
            box(x - 211, h - 84, 422, 60, guideInk);
            const V shift = track.gates[clock.next] - f.a.p;
            const double lateral = glm::dot(shift, track.right(clock.next));
            const double gap = std::max(0., glm::dot(shift, track.normal(clock.next)));
            std::snprintf(value, sizeof value, tr("Porte  %.1f m", "Gate  %.1f m"), gap);
            label(value, x - 196, h - 61, 14, orange, 1);
            if (std::abs(shift.y) <= .25 * track.radius)
                label(tr("Altitude OK", "Height OK"), x, h - 61, 14, mint, 1, .5f);
            else {
                std::snprintf(value, sizeof value,
                              shift.y > 0. ? tr("Monte  %.1f m", "Climb  %.1f m")
                                           : tr("Descends  %.1f m", "Drop  %.1f m"),
                              std::abs(shift.y));
                label(value, x, h - 61, 14, white, 1, .5f);
            }
            if (fpv) {
                const trial::CircuitCue cue(clock, f.a.p, Flight::flatForward(f.a.q));
                const trial::Sight sight(guideVP, cue.target);
                Color text = sight.side || !sight.visible() || abs(cue.turn) > 125. ? white : mint;
                text.a = sight.opacity(cue);
                label(sight.label(cue), x + 196, h - 61, 14, text, 1, 1);
            } else if (std::abs(lateral) <= .35 * track.radius)
                label(tr("Dans l’axe", "On axis"), x + 196, h - 61, 14, mint, 1, 1);
            else {
                std::snprintf(value, sizeof value,
                              lateral > 0. ? tr("Droite  %.1f m", "Right  %.1f m")
                                           : tr("Gauche  %.1f m", "Left  %.1f m"),
                              std::abs(lateral));
                label(value, x + 196, h - 61, 14, white, 1, 1);
            }
        }
        std::snprintf(
            value, sizeof value,
            tr("%s  Secteur    %s  Repartir    %s  Vol libre", "%s  Sector    %s  Restart    %s  Free flight"),
            keys.sector, keys.restart, keys.leave);
        label(value, x, h - 37, pad ? 12 : 13, pale, 1, .5f);
    }

    struct MedalGoal {
        Medal medal;
        double target, gain;
    };
    static MedalGoal nextMedal(const MedalTimes &times, double seconds) {
        const auto earned = times.award(seconds);
        if (earned == Medal::Gold || times.gold <= 0. || seconds <= 0.)
            return {Medal::None, 0., 0.};
        const auto target = earned == Medal::Silver ? std::pair{Medal::Gold, times.gold}
                          : earned == Medal::Bronze ? std::pair{Medal::Silver, times.silver}
                                                    : std::pair{Medal::Bronze, times.bronze};
        // Use the display precision for both sides, exactly as the judge does.
        const double gain = (std::llround(seconds * 1000.) - std::llround(target.second * 1000.)) / 1000.;
        return {target.first, target.second, gain};
    }

    void trialCard(const Flight &f, const TrialSession &race, bool pad, bool xbox, bool paused) {
        const auto &clock = f.rush;
        const auto &track = clock.route();
        const float x = extent.x * .5f, left = x - 266, right = x + 266;
        const TrialKeys keys(pad, xbox);
        const bool finished = f.done && clock.complete();
        const bool ranked = finished && !race.assisted && !race.log.assisted && !clock.first &&
                            f.mode == SPORT && !f.crashed && !f.drillMiss;
        const bool automatic = finished && race.assisted && !race.userFlight() && !clock.first && track.circuit();
        const bool medal = ranked && race.medal != Medal::None;
        const auto goal = ranked && track.circuit() ? nextMedal(track.medals, clock.elapsed(f.flying))
                                                    : MedalGoal{};
        const float height = paused || automatic ? 328.f : goal.medal != Medal::None ? 414.f : 384.f;
        const float top = (extent.y - height) * .5f;
        const Color tone = paused                                 ? mint
                           : !finished                            ? orange
                           : medal && race.medal == Medal::Gold   ? Color(1.f, .81f, .31f, 1)
                           : medal && race.medal == Medal::Silver ? Color(.81f, .88f, .96f, 1)
                           : medal                                ? Color(1.f, .65f, .41f, 1)
                                                                  : mint;
        char value[128];
        box(0, 0, extent.x, extent.y, {.01, .036, .06, .38});
        box(left - 24, top, 580, height, {.018, .063, .095, .97});
        box(left - 24, top, 580, 3, tone);
        label(track.name(), left, top + 32, 16, pale, 1);
        label(paused      ? "PAUSE"
              : !finished ? tr("ESSAI INTERROMPU", "RUN ENDED")
              : ranked    ? tr("ARRIVÉE", "FINISH")
                          : tr("HORS CLASSEMENT", "PRACTICE"),
              right, top + 32, 13, tone, 0, 1);
        if (paused) {
            label(tr("Défi en pause", "Trial paused"), left, top + 77, 29, white, 2);
            label(armStatus ? armStatus : track.hint(clock.cleared()), left, top + 106, 15, pale, 1);
            auto row = [&](int pos, const char *action, const char *key) {
                const float y = top + 154 + pos * 35;
                box(left, y - 25, 532, 1, {.26, .34, .37, 1});
                label(action, left, y, 15, white, 1);
                label(key, right, y, 14, mint, 0, 1);
            };
            row(0, tr("Reprendre", "Resume"),
                !pad   ? fromLauncher ? tr("Échap / P / Entrée", "Esc / P / Enter")
                                      : tr("P / Entrée", "P / Enter")
                : xbox ? "Menu / A / P"
                       : tr("Options / Croix / P", "Options / Cross / P"));
            // From the launcher, West returns to settings while paused.
            row(1,
                finished ? tr("Refaire le parcours", "Restart course")
                         : tr("Rejouer le secteur", "Retry sector"),
                fromLauncher && pad ? tr("R (clavier)", "R key") : keys.sector);
            row(2, tr("Vol libre", "Free flight"), keys.leave);
            row(3,
                fromLauncher ? tr("Retour aux paramètres", "Back to settings")
                             : tr("Quitter le vol", "Leave flight"),
                fromLauncher ? pauseSettingsKeys(pad, xbox) : tr("Échap", "Esc"));
            std::snprintf(
                value, sizeof value,
                tr("Après reprise, %s relance le parcours.", "After resuming, %s restarts the course."),
                keys.restart);
            label(value, x, top + 301, 14, pale, 1, .5f);
            return;
        }

        if (finished) {
            std::snprintf(value, sizeof value, "%.3f s", clock.elapsed(f.flying));
            label(value, left, top + 80, 34, white, 2);
            const char *award = automatic                     ? tr("Vol automatique", "Autopilot")
                                : !ranked                       ? tr("Entraînement", "Practice")
                                : race.medal == Medal::Gold   ? tr("Médaille d’or", "Gold medal")
                                : race.medal == Medal::Silver ? tr("Médaille d’argent", "Silver medal")
                                : race.medal == Medal::Bronze ? tr("Médaille de bronze", "Bronze medal")
                                                              : medalName(race.medal);
            label(award, right, top + 78, 24, tone, 2, 1);
            const auto best = race.personal.best.seconds();
            if (automatic)
                std::snprintf(value, sizeof value, tr("%d balises validées", "%d gates cleared"), track.markCount());
            else if (!ranked)
                std::snprintf(value, sizeof value, "%s", tr("Essai sans classement", "Unranked attempt"));
            else if (!race.stored)
                std::snprintf(value, sizeof value, "%s", tr("Record non enregistré", "Best time not saved"));
            else if (best > 0.)
                std::snprintf(value, sizeof value,
                              race.record ? tr("Nouveau record  %.3f s", "New best  %.3f s")
                                          : tr("Record  %.3f s", "Personal best  %.3f s"),
                              best);
            else
                std::snprintf(value, sizeof value, "%s", tr("Parcours terminé", "Course complete"));
            label(value, left, top + 109, 14, race.record ? mint : !race.stored ? orange : pale, 1);
        } else {
            const auto reason = !f.cause.empty() ? causeText(f.cause)
                                : f.inWater()    ? tr("Immersion", "Water landing")
                                                 : "Collision";
            label(reason, left, top + 78, 24, tone, 2);
            label(track.hint(clock.cleared()), left, top + 109, 15, white, 1);
        }
        const auto advice = trial::debrief(clock, race.personal, !ranked);
        if (advice.compared) {
            std::snprintf(value, sizeof value, tr("Écart total  %+.3f s", "Total gap  %+.3f s"),
                          advice.totalDelta);
            label(value, right, top + 109, 14, advice.totalDelta > 0. ? orange : mint, 0, 1);
        }

        if (ranked && race.record && race.stored && race.ghost == trial::Own) {
            const auto tip = trial::ghostSaved(race.personal.previous);
            if (advice.compared)
                std::snprintf(value, sizeof value, tr("%s   Écarts sur %.3f s", "%s   Gaps to %.3f s"),
                              tip, trial::total(race.personal.previous));
            label(advice.compared ? value : tip, left, top + 138, 13, mint, 1);
        } else if (advice.compared) {
            std::snprintf(value, sizeof value,
                          tr("Écarts sur le précédent record personnel   %.3f s",
                             "Differences from your previous personal best   %.3f s"),
                          trial::total(race.personal.previous));
            label(value, left, top + 138, 13, pale, 1);
        } else
            label(tr("Temps par secteur", "Sector times"), left, top + 138, 13, pale, 1);
        for (int i = 0; i < 3; ++i) {
            const float cx = x + (i - 1) * 180;
            const double seconds = clock.split[i];
            const bool focus = i == advice.sector;
            box(cx - 86, top + 149, 172, 78, focus ? Color(.20, .15, .12, 1) : Color(.04, .13, .17, 1));
            if (focus)
                box(cx - 86, top + 149, 172, 2, orange);
            if (track.circuit())
                std::snprintf(value, sizeof value, "S%d   %s", i + 1, track.markName(track.markForGate(i)));
            else
                std::snprintf(value, sizeof value, tr("SECTEUR %d", "SECTOR %d"), i + 1);
            label(value, cx, top + 169, 12, focus ? orange : pale, track.circuit() ? 1 : 0, .5f);
            if (seconds > 0.)
                std::snprintf(value, sizeof value, "%.3f s", seconds);
            label(seconds > 0. ? value : "-", cx, top + 195, 18, seconds > 0. ? white : pale, 0, .5f);
            if (advice.compared)
                label(advice.gap(i), cx, top + 216, 14, advice.delta[i] > 0. ? orange : mint, 1, .5f);
        }
        if (automatic) {
            label(tr("Tour complet en mode Sport", "Full lap in Sport mode"), x, top + 267, 18, mint, 1, .5f);
            label(tr("Aucun record ni fantôme enregistré.", "No personal best or ghost saved."),
                  x, top + 294, 14, pale, 1, .5f);
            return;
        }
        label(advice.text, left, top + 256, 16, advice.sector >= 0 ? orange : white, 1);
        if (ranked) {
            std::snprintf(value, sizeof value, tr("%s   Exporter le fantôme", "%s   Export ghost"),
                          keys.share);
            label(race.exported       ? tr("Fantôme exporté", "Ghost exported")
                  : race.exportFailed ? tr("Échec de l’export", "Export failed")
                                      : value,
                  left, top + 286, 14, race.exportFailed ? orange : mint, 1);
        } else if (!advice.checkpoint.empty())
            label(advice.checkpoint, left, top + 286, 14, pale, 1);
        if (race.userFlight() && race.log.frames.size() > 1)
            label(race.saved ? tr("Blackbox enregistrée", "Blackbox saved")
                             : tr("Échec Blackbox", "Blackbox save failed"),
                  right, top + 286, 13, race.saved ? pale : orange, 1, 1);
        float footer = top + 304;
        if (goal.medal != Medal::None) {
            std::snprintf(value, sizeof value, tr("Objectif %s   %.1f s", "%s target   %.1f s"),
                          medalName(goal.medal), goal.target);
            label(value, left, footer + 12, 14, orange, 1);
            std::snprintf(value, sizeof value, tr("%.3f s à gagner", "Gain %.3f s"), goal.gain);
            label(value, right, footer + 12, 14, orange, 1, 1);
            footer += 30;
        }
        box(left, footer, 532, 1, {.26, .34, .37, 1});
        box(left, footer + 18, 190, 38, mint);
        std::snprintf(value, sizeof value, pad ? tr("%s   Refaire", "%s   Retry") : tr("%s   Refaire le défi", "%s   Retry full course"),
                      keys.restart);
        label(value, left + 95, footer + 42, 14, {.018, .063, .095, 1}, 1, .5f);
        if (advice.sector >= 0) {
            std::snprintf(value, sizeof value, pad ? tr("%s   Secteur %d", "%s   Sector %d") : tr("%s   Entraînement S%d", "%s   Practise S%d"), keys.sector,
                          advice.sector + 1);
            label(value, left + 282, footer + 32, 14, white, 1, .5f);
            label(tr("Hors classement", "Unranked"), left + 282, footer + 50, 12, pale, 1, .5f);
        }
        std::snprintf(value, sizeof value, tr("%s   Vol libre", "%s   Free flight"), keys.leave);
        label(value, right, footer + 42, pad ? 12 : 14, mint, 1, 1);
    }

    void firstArch(const iena::Cue &cue) {
        const float x = extent.x * .5f, h = extent.y;
        iena::drawCard(*this, cue, x, h);
        if (cue.step != iena::Step::Approach && cue.step != iena::Step::Clear)
            return;
        // Project into the actual camera, keeping the flight reticle unobstructed.
        const auto clip = guideVP * glm::vec4(F(cue.target), 1.f);
        if (clip.w <= .5f)
            return;
        const F2 q = F2(clip) * F2(x, -h * .5f) / clip.w;
        if (abs(q.x) > x - 40 || abs(q.y) > h * .5f - 170)
            return;
        for (float dx : {-1.f, 1.f})
            for (float dy : {-1.f, 1.f}) {
                const float l = x + q.x + dx * 22, t = h * .5f + q.y + dy * 22;
                for (float halo : {1.f, 0.f}) {
                    auto c = halo ? ink : orange;
                    box(l - (dx > 0 ? 8 : 0) - halo, t - halo, 10 + 2 * halo, 2 + 2 * halo, c);
                    box(l - halo, t - (dy > 0 ? 8 : 0) - halo, 2 + 2 * halo, 10 + 2 * halo, c);
                }
            }
    }

    void layout(const Flight &f, int width, int height, int lighting, int weather, bool demo, bool paused,
                bool fpsVisible, float fps, bool rivoli, bool pad, bool xbox, bool taa = false,
                int level = -1, float cost = 0, int viewId = 1, const char *music = nullptr,
                const TrialSession *race = nullptr) {
        vertices.clear();
        float scale = min(width / 982.f, height / 660.f);
        if (scale <= 0)
            return;
        float w = width / scale, h = height / scale, x = w * .5f, y = h * .5f;
        extent = {w, h, 0, 0};
        if (replay && !paused && (replay->pending() || replay->playing()))
            return replayHud(*this, *replay, pad, xbox, w, h);
        if (navigation && paused && navigation->expanded)
            return navigation->draw(*this, f, w, h);
        if (tour) {
            char prefix[64];
            std::snprintf(prefix, sizeof prefix, "PARIS    %02d / %02d", tour.number, tour.count);
            const auto title = tour.paused ? tr("Espace pour reprendre", "Space to resume") : tour.place;
            const auto caption = tour.paused ? "PAUSE" : prefix;
            float width = 0;
            const auto start = vertices.size();
            label(title, 40, h - 38, 19, white, 1);
            for (size_t i = start; i < vertices.size(); ++i)
                width = std::max(width, vertices[i].position.x);
            vertices.resize(start);
            box(24, h - 83, std::max(180.f, width - 8), 60);
            box(24, h - 83, 2, 60, mint);
            label(caption, 40, h - 62, 11, mint);
            label(title, 40, h - 38, 19, white, 1);
            return;
        }
        char value[96];
        const bool timed = f.rush.active && race;
        const bool puzzle = mysteryGame && mysteryGame->active() && !f.crashed;
        // Narrow screens leave no room between both photo control panels.
        const bool stack = puzzle && w < 1110;
        if (radioNotice && !paused && !demo && !f.crashed && !f.done) {
            const float top = h - (stack ? 210 : 149);
            box(x - 222, top, 444, 33);
            label(radioNotice, x, top + 22, 14, orange, 1, .5f);
        }
        if (radioOnly)
            return;
        if (follow) {
            trainHud(*this, f, *follow, paused, pad, xbox, w, h, fpsVisible, fps);
            if (!demo && follow->mission.done && !follow->reviewing)
                rewardHud(*this, follow->reward, w, h);
            return;
        }
        if (puzzle || (photo && photo->active() && !f.crashed)) {
            if (puzzle)
                mysteryHud(*this, f, *mysteryGame, paused, pad, xbox, w, h, fpsVisible, fps);
            else
                photoHud(*this, f, *photo, paused, pad, xbox, w, h, fpsVisible, fps);
            const bool result = puzzle ? mysteryGame->credited() && !mysteryGame->browsing() : photo->result;
            if (result && !demo)
                rewardHud(*this, puzzle ? mysteryGame->reward : photo->reward, w, h);
            else if (armStatus && !paused) {
                const float top = h - (stack ? 170 : 54);
                box(x - 210, top, 420, 32);
                label(armStatus, x, top + 22, 14, orange, 1, .5f);
            }
            return;
        }
        if (timed)
            trialStatus(f, *race);
        else
            flightStatus(f, lighting, weather, demo, rivoli, taa, viewId);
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
        if (timed) {
            if (paused || f.crashed || f.drillMiss || f.done) {
                trialCard(f, *race, pad, xbox, paused);
                if (replay && !paused)
                    replayPrompt(*this, replay->info, pad, xbox, x, h);
                if (f.done && !demo && !paused)
                    rewardHud(*this, race->reward, w, h);
                return;
            }
            trialGuide(f, pad, xbox, viewId == 1 && f.mode == SPORT);
            return reticle(viewId);
        }
        if (paused)
            return help(pad, xbox, level >= 0, music, f.paris && f.departure == 0 && !demo && !streetName);
        if (navigation && !demo)
            navigation->draw(*this, f, w, h);
        if (music) {
            box(x - 150, 85, 300, 30);
            std::snprintf(value, sizeof value, tr("Musique  /  %s", "Music  /  %s"), music);
            label(value, x, 105, 13, mint, 1, .5f);
        }
        iena::Cue cue;
        if (ienaGuide && f.paris && f.departure == 0 && !demo && !radioNotice &&
            (!armStatus || mappedRadio) && viewId != 2 && viewId != 4) {
            const auto key = SDL_GetKeyFromScancode(SDL_SCANCODE_Q, SDL_KMOD_NONE, false);
            cue = iena::cue(f, pad, xbox, mappedRadio, key == SDLK_UNKNOWN ? !english : key == SDLK_A, takeoff);
        }
        if (cue)
            firstArch(cue);
        else if (f.crashed || f.done || f.grounded || demo || f.flying < 5.) {
            float width = tipWidth(pad);
            box(x - width * .5f, h - 60, width, 36);
            const char *tip = armStatus && f.grounded && !f.crashed && !f.done ? armStatus
                              : mappedRadio && f.grounded && !demo && !f.crashed && !f.done
                                  ? tr("Gaz   Décoller     N   Site     P   Commandes",
                                       "Throttle   Take off     N   Site     P   Controls")
                                  : flightTip(f, demo, pad, xbox);
            label(tip, x, h - 38, 13, f.crashed ? orange : white, 1, .5f);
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
            if (replay)
                replayPrompt(*this, replay->info, pad, xbox, x, h);
            return;
        }
        reticle(viewId);
    }
    void reticle(int viewId) {
        const float x = extent.x * .5f, y = extent.y * .5f;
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
    using HudLayout::replay;
    using HudLayout::follow;
    using HudLayout::photo;
    using HudLayout::mysteryGame;
    using HudLayout::navigation;
    using HudLayout::radioState;
    using HudLayout::ienaGuide;
    using HudLayout::guideVP;
    using HudLayout::radioOnly;
    using HudLayout::streetName;
    using HudLayout::tour;
    SDL_GPUDevice *device = nullptr;
    SDL_GPUTexture *atlas = nullptr;
    SDL_GPUSampler *sampler = nullptr;
    SDL_GPUGraphicsPipeline *pipeline = nullptr;
    SDL_GPUBuffer *buffer = nullptr;
    SDL_GPUTransferBuffer *staging = nullptr;
    static constexpr Uint32 capacity = 24576 * sizeof(Point);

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
        pipeline = requireGPU(createGraphicsPipeline(dev, &spec),
                              tr("Composition du HUD", "HUD composition"));
    }

    void prepare(SDL_GPUCopyPass *copy, const Flight &f, int width, int height, int lighting, int weather,
                 bool demo, bool paused, bool fpsVisible, float fps, bool rivoli = false, bool pad = false,
                 bool xbox = false, bool taa = false, int level = -1, float cost = 0, int viewId = 1,
                 const char *music = nullptr, const TrialSession *race = nullptr, std::string_view guide = {}) {
        layout(f, width, height, lighting, weather, demo, paused, fpsVisible, fps, rivoli, pad, xbox, taa,
               level, cost, viewId, music, race);
        if (!guide.empty()) {
            box(0, 0, extent.x, 24, mint);
            label(guide, extent.x * .5f, 18, 16, ink, 1, .5f);
        }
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
