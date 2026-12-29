#pragma once
namespace ik::gpu::long_flight {
// Benchmark the same camera transforms, time, world and traffic on both
// installations. Pixel readback is always outside the timed interval.
template<class Game, class Look, class Draw>
void parisGround(Game &g, const std::string &out, const std::string &pictures, Look look, Draw render) {
    auto &p = g.pilot;
    struct Site {
        const char *name;
        V eye, aim;
        int weather=0, light=1;
        V step{};
    };
    // Put the cameras in the same across/along frame as the surveyed bridge.
    const auto pier = [](double s, double t, double y) {
        return V(95.98,y,-375.43) + s * acrossIena + t * upstream;
    };
    const Site sites[] = {
        {"iena", {252.181,9.82,-402.396}, {255.552,3.42,-377.006},0,1,{.09,0,0}},
        {"bouquinistes",{4588,4.5,238.4},{4592.8,3.25,234.5},0,1,{.03,0,-.024}},
        {"louvre",{3321,14,-469},{3357,7,-448},0,1,{.066,0,.03}},
        {"parvis",{4242,13,402},{4290,6,426},0,1,{.06,0,.03}},
        {"tuileries",{2897,10,-805},{2878,7.1,-793},0,1,{-.05,0,.033}},
        {"rivoli",{2896,9.35,-858.33},{2877,7.4,-869},0,1,{-.046,0,-.023}},
        {"petit-pont",{4186.9,3.3,432.4},{4205,5,430}},
        {"mur-louvre",{3683,4.3,-188},{3696,3.5,-185}},
        {"arts",{3514.036,3.87,-222.371},{3525.,3.12,-220.6}},
        {"orsay",{2563,3.54,-461},{2564.8,2.4,-453.8}},
        {"concorde",{2260,15,-964},{2298,6,-941}},
        {"champs",{535,38,-1815},{392,27,-1881}},
        {"canal",{5412.7,16.3,-1821},{5401.7,13.3,-1825.95}},
        {"sacre-coeur",{3926,105,-3190},{3927,91,-3255}},
        {"halles",{4145.46,10.72,-499.84},{4148.61,8.7,-508.69}},
        {"bastille",{5762,27,488},{5820,9,463}},
        {"republique",{5401,20,-1115},{5432,10,-1141}},
        {"denfert",{3037,54,2520},{3063,24,2544}},
        {"nation",{7740,51,970},{7768,17,1003}},
        {"batignolles",{1985,49,-3352},{1968,24,-3391}},
        {"grenelle",{-775,19,762},{-756.7,6,749.58}},
        {"sebastopol",{4303.25,14.4,-266.7},{4311.5,9,-268}},
        {"tuileries-neige",{2897,10,-805},{2878,7.1,-793},2},
        {"concorde-neige",{2260,15,-964},{2298,6,-941},2},
        {"iena-neige",{252.181,9.82,-402.396},{255.552,3.42,-377.006},2},
        {"sebastopol-pluie",{4303.25,14.4,-266.7},{4311.5,9,-268},1},
        {"iena-bleu",{252.181,9.82,-402.396},{255.552,3.42,-377.006},0,2},
        {"tunnel",tuileries::point(66,0,1.5),tuileries::point(89,0,1.3)},
        // Keep the original sweep above intact. These oblique and front-on
        // details expose the joins masked by the distant bank in the wide shots.
        {"iena-voute",pier(137.,39.,4.7),pier(151.,30.,6.4),0,1,-.068*upstream},
        {"iena-intrados",pier(136.,15.,3.55),pier(151.,25.,6.55)},
        {"iena-aval",pier(136.,-9.,4.1),pier(151.,.3,6.35)},
        {"louvre-assise",{3684.2,4.24,-187.65},{3690.1,3.8,-187.6},0,1,{.031,0,.013}},
        {"louvre-face",{3689.5,4.05,-181.85},{3689.5,3.95,-188.33}},
        {"louvre-retour",{3697.5,4.72,-181.6},{3689.42,3.46,-188.32}},
        {"petit-berge",{4196.1,4.45,428.75},{4206.,5.,422.8},0,1,{.047,0,.031}},
        {"petit-face",{4204.,5.3,430.2},{4205.,5.4,422.3}},
        {"petit-retour",{4215.2,5.25,435.2},{4205.,4.55,423.3}}
    };
    std::ofstream timings(out + ".csv");
    std::ofstream details(out + "-raccords.csv");
    timings << "scene,frame,ns\n";
    details << "scene,frame,ns\n";
    for (auto &s : sites) {
        p.f.actorWeather = p.weather = s.weather;
        auto at = [&](int i) {
            V shift = double(i) * s.step;
            look(s.eye + shift, s.aim + shift, 5. + i/60., s.light);
        };
        at(0);
        for (int i=0; i<32; ++i) render();
        render(pictures + s.name + ".png");
        if (s.step != V{}) {
            for (int i=1;i<=5;++i) {
                at(i);
                render(pictures + s.name + "-" + std::to_string(i) + ".png");
            }
            at(-60);
            for (int i=0;i<32;++i) render();
            for (int i=0;i<120;++i) {
                auto start=SDL_GetTicksNS();
                at(i-60);
                render();
                auto ns=SDL_GetTicksNS()-start;
                auto &file = (&s >= &sites[28]) ? details : timings;
                file << s.name << ',' << i << ',' << ns << '\n';
            }
        }
    }
    timings.close();
    details.close();
    if (!timings || !details) throw std::runtime_error("Comparaison des sols incomplète");
}
} // namespace ik::gpu::long_flight
