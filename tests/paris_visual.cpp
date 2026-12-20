// Offscreen visual regression tool. Use the same binary settings, camera,
// wall clock and traffic for both runs. No flight logs or user settings written.
#include "screens.hpp"
#include <fstream>
using namespace ik;
// A 25 cm camera translation at 2 m depth must sample exactly one pixel
// to the right in the previous 16x16, 90 degree view, even far from origin.
static void checkTemporal() {
    TemporalAA aa;
    aa.init();
    Target scene;
    GLuint vao;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    Camera camera;
    camera.fpv = true;
    camera.fov = 90;
    auto require = [](bool ok, const char *why) {
        if (!ok || glGetError() != GL_NO_ERROR)
            throw std::runtime_error(why);
    };
    for (bool reverse : {true, false}) {
        aa.invalidate();
        scene.resize(16, 16, GL_RGBA16F, reverse ? GL_DEPTH_COMPONENT32F : GL_DEPTH_COMPONENT24);
        float yaw = 0, craft = 0;
        auto draw = [&](float t, float x, float depth, bool marker, int light = 1, bool paris = true) {
            camera.eye = F(4000 + x, 70, -1632);
            camera.model = glm::translate(M(1), camera.eye + F(craft, 0, -1.3f));
            float nearPlane = camera.fpv ? .038f : .075f;
            M projection = glm::perspective(glm::radians(camera.fov), 1.f, nearPlane, 5900.f);
            if (reverse) {
                projection[2][2] = nearPlane / (5900.f - nearPlane);
                projection[3][2] = 5900.f * projection[2][2];
            }
            M view = glm::rotate(M(1), yaw, U);
            camera.dir = F(glm::transpose(view) * glm::vec4(-Z, 0));
            camera.vp = glm::translate(projection * view, -camera.eye);
            camera.skyRays = glm::scale(glm::transpose(view), F(1, 1, -1));
            camera.skyRays[3] = glm::vec4(0);
            float ratio = nearPlane / 5900.f, z = (nearPlane / depth - ratio) / (1.f - ratio);
            glClearDepth(reverse ? z : 1.f - z);
            glClearColor(marker ? .85f : .31f, .22f, .29f, 1.6f);
            scene.bind();
            glEnable(GL_SCISSOR_TEST);
            glScissor(marker ? 9 : 8, 8, 1, 1);
            glClearColor(marker ? .29f : .21f, .22f, .29f, 1.6f);
            glClear(GL_COLOR_BUFFER_BIT);
            glDisable(GL_SCISSOR_TEST);
            aa.resolve(scene, camera, t, light, paris, reverse, true);
            glm::vec4 pixel{};
            glReadPixels(8, 8, 1, 1, GL_RGBA, GL_FLOAT, glm::value_ptr(pixel));
            require(std::abs(pixel.a - depth) < .01f, "Profondeur temporelle");
            return pixel.r;
        };
        auto cold = [&](float r) {
            require(!aa.reuse && std::abs(r - .21f) < .001f, "Historique conservé après une coupure");
        };
        draw(0, 0, 2, true);
        float filtered = draw(.01f, .25f, 2, false);
        require(aa.reuse && filtered > .25f && filtered < .29f, "Reprojection à 4 km");
        require(filtered == draw(.01f, .25f, 2, false), "Pose répétée");
        require(std::abs(draw(.02f, .25f, 3, false) - .21f) < .001f && aa.reuse, "Objet découvert");
        aa.invalidate();
        draw(0, 0, 2, true);
        // Rotate from the centre of pixel 8 to the ray through pixel 9.
        yaw = std::atan(3.f / 16) - std::atan(1.f / 16);
        filtered = draw(.01f, 0, 2 * std::sqrt(265.f / 257), false);
        require(aa.reuse && filtered > .25f && filtered < .29f, "Reprojection en lacet");
        yaw = 1;
        cold(draw(.02f, 0, 2, false));
        yaw = 0;
        cold(draw(.025f, 0, 2, false));
        cold(draw(.03f, 55, 2, false));
        cold(draw(.04f, 55, 2, false, 2));
        cold(draw(.05f, 55, 2, false, 2, false));
        cold(draw(.01f, 55, 2, false, 2, false));
        cold(draw(1, 55, 2, false, 2, false));
        require(aa.resolve(scene, camera, 1, 2, false, reverse, false) == scene.tex && !aa.active,
                "Repli sans historique");
        cold(draw(1.01f, 55, 2, false, 2, false));
        camera.fpv = false;
        cold(draw(1.015f, 55, 2, false, 2, false));
        // The middle pixel must be protected even when the rotor covered
        // it in only one of the two frames. Away from the drone, blend.
        for (auto shift : {F2(0, 5), F2(5, 0), F2(5, 5)}) {
            float oldX = shift.x, newX = shift.y;
            aa.invalidate();
            craft = oldX;
            draw(0, 0, 2, true);
            craft = newX;
            float red = draw(.01f, .25f, 2, false);
            require(aa.reuse && ((oldX && newX) ? red > .25f : std::abs(red - .21f) < .001f),
                    "Masque du drone en poursuite");
        }
        camera.fpv = true;
        cold(draw(.02f, .25f, 2, false));
        scene.resize(18, 18, GL_RGBA16F, scene.depthFormat);
        cold(draw(.025f, .25f, 2, false));
    }
    std::cout << "TAA • translation, lacet, arrêt, profondeur, coupures, taille et repli vérifiés dans les deux "
                 "sens de Z\n";
}
// Exercise the actual GLSL at sub-texel spacing. Both profiles straddle
// the wrap between the last and first columns of an RGBA8 road atlas.
static void checkRoads() {
    constexpr int width = 256;
    std::array<std::array<uint8_t, 4>, 16> atlas{};
    for (int row = 0; row < 4; ++row) {
        auto *line = atlas.data() + row * 4;
        if (row == 0 || row == 3) {
            line[3] = {56, 72, 128, 248};
            line[0] = {72, 88, 128, 248};
        } else {
            line[3] = {64, 160, 128, 248};
            line[0] = {64, 96, 128, 248};
        }
    }
    Target target;
    target.resize(width, 1, GL_RG32F);
    target.bind();
    GLuint tex, vao;
    glGenTextures(1, &tex);
    bindTexture(tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 4, 4, 0, GL_RGBA, GL_UNSIGNED_BYTE, atlas.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    Shader shader;
    shader.make(screenVs, std::string(riverLight) + surfaceFS + R"GL(
in vec2 uv;
out vec2 result;
float noise21(vec2 p) { return 0.; }
void main() {
    vec2 normal;
    float confidence;
    float x=uv.x-.5;
    result.x=(parisRoad(vec2(x,0.),normal,confidence).r-64.)/16.;
    result.y=(parisRoad(vec2(x,2.),normal,confidence).r-64.)/16.;
}
)GL");
    shader.use();
    shader.set("streets", 0);
    shader.set("materials", 1);
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    std::array<F2, width> samples;
    glReadPixels(0, 0, width, 1, GL_RG, GL_FLOAT, samples.data());
    if (glGetError() != GL_NO_ERROR)
        throw std::runtime_error("Lecture du profil de chaussée");
    for (int i = 0; i < width; ++i) {
        float x = (i + .5f) / width - .5f;
        if (!(abs(samples[i].x - x) < .001f && abs(samples[i].y - (abs(x) - .5f)) < .03f))
            throw std::runtime_error("Bordure ou terre-plein discontinu");
    }
    std::cout << "256 positions vérifiées sur une bordure et un terre-plein de 1 m\n";
}
// Reference implementation of the original CPU field. Check every texel on
// both sides of a recenter, including overlap, height and texture borders.
static void checkLamps(PerthRenderer &city) {
    city.paris = true;
    for (F eye : {F(2848, 17, -866), F(2960, 17, -866), F(-248, 83, -66)}) {
        if (!city.illuminate(eye) || city.illuminate(eye))
            throw std::runtime_error("Recentrage des lampadaires");
        constexpr int size = 1024;
        std::vector<F2> reference(size * size, F2(0)), actual(size * size);
        for (F point : perthMap(true).metro.lampPositions) {
            F2 p = (F2(point.x, point.z) - city.lampOrigin) * 2.f + 511.5f;
            for (int j = max(0, int(p.y) - 24); j <= min(size - 1, int(p.y) + 24); ++j)
                for (int i = max(0, int(p.x) - 24); i <= min(size - 1, int(p.x) + 24); ++i) {
                    F2 q = F2(i, j) - p;
                    float d2 = .25f * glm::dot(q, q);
                    float power = (1.f - d2 / 144.f) / (1.f + .082f * d2);
                    auto &v = reference[j * size + i];
                    if (power > v.x)
                        v = F2(power, power * point.y);
                }
        }
        bindTexture(city.lamps, 5);
        glGetTexImage(GL_TEXTURE_2D, 0, GL_RG, GL_FLOAT, actual.data());
        int lit = 0;
        for (size_t i = 0; i < actual.size(); ++i) {
            lit += reference[i].x > 0;
            for (int k = 0; k < 2; ++k)
                if (!std::isfinite(actual[i][k]) ||
                    abs(actual[i][k] - reference[i][k]) > .0011f * abs(reference[i][k]) + .00001f)
                    throw std::runtime_error("Lampadaire incorrect au texel " + std::to_string(i));
        }
        if (!lit || glGetError() != GL_NO_ERROR)
            throw std::runtime_error("Texture des lampadaires absente");
        std::cout << lit << " texels éclairés, intensités et hauteurs vérifiées\n";
    }
}
// Compare the entire toroidal atlas, including its seams and mipmaps, after
// alternating cardinal/diagonal moves, a teleport and a return from Eco.
static void checkTiles() {
    CitySurfaces staged, reference;
    staged.init(true);
    reference.init(true);
    reference.copySupported = false;
    int total = 0;
    auto compare = [&](GLuint actual, GLuint expected, bool mips) {
        for (int level = 0, side = 2048; side; ++level, side >>= 1) {
            std::vector<uint8_t> a(side * side * 4), b(a.size());
            bindTexture(actual);
            glGetTexImage(GL_TEXTURE_2D, level, GL_RGBA, GL_UNSIGNED_BYTE, a.data());
            bindTexture(expected);
            glGetTexImage(GL_TEXTURE_2D, level, GL_RGBA, GL_UNSIGNED_BYTE, b.data());
            if (glGetError() != GL_NO_ERROR || a != b)
                throw std::runtime_error("Dalles GPU différentes au niveau " + std::to_string(level));
            if (!mips)
                break;
        }
    };
    for (auto eye : {F(0), F(256, 0, 0), F(512, 0, 256), F(256, 0, 512), F(0, 0, 256), F(2600, 0, -1030),
                     F(-2048, 0, 3840), F(-1792, 0, 3584)}) {
        for (auto *cache : {&staged, &reference})
            cache->update(eye, true, true);
        if (staged.hits != reference.hits || staged.misses != reference.misses ||
            staged.copies != (staged.copySupported ? staged.hits : 0) || reference.copies)
            throw std::runtime_error("Comptage des dalles incohérent");
        total += staged.copies;
        compare(staged.roads, reference.roads, false);
        compare(staged.aerial, reference.aerial, true);
        for (auto *cache : {&staged, &reference}) {
            for (int i = 0; i < 56; ++i)
                cache->update(eye, true, true);
            if (eye.x == 2600) {
                cache->clearMargin();
                if (cache->warming || cache->roadReserve || cache->airReserve)
                    throw std::runtime_error("Réserve des dalles non libérée");
            }
        }
    }
    if (staged.copySupported && total == 0)
        throw std::runtime_error("Aucune copie entre textures");
    std::cout << total << " dalles copiées, atlas et pyramides de textures identiques\n";
}
int main(int argc, char **argv) {
    std::string mode = argc > 1 ? argv[1] : "tour";
    int w = argc > 2 ? std::clamp(std::atoi(argv[2]), 480, 2560) : 960, h = w * 9 / 16;
    int quality = argc > 3 ? std::clamp(std::atoi(argv[3]), 0, 2) : 2;
    std::filesystem::create_directories("captures");
    Offscreen off;
    off.init(w, h);
    if (mode == "temporal") {
        checkTemporal();
        return 0;
    }
    if (mode == "roadmask") {
        checkRoads();
        return 0;
    }
    if (mode == "tiles") {
        checkTiles();
        return 0;
    }
    Session g;
    g.init();
    g.r.profile(quality, 100);
    g.reset(true, false, -1, true, true);
    g.camera = 1;
    g.hud = false;
    g.f.grounded = false;
    g.f.started = true;
    auto shot = [&](const std::string &name, double t = 5.) {
        g.timer = g.f.flying = t;
        g.draw(w, h);
        capture(w, h, "captures/" + name + ".png");
        if (glGetError() != GL_NO_ERROR)
            throw std::runtime_error("OpenGL / " + name);
        std::cout << name << std::endl;
    };
    auto view = [&](V eye, V target, int light = 1) {
        g.r.cityLight = light;
        V front = glm::normalize(target - eye);
        g.f.a.p = eye;
        g.f.a.q = glm::angleAxis(atan2(-front.x, -front.z), up) * glm::angleAxis(asin(front.y) - .113, right);
    };
    if (mode == "poursuite") {
        // West of the Panthéon, Sport, chase view, 76.5 m above the Seine.
        // Freeze traffic, sunlight and rotors while moving two cm per frame.
        g.f.mode = SPORT;
        g.camera = 0;
        g.f.a.rpm = 9726;
        g.f.a.v = V(0);
        const V axis(.94712918, 0, .32085249), normal(.32085249, 0, -.94712918);
        V front = axis * cos(.598) + normal * sin(.598);
        g.f.a.q = glm::angleAxis(atan2(-front.x, -front.z), up);
        for (int i = 0; i < 6; ++i) {
            g.f.a.p = V(3961.52, 76.5, 1226.88) + (.02 * (std::min(i, 4) - 2)) * glm::cross(front, up);
            shot("poursuite-" + (i == 5 ? std::string("hold") : std::to_string(i)));
            if (quality == 2 && g.r.temporal.enabled && g.r.temporal.reuse != (i != 0))
                throw std::runtime_error("Historique de la caméra poursuite");
        }
        g.camera = 1;
        g.draw(w, h);
        if (g.r.temporal.reuse)
            throw std::runtime_error("Transition poursuite vers FPV");
        return 0;
    }
    if (mode == "relief" || mode == "vie") {
        std::ifstream cameras(argc > 4 ? argv[4] : "docs/v18/cameras.txt");
        std::string name;
        unsigned count = 0;
        while (cameras >> name) {
            V eye, target;
            int light;
            if (!(cameras >> light >> eye.x >> eye.y >> eye.z >> target.x >> target.y >> target.z) ||
                name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") != std::string::npos ||
                light < 0 || light > 2 || !(glm::length(eye - target) > 0.01))
                throw std::runtime_error("Caméra de contrôle invalide");
            view(eye, target, light);
            if (mode == "vie") {
                double begin, step;
                int preset, frames;
                if (!(cameras >> preset >> begin >> frames >> step) || preset < 0 || preset > 3 ||
                    frames < 1 || frames > 300 || !(begin >= 0. && begin < 36000.) ||
                    !(step >= 0. && step <= 180.))
                    throw std::runtime_error("Météo ou durée de prise de vue incorrecte");
                for (int i = 0; i < 4 && g.r.weather != preset; ++i)
                    g.key(SDLK_F5);
                if (g.r.weather != preset)
                    throw std::runtime_error("Sélection de la météo");
                g.r.temporal.invalidate();
                g.noteUntil = 0.;
                for (int i = 0; i < frames; ++i) {
                    const double time = begin + i * step;
                    shot("vie-" + name + "-" + std::to_string(i), time);
                    const auto &data = g.r.animation.worker->result;
                    if ((glm::length(parisForecast(preset, time)) > 0) != !data.drops.empty())
                        throw std::runtime_error("Précipitations incohérentes");
                }
            } else
                shot("relief-" + name);
            ++count;
        }
        if (!count || !cameras.eof())
            throw std::runtime_error("Liste de caméras absente ou illisible");
        return 0;
    }
    if (mode == "monuments") {
        // First 33 shots use the order of the resident IKP2 cells. Follow
        // with close-ups that expose wall depth, glass and vault details.
        const auto inspect = [&](const char *id, V eye, V target) {
            view(eye, target);
            shot(std::string("monument-") + id);
        };
        inspect("00", {4500, 42, -352}, {4590, 26, -373});
        inspect("01", {2172, 49, -2039}, {2148, 41, -2129});
        inspect("02", {4858, 29, 965}, {4929, 20, 924});
        inspect("03", {5798, 50, 518}, {5892, 25, 588});
        inspect("04", {2172, 35, -645}, {2114, 19, -548});
        inspect("05", {-11, 60, -468}, {-144, 40, -621});
        inspect("06", {-364, 56, -2391}, {-447, 32, -2502});
        inspect("07", {3444, 54, 1103}, {3462, 32, 975});
        inspect("08", {456, 61, -1842}, {392, 56, -1881});
        inspect("09", {4058, 32, -14}, {4036, 30, 65});
        inspect("10", {1788, 87, -956}, {1649, 32, -1022});
        inspect("11", {4474, 53, 130}, {4571, 29, 78});
        inspect("12", {3467, 46, -112}, {3462, 29, -25});
        inspect("13", {1700, 68, 338}, {1658, 58, 213});
        inspect("14", {3284, 50, -480}, {3391, 23, -429});
        inspect("15", {2578, 53, -1375}, {2547, 25, -1445});
        inspect("16", {2740, 52, -477}, {2687, 26, -324});
        inspect("17", {4265, 62, 446}, {4376, 42, 469});
        inspect("18", {3109, 43, -1524}, {3076, 35, -1650});
        inspect("19", {4002, 70, 1156}, {4110, 67, 1217});
        inspect("20", {1738, 46, -1001}, {1846, 33, -1006});
        inspect("21", {1640, 23, -723}, {1740, 15, -743});
        inspect("22", {-113, 19, 63}, {-173, 11, 127});
        inspect("23", {2105, 18, -779}, {2184, 7, -709});
        inspect("24", {229, 15, -377}, {155, 7, -320});
        inspect("25", {3726, 16, -113}, {3820, 7, -85});
        inspect("26", {3908, 143, -3139}, {3923, 121, -3298});
        inspect("27", {202, 108, -410}, {337, 126, -156});
        inspect("28", {2334, 20, -909}, {2298, 20, -941});
        inspect("29", {769, 16, -740}, {875, 9, -727});
        inspect("30", {-1016, 22, 1196}, {-1063, 8, 1121});
        inspect("31", {2845, 15, -385}, {2937, 7, -341});
        inspect("32", {2174, 156, 1525}, {2338, 135, 1657});
        inspect("rose", {4313, 36, 420}, {4341, 37, 434});
        inspect("arc", {403, 44, -1876}, {392, 58, -1881});
        inspect("orsay", {2674, 35, -403}, {2659, 34, -379});
        inspect("opera", {3108, 30, -1550}, {3097, 27, -1597});
        inspect("dome", {1699, 90, 255}, {1657, 84, 216});
        inspect("grand", {1662, 149, -849}, {1660, 35, -1020});
        inspect("petit", {1966, 96, -1027}, {1846, 20, -1006});
        inspect("pompidou", {4522, 103, -277}, {4590, 33, -373});
        inspect("eiffel", {345, 45, -231}, {337, 56, -156});
        inspect("sacre", {3997, 150, -3245}, {3923, 129, -3298});
        inspect("pont", {1744, 17, -626}, {1737, 20, -680});
        inspect("louvre", {3428, 34, -413}, {3490, 32, -392});
        inspect("ima", {4886, 26, 945}, {4911, 23, 917});
        inspect("garnier", {3102, 27, -1565}, {3099, 28, -1596});
        inspect("tours", {4291, 67, 402}, {4340, 61, 434});
    } else if (mode == "acro") {
        g.page = Page::Pause;
        g.key(SDLK_K);
        g.key(SDLK_TAB);
        if (g.page != Page::Config || !g.acroTab)
            throw std::runtime_error("Réglages Acro inaccessibles");
        auto &p = g.radio.acro();
        p.tilt = 25;
        p.fov = 90;
        p.expo[0] = 45;
        p.rate[0] = 640;
        auto captureMenu = [&](int row, const char *name) {
            g.acroRow = row;
            g.draw(w, h);
            capture(w, h, "captures/" + std::string(name) + ".png");
            if (glGetError() != GL_NO_ERROR)
                throw std::runtime_error(name);
        };
        captureMenu(0, "acro-camera");
        captureMenu(3, "acro-courbe");
        captureMenu(8, "acro-gaz");
    } else if (mode == "lamps") {
        checkLamps(g.r.parisCity);
    } else if (mode == "rush") {
        g.startRivoli();
        auto captureRace = [&](const char *name) {
            g.draw(w, h);
            capture(w, h, "captures/" + std::string(name) + ".png");
            if (glGetError() != GL_NO_ERROR)
                throw std::runtime_error(name);
        };
        g.saved = true; // keep the test flight out of the pilot's Blackbox
        captureRace("rush-start");
        for (int i = 0; i < 600 && g.page == Page::Fly; ++i) {
            double err = Rivoli::height[g.f.rush.next] - g.f.a.p.y;
            g.u = {clamp(.24 * err - .074 * g.f.a.v.y, -.32, .32), 0, 0, 1};
            g.tick(1. / 60., false);
            if (i == 259)
                captureRace("rush-second");
        }
        if (g.page != Page::Result || !g.f.done)
            throw std::runtime_error("Rivoli / vol incomplet");
        g.saved = false;
        captureRace("rush-finish");
    } else if (mode == "transition" || mode == "reserve") {
        view(seineLap(2 * pi), ienaPier);
        shot("iena-cut");
        auto &cache = g.r.parisCity.surfaces;
        auto &metro = g.r.parisCity.metro;
        if (quality == 2) {
            for (int i = 0; i < 56; ++i)
                cache.update(g.r.cam.eye, true, true);
        }
        bool warm = mode == "reserve" && quality == 2;
        if (warm) {
            // Exercise the real moving upload queue for a simulated 20 s lap.
            // No frame times are inferred from this offscreen regression test.
            for (int i = 0; i < 1200; ++i) {
                metro.stream(F(seineLap(2 * pi * i / 1200.)), quality);
                if (metro.uploaded > 3 || metro.standbyBytes > metro.standbyLimit ||
                    (metro.warmed && metro.uploaded != metro.warmed))
                    throw std::runtime_error("Budget de préchargement dépassé");
            }
        }
        view({-248, 83, -66}, eiffel + 85. * up);
        shot("eiffel-cut");
        auto s = g.r.streamStats;
        std::cout << s.blocks << " blocs transférés, " << s.reused << " réutilisés, " << s.ready
                  << " dalles prêtes, " << s.tileCopies << " copies GPU, " << s.decoded << " synchrones\n";
        if (quality == 2 && (!s.ready || s.decoded))
            throw std::runtime_error("Dalles manquantes à la transition");
        if (quality == 2 && cache.copySupported && s.tileCopies != s.ready)
            throw std::runtime_error("Transfert tardif des dalles");
        if (warm && (!s.reused || s.blocks > 3))
            throw std::runtime_error("Réserve insuffisante au changement de vue");
        const auto &blocks = perthMap(true).metro.blocks;
        size_t bytes = 0;
        for (unsigned i = 0; i < blocks.size(); ++i) {
            const auto &batch = metro.buffers[i];
            bool active = std::binary_search(metro.active.begin(), metro.active.end(), i);
            if (active != (batch.vao != 0 && !batch.standby))
                throw std::runtime_error("Bloc de réserve rendu avant son activation");
            if (batch.standby)
                bytes += batch.bytes();
            if (!active &&
                blocks[i].distance2(g.r.cam.eye) <= sq(metro.reach(blocks[i].layer, g.r.cam.eye.y)))
                throw std::runtime_error("Bloc visible absent");
        }
        if (bytes != metro.standbyBytes || bytes > metro.standbyLimit)
            throw std::runtime_error("Comptage des blocs de réserve incorrect");
        if (warm) {
            metro.stream(g.r.cam.eye, 1);
            if (metro.standbyBytes || !metro.aheadQueue.empty() || !metro.retiring.empty())
                throw std::runtime_error("Réserve conservée en profil Équilibré");
        }
    } else if (mode == "tour") {
        for (unsigned i = 0; i < parisSites.size(); ++i) {
            g.f.launchParis(i);
            g.f.started = true;
            g.f.grounded = false;
            auto p = g.f.a.p;
            auto target = parisSites[i].target;
            double lift = i < 16 ? 25. : 9.;
            if (i == 5)
                view({1673, 83, 21}, {1659, 40, 179});
            else if (i == 14)
                view({3918, 151, -3150}, {3923, 122, -3298});
            else
                view(p + lift * up, target + up * std::max(0., p.y * .45 - target.y + 7.));
            shot(fmt("site-%02u", i + 1));
        }
    } else if (mode == "roofs") {
        // Fixed poses on the same vertical line, 3/30/100 m above Rivoli.
        view({2848, 9.57, -865}, {2813, 17, -897});
        shot("rivoli-03");
        view({2848, 36.57, -865}, {2813, 27, -897});
        shot("rivoli-30");
        view({2848, 106.57, -865}, {2865, 24, -983});
        shot("rivoli-100");
        view({3745, 57, -434}, {3691, 25, -510});
        shot("louvre-ouest");
        view({4128, 54, -223}, {4196, 24, -196}, 2);
        shot("chatelet-bleu");
        view({2912, 55, -945}, {3240, 32, -640});
        shot("tuileries");
        view({2882, 32, -1122}, {2908.925, 26, -1158.165});
        shot("vendome");
    } else if (mode == "stability" || mode == "roads") {
        // Fine lateral translations at a fixed orientation. An identical
        // repeated pose is the control for time-independent flicker.
        auto probe = [&](const std::string &tag, V origin, V target, int light = 1) {
            V side = glm::normalize(glm::cross(target - origin, up));
            for (int i = 0; i < 5; ++i) {
                V off = (i - 2) * .02 * side;
                view(origin + off, target + off, light);
                shot(tag + "-" + std::to_string(i));
            }
            shot(tag + "-hold");
        };
        if (mode == "roads") {
            probe("iena-road", {118, 16, -381}, {55, 6, -451});
            probe("rivoli-wet", {2909, 11.6, -838}, {2834, 5, -876}, 2);
            probe("louvre-road", {3745, 24, -434}, {3758, 7, -492});
            probe("chatelet-road", {4128, 20, -223}, {4169, 9, -202});
            g.reset(true, false, -1, true);
            g.camera = 1;
            g.hud = g.f.grounded = false;
            g.f.started = true;
            probe("perth-road", {862, 8, -456.7}, {815, 0, -475});
            probe("perth-wet", {862, 8, -456.7}, {815, 0, -475}, 2);
            return 0;
        }
        probe("rivoli", {2848, 17, -866}, {2813, 17, -897});
        probe("chatelet", {4163, 18, -209}, {4196, 21, -196});
        probe("louvre", {3127, 54, -585}, {3374, 19, -436});
        probe("seine", {-58, 46, -101}, {262, 97, -228});
        probe("toits", {513, 66, 182}, {249, 97, -181});
    } else if (mode == "details" || mode == "bridge") {
        view({3723, 32, -8}, {3771, 8, 9});
        shot("dauphine");
        if (mode == "bridge")
            return 0;
        view({1673, 83, 21}, {1659, 40, 179});
        shot("invalides");
        view({3109, 30, -1553}, {3099, 18, -1593});
        shot("garnier");
        view({3923, 105, -3229}, {3926, 102, -3255});
        shot("montmartre");
        view({4606.8, 20, -1368.2}, {4616.8, 20, -1402.2});
        shot("saint-denis");
        view({2318, 19, -824}, {2305, 11, -803});
        shot("guerite");
    } else if (mode == "grenelle") {
        // Two hovering FPV views, then the same crossing at blue hour.
        g.f.select(SPORT);
        g.f.a.p = {-519.552, 33.854, 753.788};
        g.f.a.q = glm::normalize(Q(-.4743357, -.0028464, .8803312, -.0038073));
        shot("nikko", 102.24);
        g.f.a.p = {-721.987, 32.788, 687.176};
        g.f.a.q = glm::normalize(Q(-.4434098, -.0050889, .8963016, -.0023075));
        shot("grenelle", 134.2);
        g.r.cityLight = 2;
        shot("grenelle-bleu", 134.2);
        view({-570, 60, 675}, {-456, 54, 733});
        shot("totem", 100.);
        view({-585, 11., 863}, {-542, 14., 902});
        shot("linois", 135.);
        view({-537, 120., 730}, {-544, 22., 900});
        shot("dalle", 95.);
    } else if (mode == "landmarks" || mode == "water") {
        // Representative FPV position on the right bank of the Seine.
        g.f.a.p = {140.703, 30.438, -437.11};
        g.f.a.q = glm::normalize(Q(.665116929, -.008446564, .746691239, .000565864));
        shot("varsovie");
        view({90, 37, -387}, {-48, 16, -536});
        shot("canons");
        view({23, 15, -468}, {-49, 16, -537});
        shot("gerbes", 4.);
        shot("gerbes-2", 4.25);
        view({58, 29, -437}, {-63, 18, -552}, 2);
        shot("bleu");
        view({-84, 53, -555}, {337, 116, -156});
        shot("chaillot");
        if (mode == "landmarks") {
            view({2374, 45, -854}, {2284, 17, -955});
            shot("concorde");
            view({2848, 17, -866}, {2813, 17, -897});
            shot("rivoli");
            view({3318, 15, -468}, {3374, 18, -435}, 2);
            shot("pyramide");
        }
    } else
        throw std::runtime_error("tour | landmarks | details | bridge | water | stability | roads | roadmask | temporal | poursuite | vie "
                                 "| grenelle | roofs | rush | transition | reserve | lamps | tiles | acro");
}
