#include "screens.hpp"
using namespace ik;
// L'ordre des indices change avec les tuiles. Chaque cellule conserve ses deux triangles.
static bool coverage(const Mesh &m, const std::vector<Patch> &tiles, int n) {
    const int side = 2 * n + 1;
    if (m.idx.size() != size_t(24 * n * n))
        return false;
    std::vector<bool> cells(side * side);
    int end = 0;
    for (const Patch &tile : tiles) {
        if (tile.first != end || tile.count % 6 || tile.count <= 0)
            return false;
        end += tile.count;
        if (size_t(end) > m.idx.size())
            return false;
        for (int i = tile.first; i < end; i += 6) {
            int a = int(m.idx[i]);
            std::array<int, 6> expected{a, a + side, a + side + 1, a, a + side + 1, a + 1};
            if (a < 0 || a >= side * (side - 1) || a % side == side - 1 || cells[a])
                return false;
            cells[a] = true;
            for (int j = 0; j < 6; j++) {
                if (m.idx[i + j] != unsigned(expected[j]))
                    return false;
                F off = glm::abs(m.v[expected[j]].p - tile.center);
                if (glm::any(glm::greaterThan(off, tile.extent)))
                    return false;
            }
        }
    }
    return size_t(end) == m.idx.size();
}
int main() {
    int errors = 0;
    auto check = [&](bool ok, const char *message) {
        std::cout << (ok ? "PASS " : "FAIL ") << message << "\n";
        errors += !ok;
    };
    // City projection and sky rays are pure camera math, even without GL.
    {
        Camera camera;
        Pose pose;
        pose.p = V(3630., 90., -366.);
        pose.q = glm::angleAxis(1.235, up);
        auto aim = [&](bool reverse) {
            camera.aim(pose, 0.f, 1.6f, false, 1, {}, {}, true, GPS, true, reverse);
        };
        auto depth = [&](float distance) {
            auto p = camera.vp * glm::vec4(camera.eye + camera.dir * distance, 1.f);
            return p.z / p.w;
        };
        aim(true);
        check(abs(depth(.038f) - 1.f) < .02f && abs(depth(5900.f)) < 1.e-9f &&
                  depth(1000.f) > depth(1000.02f),
              "Paris, séparation de deux centimètres à un kilomètre en profondeur inversée");
        auto rays = camera.skyRays;
        pose.p += V(.006, 0., 0.);
        aim(false);
        check(camera.skyRays == rays && abs(depth(.038f) + 1.f) < .02f && abs(depth(5900.f) - 1.f) < 1.e-6f,
              "Paris, stabilité du ciel et repli OpenGL classique");
        Renderer::ParisPasses passes;
        passes.update(1.f);
        passes.update(.975f);
        check(passes.mirror, "Le miroir résiste à une petite baisse de résolution");
        passes.update(.825f);
        check(!passes.mirror && passes.contacts && passes.msaa, "Seuils distincts des effets parisiens");
        passes.update(.7f);
        check(!passes.contacts && !passes.msaa, "Réduction des effets sous forte charge");
    }
    for (int n : {122, 224}) {
        std::vector<Patch> tiles;
        auto m = mountain(n, tiles);
        check(coverage(m, tiles, n), "Terrain conservé y compris les tuiles de bord");
        bool valid = true;
        for (float angle : {.0f, .84f, 1.9f, 3.8f, 5.1f}) {
            F eye{1, 8, -11};
            for (float flip : {1.f, -1.f}) {
                M vp = glm::perspective(glm::radians(65.f), 1.6f, .075f, 3100.f) *
                       glm::lookAt(eye, eye + radial(angle) - U * .13f, U) * glm::scale(M(1), F(1, flip, 1));
                Frustum frustum(vp);
                size_t visible = 0;
                for (auto &tile : tiles) {
                    if (frustum.intersects(tile)) {
                        visible += tile.count;
                        continue;
                    }
                    for (int i = tile.first; i < tile.first + tile.count; i++) {
                        auto clip = vp * glm::vec4(m.v[m.idx[i]].p, 1.f);
                        if (glm::all(glm::lessThanEqual(glm::abs(F(clip)), F(clip.w))))
                            valid = false;
                    }
                }
                valid &= visible > 0 && visible < m.idx.size();
            }
        }
        check(valid, "Champ direct et miroir, cinq orientations, aucun sommet visible écarté");
    }
    for (auto dock : stations) {
        Flight f;
        f.grounded = false;
        f.a.p = dock + 1.5 * up;
        f.contact(f.a.p);
        check(f.crashed && f.cause == "Station lacustre", "Contact de la façade du chalet");
        V side = dock.x > 0 ? right : -right;
        check(cabinContact(dock - 6. * side) && cabinContact(dock + 2. * side + 6. * up + ahead * 1.7) &&
                  !cabinContact(dock + 7. * up) && !cabinContact(dock - 8. * side),
              "Ponton, cheminée et dégagements");
    }
    for (int i = 0; i <= 700; i++)
        if (cabinContact(linePoint(i * .01)))
            errors++;
    std::filesystem::create_directories("local");
    std::filesystem::create_directories("runs");
    Session s;
    s.r.profile(2, 85);
    check(s.r.quality == 2 && int(1920 * s.r.scale) == 1632 && int(1200 * s.r.scale) == 1020,
          "Élevé à 85 % en 1632 × 1020");
    s.r.profile(2);
    check(s.r.scale == 1.f, "Résolution native par défaut en Élevé");
    s.r.profile(1);
    check(s.r.quality == 1 && abs(s.r.scale - .85) < 1.e-6, "Retour au réglage Équilibré");
    s.reset(false, true);
    s.key(SDLK_L);
    check(!s.r.lighting(false) && s.r.alpineLight, "Équilibré conserve le rendu classique");
    s.r.profile(2);
    s.key(SDLK_L);
    check(!s.r.lighting(false) && s.r.lighting(true) == 1, "Éclairage indépendant de chaque carte");
    s.key(SDLK_L);
    check(s.r.lighting(false) == 1, "Retour à la lumière du soleil dans le Val d’Or");
    s.r.profile(1);
    for (int i = 0; i < 200; i++)
        s.tick(1. / 60., false);
    auto pose = s.f.a;
    auto battery = s.f.mah, time = s.f.flying;
    auto samples = s.log.frames.size();
    s.camera = 1;
    s.padKey(SDL_GAMEPAD_BUTTON_TOUCHPAD);
    s.padKey(SDL_GAMEPAD_BUTTON_NORTH);
    s.padKey(SDL_GAMEPAD_BUTTON_WEST);
    s.padKey(SDL_GAMEPAD_BUTTON_SOUTH);
    s.checkButton(true);
    s.tick(12, false);
    check(s.page == Page::Photo && s.f.flying == time && s.f.mah == battery && s.f.a.p == pose.p &&
              samples == s.log.frames.size() && s.captureRequested && s.autoFly,
          "Cliché sans modifier la batterie, le vol, le pilote ou la télémétrie");
    check(s.solarTime == 0 && s.r.cam.photo.light == 1 && s.r.cam.photo.composition == 1,
          "Heure et scène indépendantes du jeu");
    s.captureRequested = false;
    s.key(SDLK_O);
    s.tick(1. / 60., false);
    check(s.page == Page::Fly && s.camera == 1 && s.f.flying > time && s.f.flying < time + .02,
          "Retour à la vue initiale sans rattraper le temps de pose");
    s.testing = true;
    s.r.profile(2);
    s.key(SDLK_L);
    check(s.r.lighting(false) == 1, "Éclairage verrouillé pendant une mesure");
    s.r.profile(1);
    s.key(SDLK_F8);
    check(s.page == Page::Fly, "Mode photo désactivé pendant une mesure");
    s.testing = false;
    s.page = Page::Pause;
    s.replay();
    s.rate = .5;
    s.tick(.6, false);
    auto at = s.playback().play;
    s.key(SDLK_F8);
    s.tick(3, false);
    s.key(SDLK_ESCAPE);
    check(s.page == Page::Replay && at == s.playback().play && s.rate == .5,
          "Photo en relecture sans modifier le curseur ni la vitesse");
    {
        Session preview;
        preview.preferHighPerth = true;
        preview.page = Page::Replay;
        preview.returnPage = Page::Archive;
        preview.archive.frames.emplace_back();
        preview.archive.perth = true;
        preview.key(SDLK_L);
        check(preview.r.cityLight == 2 && preview.r.quality == 1, "Éclairage du vol archivé à Perth");
        preview.key(SDLK_O);
        preview.key(SDLK_T);
        check(preview.r.cityLight == 0 && preview.r.alpineLight && preview.r.cam.photo.light == 0,
              "Une photo d’archive utilise la carte du vol enregistré");
    }
    s.reset(false, true);
    s.clock.start();
    s.tick(.01, false);
    auto advance = [&]() {
        double t = s.f.t;
        for (int n = 0; n < 150 && t == s.f.t; n++) {
            std::this_thread::sleep_for(std::chrono::milliseconds(4));
            s.sync();
        }
        return s.f.t > t;
    };
    check(advance(), "Simulation dédiée active");
    s.key(SDLK_O);
    double frozen = s.f.t;
    std::this_thread::sleep_for(std::chrono::milliseconds(36));
    s.tick(.036, false);
    s.sync();
    check(s.f.t == frozen, "Gel effectif du fil de physique");
    s.key(SDLK_O);
    s.tick(.01, false);
    check(advance(), "Reprise du fil de physique");
    return errors ? 1 : 0;
}
