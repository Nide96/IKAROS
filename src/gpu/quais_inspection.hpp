#pragma once
// Supplement the continuous Acro flight with still views. The normal pilot,
// visibility thresholds, lighting, activity streaming and reflections all apply.
namespace ik::gpu::long_flight {
template <class Game> void bankPhotos(Game &game, const std::string &prefix, const auto &ready) {
    auto &p = game.pilot;
    if (!game.d.offscreen || game.d.window)
        throw std::runtime_error("Inspection des berges hors écran uniquement");
    p.startFree(0, GPS);
    p.f.actorWeather = p.weather = 0;
    p.f.actorLight = p.lighting = 1;
    p.f.streetOffset = 0.;
    p.hud = false;
    p.selectCamera(1);
    auto photo = [&](const char *name, V eye, V look) {
        Pose a{};
        a.p = eye;
        a.rpm = 10800.;
        V dir = glm::normalize(look - eye);
        a.q = glm::angleAxis(atan2(-dir.x, -dir.z), up) * glm::angleAxis(asin(dir.y) - .113, right);
        p.observePose(a, 10., false);
        ready(36);
        if (!game.frame(true, prefix + name + ".png", false))
            throw std::runtime_error("Capture des berges interrompue");
    };
    photo("voute", ienaPier + 15.58 * acrossIena - 13. * upstream + 2.6 * up,
          ienaPier + 15.58 * acrossIena + 3. * upstream + 5.25 * up);
    photo("pile", ienaPier + 8. * acrossIena - 7. * upstream + 1.6 * up,
          ienaPier + 3. * upstream + 2.65 * up);
    photo("orsay", {2563, 3.54, -461}, {2564.8, 2.73, -453.8});
    photo("entree", {2847.174, 6.1, -483.824}, {2877.903, 4.82, -468.14});
    photo("portail", {2862.938, 5.51, -476.216}, {2883.26, 5.06, -465.436});
    photo("galerie", {2877.628, 4.67, -469.809}, {2897.109, 4.58, -459.582});
    photo("jonction", {2909.006, 4.39, -452.087}, {2919.772, 4.65, -446.786});
    auto mural = [&](const char *name, double u, double sign) {
        photo(name, tuileries::point(u - 5., -sign * .8, 2.1), tuileries::point(u + 2., sign * 3.6, 2.25));
    };
    mural("oiseaux", 130.18, 1);
    mural("carpes", 250.18, -1);
    mural("roseaux", 418.18, 1);
    mural("toits", 562.18, -1);
    mural("oeil", 682.18, 1);
    mural("voiles", 850.18, -1);
    for (auto &piece : quais_tuileries::pieces) {
        const double u = quais_tuileries::first + (piece.bay + .5) * quais_tuileries::pitch;
        photo((std::string("graff-") + piece.name).c_str(), tuileries::point(u - .7, -piece.wall * 2.45, 2.23),
              tuileries::point(u, piece.wall * 3.95, 2.23));
    }
    photo("sortie", tuileries::point(875), tuileries::point(894));
    photo("quai", tuileries::point(903, 0., 2.8), tuileries::point(891., 0., 2.35));
    photo("royal", {2950.9, 3.2, -401.86}, {2956, 3.54, -402.7});
    photo("carrousel", {3172.8, 3.8, -313.6}, {3182, 3.8, -313.55});
    photo("arts", {3514.036, 3.87, -222.371}, {3525., 3.12, -220.6});
    photo("neuf", {3765.203, 3.618, 47.555}, {3742.302, 3.09, 25.583});
    photo("bouquinistes", {4588, 4.5, 238.4}, {4592.8, 3.9, 234.5});
}
} // namespace ik::gpu::long_flight
