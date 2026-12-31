#pragma once
#include <span>
#include "train_route.hpp"
#include "gpu/seine_pass.hpp"

// A matched camera path, independent of flight physics. Some views are beyond
// 0.67's playable area. Never relax the real pilot's boundary to obtain them.
namespace ik::gpu::est_inspection {
using Memory = facade_benchmark::FlightMemory;
constexpr int frames = 96, warm = 32, samples = 6;
struct Sweep {
    const char *key;
    V eye, look, step;
    double fov;
};
inline const Sweep shots[] = {
    {"iena", seine_pass::arch - 24. * upstream + up, seine_pass::arch + 5. * upstream + 3.2 * up,
     .13 * upstream, 79.},
    {"bastille", {5756, 23, 477}, {5814, 17, 486}, {.105, .009, .026}, 75.},
    {"jonction", {6144, 67, -1024}, {6218, 24, -1100}, {.154, -.016, -.104}, 73.},
    {"belleville", {7050, 147, -1770}, {7130, 87, -1970}, {.092, -.011, -.143}, 73.},
    {"parc", {6970, 126, -1540}, {6550, 20, -1350}, {-.14, .021, .051}, 71.},
    {"gambetta", {7978, 75, -834}, {7928, 64, -810}, {-.105, .011, .044}, 79.},
    {"lachaise", {7610, 102, -470}, {7480, 38, -222}, {-.069, -.012, .133}, 74.},
    {"blum", {6580, 49, -47}, {6632, 14, -52}, {.095, -.012, -.021}, 73.},
    {"nation", {7672, 43, 1002}, {7754, 26, 1019}, {.147, -.013, .031}, 77.},
    {"lyon", {6020, 49, 1280}, {6145, 25, 1370}, {.121, -.026, .085}, 71.},
    {"quai", {6144, 51, 1710}, {6170, 9, 1935}, {.153, -.01, .063}, 75.},
    {"montgallet", {7326, 27, 1432}, {7281, 21, 1460}, {-.069, .006, .043}, 82.},
    {"reuilly", {7163, 43, 1689}, {7086, 13, 1658}, {-.095, .014, -.052}, 79.},
    {"sud", {7640, 76, 1810}, {7550, 18, 1680}, {-.129, -.011, -.093}, 71.},
};
inline const Sweep eleven[] = {
    {"ambroise", {6248,38,-395}, {6298,40,-427}, {.064,.008,-.041}, 71.},
    {"portail", {6266,16,-413}, {6290,18,-422}, {.041,.005,-.015}, 71.},
    {"joseph", {6207,53,-1341}, {6168,46.6,-1321}, {-.051,-.017,.03}, 74.},
    {"marguerite", {6655,33,507}, {6694,21,496}, {.052,-.015,-.019}, 67.},
    {"mairie", {6588.5,14.3,-114.42}, {6576,23.5,-131.6}, {-.017,.006,-.018}, 83.},
    {"blum", {6664,66,-16}, {6611,10,-79}, {-.082,-.024,-.104}, 64.},
    {"fevrier", {6996,25,291}, {7000,10,309}, {.034,-.012,.03}, 74.},
    {"bataclan", {5958.6,24.6,-658.01}, {5948.4,19.55,-646.8}, {-.012,.003,.014}, 80.},
    {"cirque", {5652,15,-667}, {5698,19,-677}, {.054,.006,-.013}, 64.},
    {"lanterne", {5667,49,-634}, {5699,23,-681}, {.049,-.016,-.073}, 62.},
    {"oberkampf", {6471,22.94,-945.53}, {6495,21.4,-954}, {.065,.002,-.024}, 72.},
    {"roquette", {6008,11.3,313.82}, {6039,10,297}, {.071,.003,-.039}, 72.},
    {"voltaire", {6413,16.3,-241.26}, {6448,13.4,-209}, {.084,.006,.078}, 71.},
    {"antoine", {6199,11.6,621}, {6226,9.4,630}, {.066,.009,.022}, 72.},
    {"lenoir", {5877,27,-869}, {5914,13,-794}, {.069,-.021,.137}, 67.},
    {"charonne", {7060,20,274}, {7098,17,261}, {.073,.004,-.026}, 71.},
    {"charbon", {6452.3,21.5,-934.5}, {6459.1,20.0,-946.2}, {.026,.004,-.043}, 69.},
};
inline const Sweep barbes[] = {
    {"barbes", {4437,66,-2928}, {4473,42,-2962}, {0.016,0.001,-0.002}, 76.},
    {"quai", {4426,42.15,-2951.56}, {4447,41.4,-2957.7}, {0.016,0.001,-0.002}, 76.},
    {"cabine", {4518,42,-2962}, {4506,41,-2964}, {0.016,0.001,-0.002}, 76.},
    {"rochechouart", {4382,46,-2935}, {4436,41,-2957}, {0.016,0.001,-0.002}, 76.},
    {"tablier", {4584,34,-2970}, {4622,35,-2978}, {0.016,0.001,-0.002}, 76.},
    {"nord", {4854,67,-2950}, {4897,37,-3003}, {0.016,0.001,-0.002}, 76.},
    {"croisement", {4910,47,-2990}, {4882,38,-3002}, {0.016,0.001,-0.002}, 76.},
    {"chapelle", {5150,61,-2983}, {5198,37,-3023}, {0.016,0.001,-0.002}, 76.},
    {"quaiest", {5165,36,-3017.6}, {5201,36,-3021}, {0.016,0.001,-0.002}, 76.},
    {"est", {5293,52,-3000}, {5334,35,-3020}, {0.016,0.001,-0.002}, 76.},
    {"commerces", {4207.21,27.88,-4289.44}, {4195.91,26.31,-4288.27}, {0.016,0.001,-0.002}, 76.},
    {"tram", {4054,29,-4543}, {4084,25.9,-4547.49}, {0.016,0.001,-0.002}, 76.},
    {"abri", {4074,26.9,-4546}, {4079,26,-4553.5}, {0.016,0.001,-0.002}, 76.},
    {"ney", {4058,32,-4497}, {4076,26,-4497}, {0.033,0.001,-0.012}, 76.},
    {"limite", {4056,71,-4517}, {4021,54,-4694}, {0.033,0.001,-0.012}, 76.},
    {"porte", {4117,68,-4461}, {4059,23,-4492}, {0.033,0.001,-0.012}, 76.},
    {"boulevard", {4112.823,29.7,-4389.901}, {4124.564,26.6,-4368.969}, {0.022,0,0.038}, 76.},
};
inline const Sweep ornano[] = {
    {"porte", {4117,68,-4461}, {4059,23,-4492}, {0.033,0.001,-0.012}, 76.},
    {"ornano", {4086.7,28.7,-4470.8}, {4088.6,25.3,-4459.1}, {0.033,0.001,-0.012}, 76.},
    {"ney", {4058,32,-4497}, {4076,26,-4497}, {0.033,0.001,-0.012}, 76.},
    {"simplon", {4263.6,29.3,-4098.7}, {4263.5,26.8,-4088.5}, {0.033,0.001,-0.012}, 76.},
    {"dijon", {4242,66,-4096}, {4288,24,-4090}, {0.033,0.001,-0.012}, 76.},
    {"kahn", {4131,47,-4338}, {4162,24.5,-4304}, {0.033,0.001,-0.012}, 76.},
    {"montmartre", {3514,55,-4552}, {3583,22,-4528}, {0.033,0.001,-0.012}, 76.},
    {"jardins", {3871,63,-4432}, {3833,21,-4476}, {0.033,0.001,-0.012}, 76.},
    {"butte", {4080,89,-4472}, {4015,40,-3790}, {0.033,0.001,-0.012}, 76.},
    {"limite", {4056,71,-4517}, {4021,54,-4694}, {0.033,0.001,-0.012}, 76.},
    {"boulevard", {4112.823,29.7,-4389.901}, {4124.564,26.6,-4368.969}, {0.022,0,0.038}, 76.},
    {"poteau", {3706.93,32.5,-4259.063}, {3691.123,29.4,-4277.123}, {-0.029,0,-0.033}, 76.},
    {"belliard", {3420.127,31.5,-4377.313}, {3443.728,28.4,-4381.672}, {0.043,0,-0.008}, 76.},
    {"championnet", {3819.999,32.8,-4297.791}, {3843.998,29.7,-4297.962}, {0.044,0,-0.0}, 76.},
    {"cenis", {4127.006,30.7,-4198.358}, {4118.864,27.6,-4175.782}, {-0.015,0,0.041}, 76.},
    {"damremont", {3504.049,33.7,-4190.469}, {3493.424,30.6,-4168.95}, {-0.019,0,0.039}, 76.},
    {"poissonniers", {4648.875,24.9,-4389.659}, {4646.9,21.8,-4413.578}, {-0.004,0,-0.044}, 76.},
};
inline const Sweep north[] = {
    {"joffrin", {4093,72,-3941}, {4049,32,-3937}, {-.061,.006,-.031}, 77.},
    {"mairie", {4055,41,-3949.5}, {4044.38,44,-3918.37}, {-.021,.005,.038}, 77.},
    {"horloge", {4051,53,-3934}, {4043.2,54.8,-3915.1}, {.03,.006,.02}, 68.},
    {"metro", {4043,33.2,-3943}, {4050.66,34,-3940.35}, {.024,.002,.006}, 78.},
    {"escalier", {4062.8,33.6,-3934.4}, {4056.36,33.3,-3937.96}, {-.019,.001,-.012}, 77.},
    {"manege", {4071,36,-3938}, {4062.7,33.8,-3946.53}, {-.018,.002,.016}, 75.},
    {"eglise", {4050.2,38,-3934}, {4061.42,40.5,-3961.28}, {.03,.008,-.032}, 74.},
    {"clocher", {4114,63,-4019}, {4088.82,56,-4030.84}, {-.038,.007,.029}, 71.},
    {"nef", {4031,62,-3936}, {4070,43,-3985}, {.056,.002,.025}, 78.},
    {"sortie", {4012.15,36.16,-3929.96}, {4006.44,31.2,-3930.59}, {.016,-.001,.018}, 76.},
    {"poteau", {3952.32,34.64,-3991.47}, {3936.24,32.88,-4004.98}, {-.032,-.002,-.027}, 76.},
    {"ordener", {3871.04,36.4,-3968.26}, {3850.52,35.04,-3972.76}, {-.05,-.001,-.012}, 74.},
    {"duhesme", {3881.38,35.16,-4005.40}, {3895.77,32.96,-4020.70}, {.025,-.002,-.028}, 74.},
    {"hermel", {3993.68,56.05,-3623.57}, {3989.90,55.63,-3602.91}, {-.008,.005,.041}, 75.},
    {"cenis", {3931.27,56.99,-3653.11}, {3921.89,57.20,-3634.33}, {-.02,.004,.041}, 73.},
    {"caulaincourt", {3900.54,59.17,-3630.64}, {3879.57,58.05,-3629.60}, {-.048,-.001,.002}, 75.},
    {"damremont", {3323.29,42.53,-3807.07}, {3315.81,41.45,-3787.45}, {-.015,.002,.042}, 75.},
};
inline const Sweep twenty[] = {
    {"gambetta", {7943,68,-827}, {7996,69,-846}, {.042,.002,-.016}, 75.},
    {"mairie", {7978,69,-838}, {8009,72,-852}, {.035,.01,-.019}, 80.},
    {"fontaine", {7962,62.9,-838}, {7972,62.45,-831}, {.014,.001,.025}, 78.},
    {"croix", {7068,51,-1213}, {7130,65,-1236}, {.066,.009,-.023}, 80.},
    {"perron", {7092,38,-1222}, {7124,45,-1234}, {.036,.009,-.014}, 76.},
    {"fleche", {7109,87,-1256}, {7130,84,-1236}, {.022,-.007,.036}, 70.},
    {"lachaise", {7281,32,-284.1}, {7296.08,32.45,-291.98}, {.037,.002,-.019}, 80.},
    {"allee", {7340,49,-309}, {7400,36,-348}, {.06,.001,-.034}, 74.},
    {"chapelle", {7536,74,-414}, {7553,63,-424}, {.042,.005,-.024}, 72.},
    {"crematorium", {7805,91,-517}, {7787,78,-556}, {-.024,-.009,-.047}, 74.},
    {"denoyez", {6490.35,31.7,-1655.88}, {6497.8,30.28,-1633.7}, {.017,0,.048}, 76.},
    {"menilmontant", {6998.02,34.93,-1135.97}, {7017.79,34.22,-1143.04}, {.046,.002,-.018}, 72.},
    {"pyrenees", {7848.25,71.21,-1076.23}, {7857.60,69.06,-1057.43}, {.022,-.001,.046}, 72.},
    {"avenue", {7820.16,63.42,-841.28}, {7841.13,62.02,-840.04}, {.055,.004,.003}, 72.},
    {"boulevard", {6876.82,30.79,-1032.10}, {6870.58,29.05,-1052.16}, {-.013,0.,-.042}, 76.},
    {"bagnolet", {7984.30,41.41,16.59}, {7995.14,40.39,19.83}, {.029,0,.009}, 76.},
    {"vignoles", {7873.73,33.95,484.19}, {7892.98,32.98,475.81}, {.042,.002,-.019}, 74.},
};
inline const Sweep twelve[] = {
    {"lyon", {6022,46,1295}, {6104,31,1374}, {.08,-.012,.067}, 70.},
    {"beffroi", {6052,53,1379}, {6078.3,51.9,1401.69}, {.035,-.005,-.037}, 68.},
    {"parvis", {6065,16,1334}, {6106,24,1369}, {.047,.005,.043}, 80.},
    {"verriere", {6305,104,1550}, {6180,23,1447}, {-.086,-.021,-.074}, 68.},
    {"trains", {6355,39,1580}, {6252,19,1498}, {-.092,-.008,-.072}, 61.},
    {"antoine", {6184.25,12.95,971.22}, {6178.5,14.55,964}, {.014,0.,-.026}, 90.},
    {"beauvau", {6476,19,958}, {6446,13,925}, {-.063,-.016,-.029}, 68.},
    {"aligre", {6495.67,12.78,870.41}, {6483.50,10.87,892.25}, {-0.037,0.,0.066}, 73.},
    {"viaduc", {6281,11.45,1115}, {6301,12,1116}, {.040,0.,.026}, 72.},
    {"promenade", {6380,19.65,1175.5}, {6425,18.1,1209}, {.059,.002,.044}, 68.},
    {"cremieux", {5891.97,8.89,1191.31}, {5910.46,8.64,1174.48}, {0.055,0.,-0.050}, 72.},
    {"montgallet", {7144.91,16.98,1556.20}, {7165.54,16.34,1542.09}, {0.062,0.,-0.042}, 72.},
    {"charenton", {6737.13,12.77,1364.60}, {6713.61,10.87,1356.14}, {-0.071,0.,-0.025}, 72.},
    {"reuilly", {7306.10,22.55,1405.90}, {7321.50,21.14,1425.59}, {0.046,0.,0.059}, 72.},
    {"crozatier", {6810.36,12.70,1337.09}, {6798.80,10.80,1314.92}, {-0.035,0.,-0.067}, 72.},
    {"daumesnil", {6532.52,12.75,1318.76}, {6552.50,10.75,1333.78}, {0.060,0.,0.045}, 72.},
    {"diderot", {6098,11.5,1281}, {6085,9.3,1263}, {-0.068,0.,0.019}, 72.},
};
// Interior flights have no valid 0.68.1 counterpart. Keep them out of the matched series.
inline const Sweep interiors[] = {
    {"portique", {6104.34428,14.00000,1372.08942}, {6132.01015,14.00000,1395.51295}, {0.04503,0.00000,0.03812}, 68.},
    {"restaurant", {6133.53655,18.00000,1396.80528}, {6114.83823,17.40000,1380.97420}, {-0.04503,0.00000,-0.03812}, 69.},
    {"quais", {6130.31838,16.90000,1394.07104}, {6174.96538,18.30000,1431.87178}, {0.04503,0.00000,0.03812}, 76.},
    {"rame", {6139.10953,14.48000,1418.50845}, {6150.21285,14.35000,1423.96522}, {0.03141,0.00000,0.01544}, 64.},
    {"marche", {6445.29000,10.80000,923.02000}, {6418.90000,10.80000,909.08000}, {-0.03272,0.00000,-0.01728}, 74.},
    {"clocher", {6208.00000,38.50000,966.00000}, {6180.00000,34.00000,954.00000}, {-0.05423,0.00000,-0.02324}, 67.},
    {"place", {6477.00000,12.30000,962.00000}, {6460.00000,11.80000,925.00000}, {-0.01754,0.00000,-0.03816}, 69.},
};
inline constexpr int insideTwelfth = 120;
inline auto circuit(int district) {
    if (district == insideTwelfth) return std::span<const Sweep>(interiors);
    if (district == 218) return std::span<const Sweep>(barbes);
    if (district == 118) return std::span<const Sweep>(ornano);
    if (district == 18) return std::span<const Sweep>(north);
    if (district == 20) return std::span<const Sweep>(twenty);
    if (district == 12) return std::span<const Sweep>(twelve);
    return district == 11 ? std::span<const Sweep>(eleven) : std::span<const Sweep>(shots);
}
inline void checkPoses(std::string_view version, bool print, int district = 0) {
    const auto &map = perthMap(true);
    int issues = 0;
    for (const auto &s : circuit(district)) {
        double nearest = 1.e6;
        int contacts = 0;
        for (int i = -frames / 2 - warm; i < frames / 2; ++i) {
            V eye = s.eye + double(i) * s.step;
            nearest = std::min(nearest, parisBoundary(eye).gap);
            contacts += map.intersects(eye - s.step, eye, V(.26)) ? 1 : 0;
        }
        // The 0.68.3 control photographs surveyed terrain outside its flight limit.
        const bool control = (district == 118 && version == "0.68.4-dev") || version == "0.67.0" || (district == 18 && version == "0.68.3-dev");
        if (contacts || (!control && nearest < 1.)) {
            std::cerr << s.key << " • contacts " << contacts << " • marge " << nearest << " m\n";
            ++issues;
        }
        if (print)
            std::cout << s.key << ' ' << s.eye.x << ' ' << s.eye.y << ' ' << s.eye.z << " • " << nearest
                      << " m\n";
    }
    if (issues)
        throw std::runtime_error(std::to_string(issues) + " survols de Paris Est à corriger");
}

// Extra flight after the two matched sweeps. No mission captures, physics or
// HUD frames are included in the before/after timing or memory samples.
template <class Game> void lastTrain(Game &g, const std::string &stamp, std::string_view version) {
    auto &p = g.pilot;
    auto &d = g.d;
    const auto name = "derniere-rame-" + stamp;
    const auto pics = "captures/" + name + "-";
    const auto out = "runs/" + name;
    auto check = [](bool ok) {
        if (!ok)
            throw std::runtime_error("Dernière rame • contrôle du vol interrompu");
    };
    auto render = [&](const std::string &shot = {}) {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            check(e.type != SDL_EVENT_QUIT && !(e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE));
        check(d.offscreen && !d.window && g.frame(true, shot, true) && !g.maxFps && !g.limiterNs &&
              g.draw.budget.profile == Budget::Extreme110 && g.draw.renderPercent() == 110 &&
              g.draw.reflectionPercent() == 110 && g.draw.activeShadowSide() == 3072 &&
              g.draw.activeExtents() == std::array<unsigned, 4>{2112, 1320, 2112, 1320});
    };
    auto key = [&](SDL_Keycode k) {
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.key = k;
        p.event(e);
    };
    // Keep platform close-ups outside both sets of measured frames.
    const auto car = train::line(true).car(0., 2);
    for (int light : {1, 2}) {
        p.f.actorLight = p.lighting = light;
        for (int phase : {7, 14, 20}) {
            const auto eye = phase == 7 ? car.at(-4.64, 2.45, -8.24) : car.at(-4.47, 2.61, -.52);
            const auto focus = phase == 7 ? car.at(-1.88, 1.99, -4.81) : car.at(-1.85, 2.04, 4.81);
            const auto dir = glm::normalize(focus - eye);
            Pose marker{};
            marker.p = eye;
            marker.rpm = 10800.;
            marker.q = glm::angleAxis(std::atan2(-dir.x, -dir.z), up);
            for (int i = -warm; i < samples; ++i) {
                p.observePose(marker, phase + i / 60.);
                p.eye = F(eye);
                p.dir = F(dir);
                p.vertical = F(up);
                p.fov = 70.f;
                const auto key = std::string(light == 1 ? "jour-" : "bleu-") + std::to_string(phase);
                render(i < 0 ? "" : pics + key + "-" + std::to_string(i) + ".png");
            }
        }
    }
    p.startLastTrain();
    g.showFps = false;
    const auto &m = p.follow.mission;
    for (int i = 0; i < warm; ++i)
        render();
    check(p.follow.waiting && m.elevated && m.visible && p.hud && p.lighting == 2);
    render(pics + "depart.png");
    // PNG compression stalls the queue. Restore the live waiting screen
    // before pressing Enter, then account for every physics tick from zero.
    for (int i = 0; i < warm; ++i)
        render();
    key(SDLK_RETURN);
    check(!p.follow.waiting);
    std::vector<Uint64> times;
    times.reserve(5400);
    requireGPU(SDL_WaitForGPUIdle(d.dev), "Préparation de Dernière rame");
    // Show the last 30 measured frame intervals. Reuse those exact samples
    // during capture, where image compression would otherwise bias the HUD.
    auto counter = [&](size_t i) {
        g.showFps = i >= 30;
        if (g.showFps && i % 30 == 0) {
            Uint64 ns = 0;
            for (size_t j = i - 30; j < i; ++j)
                ns += times[j];
            g.fps = float(30.e9 / double(ns));
        }
    };
    Uint64 previous = SDL_GetTicksNS();
    while (!m.done && times.size() < 5400) {
        p.advanceSticks(train::elevatedInput(p.f), 8);
        render();
        const Uint64 end = SDL_GetTicksNS();
        times.push_back(end - previous);
        counter(times.size());
        previous = end;
    }
    check(m.done && p.paused && !m.interrupted() && m.score.total() >= 90 && m.tracked > 83.);
    check(p.follow.finish(false) && p.follow.reviewable());
    render(pics + "arrivee.png");
    const auto score = m.score.total();
    const auto tracked = m.tracked;
    // Replay the identical sticks for close inspection of consecutive frames.
    key(SDLK_R);
    check(m.elevated && p.follow.waiting && !m.done);
    key(SDLK_RETURN);
    for (int i = 1; i <= int(times.size()); ++i) {
        p.advanceSticks(train::elevatedInput(p.f), 8);
        counter(i - 1);
        int delta = 100;
        for (int at : {240, 1320, 2520, 3980, 4970})
            if (i >= at - warm && i < at + samples)
                delta = i - at;
        if (delta < 0)
            render();
        else if (delta < samples)
            render(pics + std::to_string(i) + ".png");
        else
            p.followFrame(1.6f);
    }
    check(m.done && !m.interrupted() && m.score.total() == score && m.tracked == tracked);
    // Inspect the actual best-flight player at the crossing. Seek with
    // the same controls as the pilot, entirely outside the measured run.
    const auto atRest = p.f.a.p;
    key(SDLK_SPACE);
    check(p.follow.reviewing && !p.paused);
    for (int i = 0; i < 4; ++i)
        key(SDLK_RIGHT);
    for (int i = -120; i < samples; ++i) {
        if (i > -120)
            p.advance(1. / 60.);
        if (i >= -warm)
            render(i >= 0 ? pics + "replay-" + std::to_string(i) + ".png" : "");
    }
    check(p.follow.reviewing && p.f.a.p == atRest && p.renderFlight().a.p != atRest);
    key(SDLK_SPACE);
    check(!p.follow.reviewing && p.paused && m.done && m.score.total() == score && m.tracked == tracked);
    d.verify(true);
    std::ofstream csv(out + ".csv"), report(out + ".txt");
    csv << "frame,ns\n";
    for (size_t i = 0; i < times.size(); ++i)
        csv << i + 1 << ',' << times[i] << '\n';
    report << "Version = " << version << "\nAPI = vulkan\nRenderer = " << d.renderer
           << "\nDriver = " << d.driver << "\nVideo driver = " << d.video
           << "\nPresent = offscreen\nInternal = 2112x1320\nViewport = 1920x1200"
              "\nTAA = 1\nMSAA = 4\nTraffic = 1\nScale = 110\nReflection = 110\nShadow = 3072"
              "\nHUD = 1\nTiming = physics and rendering including Vulkan fence\nPose Hz = 60"
           << "\nFrames = " << times.size() << "\nTracked = " << tracked << "\nScore = " << score << '\n';
    check(csv.flush().good() && report.flush().good());
}

template <class Game> void run(Game &g, const std::string &stamp, Memory &memory, std::string_view version, int district = 0) {
    const int views = int(circuit(district).size()) * 2;
    auto &d = g.d;
    auto &p = g.pilot;
    auto &draw = g.draw;
    if (!d.offscreen || d.window || d.color != SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM || !draw.medium ||
        !draw.taa || draw.samples != SDL_GPU_SAMPLECOUNT_4 || !p.traffic || p.demo || !p.f.paris ||
        d.renderer.find("AMD Radeon 780M Graphics") == std::string::npos ||
        draw.budget.profile != Budget::Extreme110)
        throw std::runtime_error("Paris Est requiert la 780M, Vulkan Extrême 110 % hors écran");
    checkPoses(version, false, district);
    const auto stem = (district == insideTwelfth ? "halles-paris-" : district == 218 ? "barbes-paris-" : district == 118 ? "ornano-paris-" : district == 18 ? "nord-paris-" : district == 20 ? "vingt-paris-" : district == 12 ? "douze-paris-" :
                       district == 11 ? "onze-paris-" : "est-paris-") + stamp;
    const auto out = "runs/" + stem, pics = "captures/" + stem + "-";
    struct Row {
        Uint64 start, duration;
        V eye;
    };
    std::vector<Row> visits;
    visits.reserve(views * frames);
    p.startFree(0, GPS);
    p.f.streetOffset = 0.;
    p.f.actorWeather = p.weather = 0;
    p.f.env.breeze = p.christmas = false;
    p.selectCamera(1);
    p.hud = false;
    int count = 0, index = 0;
    // Timed sweeps first. Readback and compression only on the second pass.
    for (bool photos : {false, true}) {
        index = 0;
        for (int light : {1, 2}) {
            p.f.actorLight = p.lighting = light;
            for (const auto &s : circuit(district)) {
                ++index;
                const auto key = std::string(s.key) + (light == 1 ? "-jour-" : "-bleu-");
                memory.mark(index, Memory::preparing);
                auto frame = [&](int i, Uint64 start, const std::string &file = {}) {
                    SDL_Event e;
                    while (SDL_PollEvent(&e))
                        if (e.type == SDL_EVENT_QUIT ||
                            (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE))
                            throw std::runtime_error("Survol annulé");
                    const auto dir = glm::normalize(s.look - s.eye);
                    Pose a{};
                    a.p = s.eye + double(i) * s.step;
                    a.v = 60. * s.step;
                    a.rpm = 10800.;
                    a.q = glm::angleAxis(std::atan2(-dir.x, -dir.z), up);
                    p.observePose(a, 10. + i / 60.);
                    p.eye = F(a.p);
                    p.dir = F(dir);
                    p.vertical = F(up);
                    p.fov = float(s.fov);
                    if (d.window || !d.offscreen || !g.frame(true, file, false, start) || g.maxFps ||
                        g.limiterNs || draw.renderPercent() != 110 || draw.reflectionPercent() != 110 ||
                        draw.activeShadowSide() != 3072 || draw.budget.profile != Budget::Extreme110 ||
                        draw.budget.level != 2 ||
                        draw.activeExtents() != std::array<unsigned, 4>{2112, 1320, 2112, 1320})
                        throw std::runtime_error("Image manquante ou profil modifié");
                };
                const int first = photos ? 0 : -frames / 2;
                for (int i = first - warm; i < first; ++i)
                    frame(i, 0);
                requireGPU(SDL_WaitForGPUIdle(d.dev), "Préparation du survol");
                if (photos) {
                    memory.mark(index, Memory::capture);
                    for (int i = 0; i < samples; ++i) {
                        frame(i, 0, pics + key + std::to_string(i) + ".png");
                        ++count;
                    }
                    continue;
                }
                memory.mark(index, Memory::flight);
                Uint64 prev = SDL_GetTicksNS();
                for (int i = first; i < first + frames; ++i) {
                    // Game::frame waits for this frame's Vulkan fence offscreen.
                    frame(i, prev);
                    const auto end = SDL_GetTicksNS();
                    visits.push_back({prev, end - prev, p.f.a.p});
                    prev = end;
                }
            }
        }
        d.verify(true);
    }
    memory.finish(out + "-memoire.csv", views);
    std::ofstream poses(out + "-poses.csv"), times(out + "-vol.csv");
    poses << "scene,light,frame,x,y,z,tx,ty,tz,fov,time\n" << std::fixed << std::setprecision(9);
    times << "scene,light,frame,start_ns,ns\n";
    size_t n = 0;
    Uint64 duration = 0;
    for (int light : {1, 2})
        for (const auto &s : circuit(district))
            for (int i = -frames / 2; i < frames / 2; ++i) {
                const auto &v = visits.at(n++);
                const auto target = s.look + double(i) * s.step;
                poses << s.key << ',' << light << ',' << i << ',' << v.eye.x << ',' << v.eye.y << ','
                      << v.eye.z << ',' << target.x << ',' << target.y << ',' << target.z << ',' << s.fov
                      << ',' << 10. + i / 60. << '\n';
                times << s.key << ',' << light << ',' << i << ',' << v.start << ',' << v.duration << '\n';
                duration += v.duration;
            }
    if (!poses.flush() || !times.flush())
        throw std::runtime_error("Écriture incomplète du survol");
    std::ofstream report(out + ".txt");
    report << "IKAROS = " << (district == insideTwelfth ? "halles" : district == 218 ? "barbes" : district == 118 ? "ornano" : district == 18 ? "nord" : district == 20 ? "vingt" : district == 12 ? "douze" : district == 11 ? "onze" : "est") << "-1\nVersion = " << version << "\nAPI = vulkan\nRenderer = " << d.renderer
           << "\nDriver = " << d.driver << "\nVideo driver = " << d.video
           << "\nPresent = offscreen\nFullscreen = 0\nInternal = 2112x1320\nViewport = 1920x1200"
              "\nTAA = 1\nMSAA = 4\nTraffic = 1\nScale = 110\nReflection = 110\nShadow = 3072"
              "\nTiming = host intervals including Vulkan fence\nFrame cap = 0\nPose Hz = 60"
           << "\nViews = " << views << "\nFrames = " << visits.size() << "\nCaptures = " << count
           << "\nWarmup = " << warm << "\nDuration ns = " << duration << '\n';
    if (!report.flush())
        throw std::runtime_error("Rapport Paris Est incomplet");
    if (district == 218)
        lastTrain(g, stamp, version);
    std::cout << "Rapport • " << out << ".txt" << std::endl;
}
} // namespace ik::gpu::est_inspection
