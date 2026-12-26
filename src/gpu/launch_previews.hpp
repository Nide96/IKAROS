#pragma once
#include "gpu/preview_path.hpp"
#include "gpu/endurance_flight.hpp"
#include "gpu/paris_inspection.hpp"
#include "gpu/device.hpp"
#include <turbojpeg.h>

namespace ik::gpu::previews {
// The same 110% renderer as the flight test. Two bilinear 2:1 passes
// average all 16 source pixels before the bounded CPU transfer.
struct Downsample {
    SDL_GPUDevice *dev;
    Transfer download;
    SDL_GPUTexture *half = nullptr, *image = nullptr;
    tjhandle encoder = nullptr;
    Downsample(SDL_GPUDevice *d) : dev(d), download(d, clip::width * clip::height * 4) {}
    Downsample(const Downsample &) = delete;
    ~Downsample() {
        if (encoder)
            tjDestroy(encoder);
        if (half)
            SDL_ReleaseGPUTexture(dev, half);
        if (image)
            SDL_ReleaseGPUTexture(dev, image);
    }
    void init() {
        encoder = tjInitCompress();
        if (!encoder)
            throw std::runtime_error("Compression JPEG impossible");
        auto target = [&](unsigned factor) {
            SDL_GPUTextureCreateInfo ci{};
            ci.type = SDL_GPU_TEXTURETYPE_2D;
            ci.format = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
            ci.width = factor * clip::width;
            ci.height = factor * clip::height;
            ci.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
            ci.layer_count_or_depth = ci.num_levels = 1;
            return requireGPU(SDL_CreateGPUTexture(dev, &ci), "Réduction de l’aperçu");
        };
        half = target(2);
        image = target(1);
    }
    void send(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *render, std::ostream &out) {
        constexpr unsigned w = clip::width, h = clip::height;
        auto shrink = [&](SDL_GPUTexture *a, SDL_GPUTexture *b, unsigned n) {
            SDL_GPUBlitInfo blit{};
            blit.source = {a, 0, 0, 0, 0, 2 * n * w, 2 * n * h};
            blit.destination = {b, 0, 0, 0, 0, n * w, n * h};
            blit.load_op = SDL_GPU_LOADOP_DONT_CARE;
            blit.filter = SDL_GPU_FILTER_LINEAR;
            SDL_BlitGPUTexture(cmd, &blit);
        };
        shrink(render, half, 2);
        shrink(half, image, 1);
        SDL_GPUTextureRegion from{image, 0, 0, 0, 0, 0, w, h, 1};
        SDL_GPUTextureTransferInfo to{download.buffer, 0, w, h};
        auto *copy = requireGPU(SDL_BeginGPUCopyPass(cmd), "Lecture de l’aperçu");
        SDL_DownloadFromGPUTexture(copy, &from, &to);
        SDL_EndGPUCopyPass(copy);
        auto *fence = requireGPU(SDL_SubmitGPUCommandBufferAndAcquireFence(cmd), "Envoi de l’aperçu");
        const bool ok = SDL_WaitForGPUFences(dev, true, &fence, 1);
        SDL_ReleaseGPUFence(dev, fence);
        requireGPU(ok, "Rendu de l’aperçu");
        auto *bytes = static_cast<uint8_t *>(
            requireGPU(SDL_MapGPUTransferBuffer(dev, download.buffer, false), "Pixels de l’aperçu"));
        unsigned char *jpeg = nullptr;
        unsigned long length = 0;
        const int error =
            tjCompress2(encoder, bytes, w, 0, h, TJPF_BGRA, &jpeg, &length, TJSAMP_420, 83, TJFLAG_FASTDCT);
        SDL_UnmapGPUTransferBuffer(dev, download.buffer);
        bool wrote = !error && jpeg && clip::write(out, jpeg, length);
        tjFree(jpeg);
        if (!wrote)
            throw std::runtime_error("Écriture de l’aperçu impossible");
    }
};

template <class Game> void capture(Game &g, const std::string &stamp, bool districtsOnly = false) {
    auto &d = g.d;
    auto &p = g.pilot;
    auto &draw = g.draw;
    if (!d.offscreen || d.window || !draw.taa || draw.samples != SDL_GPU_SAMPLECOUNT_4 || !p.traffic ||
        d.color != SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM || draw.budget.profile != Budget::Extreme110 ||
        d.testWidth != 4 * clip::width || d.testHeight != 4 * clip::height)
        throw std::runtime_error("Rendu de départ hors écran indisponible");
    const int map = p.alpine() ? 2 : p.f.paris ? 0 : 1;
    const int count = int(map == 2 ? alpineSites.size() : map == 1 ? perthSites.size() : parisSites.size());
    const auto id = std::string(districtsOnly ? "quartiers-" : "apercus-") + clip::names[map] + "-" + stamp;
    const auto path = std::filesystem::path("captures") / id;
    const auto out = "runs/" + id;
    std::filesystem::create_directories("runs");
    if (!std::filesystem::create_directories(path))
        throw std::runtime_error("Dossier d’aperçus déjà présent");
    Downsample image(d.dev);
    image.init();
    auto warm = [&](int n) {
        for (int i = 0; i < n; ++i)
            if (!g.frame(true))
                throw std::runtime_error("Préparation de l’aperçu interrompue");
    };
    if (districtsOnly && map)
        throw std::runtime_error("Inspection de Paris uniquement");
    for (int site = 0; site < count; ++site) {
        if (districtsOnly && site != passage_site::vero && site != passage_site::prado)
            continue;
        clip::Key key{map, site};
        p.startFree(site);
        p.selectCamera(1);
        p.hud = false;
        PreviewPath camera(key, p.f);
        if (!camera.clear(map))
            throw std::runtime_error("Trajet obstrué • " + key.file());
        p.weather = p.f.actorWeather = 0;
        p.lighting = p.f.actorLight = camera.lighting;
        auto aim = [&](unsigned frame) {
            auto a = camera.pose(frame);
            p.observePose(a, 12. + double(frame) / clip::hz);
            p.eye = F(a.p);
            p.dir = F(a.q * ahead);
            p.vertical = F(a.q * up);
            p.fov = float(camera.angle);
        };
        aim(0);
        warm((districtsOnly ? site == passage_site::vero : !site) ? 64 : 26);
        std::ofstream file(path / key.file(), std::ios::binary);
        key.start(file);
        for (unsigned n = 0; n < clip::frames; ++n) {
            aim(n);
            auto *cmd = requireGPU(SDL_AcquireGPUCommandBuffer(d.dev), "Rendu du départ");
            draw.draw(cmd, d.offscreen, d.testWidth, d.testHeight, p, true, false, 0);
            image.send(cmd, d.offscreen, file);
            if (draw.activeExtents() != std::array<unsigned, 4>{2112, 1320, 2112, 1320} ||
                draw.activeShadowSide() != 3072)
                throw std::runtime_error("Définition inattendue pendant l’aperçu");
        }
        file.close();
        if (!file)
            throw std::runtime_error("Séquence incomplète • " + key.file());
        std::cout << "Aperçu • " << key.file() << std::endl;
    }
    // A small set of matched viewpoints for inspecting the skyline and
    // terrace detail at native output size, without covering the screen.
    if (districtsOnly) {
        p.lighting = p.f.actorLight = 1;
        std::ifstream views("src/gpu/quarter_views.txt");
        std::string name;
        F eye, aim;
        float angle;
        unsigned countViews = 0;
        while (views >> name) {
            if (!(views >> eye.x >> eye.y >> eye.z >> aim.x >> aim.y >> aim.z >> angle) ||
                name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") != std::string::npos ||
                angle < 15 || angle > 125 || glm::distance(eye, aim) < .1f)
                throw std::runtime_error("Cadrage parisien invalide");
            ++countViews;
            p.fov = angle;
            Pose camera;
            camera.p = V(eye);
            camera.q = glm::quatLookAtRH(glm::normalize(V(aim - eye)), up);
            p.observePose(camera, name.ends_with("-suite") ? 21. : 12.);
            p.eye = eye;
            const F forward = glm::normalize(aim - eye);
            const F side = glm::normalize(glm::cross(forward, U));
            p.dir = forward;
            p.vertical = glm::normalize(glm::cross(side, forward));
            warm(36);
            if (!g.frame(true, (path / (name + ".png")).string()))
                throw std::runtime_error("Vue de quartier interrompue");
            if (!name.starts_with("verre-"))
                continue;
            // Pure rotation keeps the same scene points visible at any
            // depth. Reproject the saved frames with the recorded angle.
            for (bool legacy : {true, false}) {
                draw.referencePanes(legacy);
                draw.taa = false;
                p.dir = forward;
                warm(1);
                draw.taa = true;
                for (int i = -12; i < 16; ++i) {
                    const float a = glm::radians(.065f * (i - 7.5f));
                    p.dir = cosf(a) * forward + sinf(a) * side;
                    if (i < 0)
                        warm(1);
                    else if (!g.frame(true, (path / (name + (legacy ? "-mask-" : "-blend-") +
                                                    std::to_string(i) + ".png")).string()))
                        throw std::runtime_error("Rotation de contrôle interrompue");
                }
            }
        }
        if (!views.eof() || !countViews)
            throw std::runtime_error("Liste des quartiers absente");
    } else if (map == 0) {
        auto check = [&](const std::string &name, F eye, F aim, float angle, int preparation = 48,
                         double seconds = 12.) {
            Pose camera;
            camera.p = V(eye);
            camera.q = glm::quatLookAtRH(glm::normalize(V(aim - eye)), up);
            p.observePose(camera, seconds);
            p.eye = eye;
            p.dir = glm::normalize(aim - eye);
            p.vertical = U;
            p.fov = angle;
            warm(preparation);
            if (!g.frame(true, (path / (name + ".png")).string()))
                throw std::runtime_error("Vue de contrôle absente");
        };
        check("panorama", {3930.28f, 121.624f, -3222.11f}, {2600, 55, -240}, 58);
        check("eiffel", {3930.28f, 121.624f, -3222.11f}, {337.05f, 169, -156.18f}, 9);
        check("maine", {3930.28f, 121.624f, -3222.11f}, {2338, 129, 1657}, 7);
        check("tertre", {3757.87f, 100.45f, -3267.57f}, {3746, 102.6f, -3284}, 63);
        check("terrasse", {3754, 100.5f, -3284.6f}, {3770, 100.42f, -3286.1f}, 60);
        check("sacre", {3919, 102, -3203}, {3923, 121, -3298}, 65);
        std::ofstream views(path / "lieux.csv");
        views << "id,eye_x,eye_y,eye_z,target_x,target_y,target_z,fov\n" << std::setprecision(10);
        int index = 0;
        for (const auto &view : inspectDistricts()) {
            check("zone-" + std::to_string(++index), F(view.eye), F(view.aim), view.angle, 24);
            views << view.id << ',' << view.eye.x << ',' << view.eye.y << ',' << view.eye.z << ','
                  << view.aim.x << ',' << view.aim.y << ',' << view.aim.z << ',' << view.angle << '\n';
        }
        views.close();
        if (!views)
            throw std::runtime_error("Liste des quartiers absente");
        p.lighting = p.f.actorLight = 1;
        // A single aerial view cannot show the shops under the Canopée. Keep
        // the seven bays, two matched instants and five street sectors separate.
        auto patio = [](float u, float v, float y) {
            return F(4146.f, y, -545.5f) + u * F(.94215286f,0,.33518351f) + v * F(-.33518351f,0,.94215286f);
        };
        check("forum-patio", patio(38, 6, 4.62f), patio(58, 6, 3.12f), 68, 64, 5.);
        check("forum-livres", patio(50, -9.1f, 3.04f), patio(56.7f, -10.03f, 2.96f), 41, 32, 3.);
        check("forum-livres-suite", patio(50, -9.1f, 3.04f), patio(56.7f, -10.03f, 2.96f), 41, 32, 14.);
        check("forum-mode", patio(47, -3.1f, 3.63f), patio(54.65f, -2.05f, 2.92f), 45, 32, 6.);
        check("forum-rayons", patio(50, 7.1f, 3.38f), patio(56.4f, 5.85f, 2.95f), 46, 32, 16.);
        check("forum-sud", patio(46, 15, 3.5f), patio(56, 16.7f, 2.84f), 57, 32, 8.);
        check("forum-pont", patio(15, -12, 11.6f), patio(14.8f, 5, 10.36f), 61);
        check("nord-montmartre", {3918.2f,10.36f,-1347.f}, {3924.61f,10.f,-1340.13f}, 55);
        check("nord-mandar", {4060.f,9.1f,-956.4f}, {4070.8f,9.1f,-958.75f}, 58);
        check("nord-montorgueil", {4186.9f,8.85f,-891.6f}, {4184.45f,8.58f,-899.84f}, 58);
        check("nord-reaumur", {4462.2f,10.f,-1056.f}, {4455.37f,9.62f,-1066.4f}, 59);
        check("nord-faubourg", {3915.6f,9.1f,-1724.5f}, {3910.36f,8.7f,-1742.16f}, 54);
        check("nord-chateau", {5142.f,9.1f,-1459.f}, {5131.42f,9.f,-1458.67f}, 57);
        // Canal geometry, the new flight area and both banks in daylight.
        p.lighting = p.f.actorLight = 0;
        // Follow the market north, then look back onto the cinema from the boulevard.
        check("sentier-marche", {4186.42f,8.48f,-885.4f}, {4191.28f,8.22f,-906.6f}, 60);
        check("sentier-portique", {4220.75f,10.71f,-1126.1f}, {4218.95f,11.44f,-1113.25f}, 57);
        check("sentier-metro", {4236.92f,10.68f,-1113.85f}, {4230.59f,9.21f,-1119.65f}, 53);
        check("sentier-montmartre", {4036.28f,8.81f,-923.3f}, {4027.9f,8.35f,-953.43f}, 60);
        check("sentier-bachaumont", {4193.66f,8.31f,-967.74f}, {4161.5f,8.55f,-975.04f}, 59);
        check("sentier-rex", {4275.1f,12.15f,-1511.46f}, {4254.36f,24.61f,-1498.77f}, 64);
        check("sentier-escargot", {4163.18f,9.01f,-782.f}, {4170.9f,9.32f,-786.04f}, 54);
        check("sentier-stohrer", {4191.54f,8.7f,-900.35f}, {4184.69f,8.37f,-899.85f}, 51);
        // Landmark bookshops and the boulevard marquees, facing the surveyed walls.
        check("culture-egypte", {4222.778f,12.297f,-1167.648f}, {4217.311f,12.311f,-1168.246f}, 54);
        check("culture-ici", {3974.192f,13.798f,-1568.569f}, {3972.612f,13.711f,-1562.766f}, 70);
        check("culture-delamain", {3393.272f,8.598f,-655.071f}, {3390.263f,8.55f,-649.678f}, 58);
        check("culture-shakespeare", {4195.932f,10.142f,500.699f}, {4193.519f,10.2f,507.004f}, 46);
        check("culture-varietes", {3847.12f,15.10f,-1600.86f}, {3845.587f,16.57f,-1594.953f}, 103);
        check("culture-boulevard", {4041.073f,15.193f,-1575.631f}, {4042.541f,15.49f,-1581.121f}, 76);
        // Match both approaches, the glass roofs, and the two levels of Les Halles.
        check("cerf-dussoubs", {4305.100f,9.800f,-867.200f}, {4311.500f,10.000f,-865.300f}, 67);
        check("cerf-nef", {4332.158f,9.030f,-858.892f}, {4352.400f,13.550f,-853.299f}, 78);
        check("cerf-pont", {4377.926f,12.770f,-846.473f}, {4358.183f,13.650f,-851.700f}, 79);
        check("cerf-labo", {4390.238f,8.480f,-841.795f}, {4392.087f,8.850f,-843.856f}, 71);
        check("cerf-verriere", {4339.869f,33.000f,-856.761f}, {4355.292f,19.000f,-852.499f}, 68);
        check("cerf-saint-denis", {4429.700f,9.600f,-831.800f}, {4424.000f,10.000f,-833.510f}, 73);
        check("bourg-saint-denis", {4430.500f,9.000f,-827.000f}, {4435.600f,9.800f,-825.730f}, 76);
        check("bourg-nef", {4449.588f,9.000f,-823.589f}, {4470.346f,12.130f,-820.408f}, 77);
        check("bourg-horloge", {4458.485f,9.820f,-822.226f}, {4447.068f,11.440f,-823.976f}, 73);
        check("bourg-verriere", {4451.565f,31.000f,-823.286f}, {4463.427f,15.000f,-821.469f}, 65);
        check("bourg-palestro", {4489.000f,10.000f,-813.500f}, {4483.000f,10.600f,-815.900f}, 73);
        check("louvre-parvis", {3919.000f,12.400f,-598.000f}, {3917.000f,8.600f,-582.000f}, 75);
        check("louvre-terrasses", {3924.000f,33.000f,-601.000f}, {3916.000f,6.000f,-584.000f}, 67);
        check("louvre-bas", {3921.000f,3.800f,-578.000f}, {3910.000f,7.000f,-586.000f}, 84);
        check("turbigo-chevet", {4145.000f,11.000f,-681.000f}, {4126.000f,8.000f,-657.000f}, 78);
        check("turbigo-marches", {4141.500f,9.450f,-681.600f}, {4142.500f,9.350f,-671.000f}, 75);
        check("montmartre-florida", {4138.650f,9.350f,-674.580f}, {4133.850f,9.350f,-682.240f}, 61);
        check("montmartre-debut", {4117.500f,8.530f,-691.560f}, {4117.520f,8.530f,-706.450f}, 65);
        check("montmartre-virage", {4116.690f,11.000f,-690.800f}, {4124.660f,8.000f,-678.840f}, 72);
        check("panoramas-saint-marc", {3795.600f,12.120f,-1466.248f}, {3797.173f,12.620f,-1474.397f}, 76);
        check("panoramas-varietes", {3804.950f,11.760f,-1517.711f}, {3808.427f,14.610f,-1535.372f}, 76);
        check("panoramas-stern", {3807.479f,11.730f,-1525.173f}, {3805.099f,12.140f,-1526.854f}, 79);
        check("panoramas-nef", {3815.486f,12.180f,-1571.223f}, {3812.870f,15.400f,-1557.938f}, 80);
        check("panoramas-verriere", {3812.315f,42.000f,-1546.836f}, {3813.450f,18.000f,-1560.882f}, 65);
        check("panoramas-montmartre", {3823.109f,12.410f,-1609.940f}, {3820.984f,13.500f,-1599.147f}, 65);
        check("jouffroy-montmartre", {3826.418f,12.230f,-1627.145f}, {3828.972f,12.940f,-1636.606f}, 71);
        check("jouffroy-nef", {3836.349f,12.210f,-1663.928f}, {3841.822f,16.000f,-1684.202f}, 81);
        check("jouffroy-cannes", {3845.879f,11.610f,-1703.336f}, {3848.916f,11.930f,-1703.572f}, 80);
        check("jouffroy-chopin", {3849.967f,11.560f,-1714.372f}, {3852.380f,13.360f,-1723.312f}, 84);
        check("jouffroy-marches", {3841.567f,9.770f,-1724.476f}, {3852.526f,11.180f,-1721.553f}, 86);
        check("jouffroy-descente", {3851.197f,12.160f,-1721.319f}, {3845.391f,9.020f,-1723.096f}, 84);
        check("jouffroy-livres", {3841.602f,9.830f,-1727.164f}, {3844.503f,10.110f,-1727.880f}, 89);
        check("jouffroy-nord", {3847.615f,9.280f,-1747.572f}, {3842.697f,12.830f,-1727.310f}, 76);
        check("jouffroy-verriere", {3842.053f,45.000f,-1692.426f}, {3848.077f,17.330f,-1707.372f}, 64);
        check("jouffroy-bateliere", {3853.747f,9.200f,-1772.838f}, {3851.641f,10.150f,-1764.160f}, 76);
        check("verdeau-bateliere", {3853.145f,8.900f,-1769.799f}, {3854.246f,10.000f,-1777.743f}, 76);
        check("verdeau-nef", {3857.309f,8.540f,-1799.832f}, {3859.644f,11.850f,-1816.671f}, 81);
        check("verdeau-farfouille", {3862.701f,7.990f,-1832.239f}, {3860.374f,8.450f,-1833.732f}, 82);
        check("verdeau-verriere", {3859.241f,40.000f,-1806.631f}, {3859.644f,16.300f,-1816.671f}, 67);
        check("verdeau-faubourg", {3877.861f,7.790f,-1857.133f}, {3871.261f,8.600f,-1852.301f}, 76);
        check("vivienne-petits", {3641.902f,12.120f,-1004.309f}, {3644.640f,12.620f,-1012.144f}, 76);
        check("vivienne-nef", {3659.815f,11.670f,-1055.569f}, {3664.764f,14.550f,-1069.729f}, 79);
        check("vivienne-verriere", {3662.078f,45.000f,-1061.134f}, {3664.434f,14.100f,-1068.785f}, 73);
        check("vivienne-banque", {3696.530f,12.620f,-1045.157f}, {3687.079f,13.500f,-1048.721f}, 65);
        check("vivienne-legrand", {3668.683f,11.600f,-1056.619f}, {3671.448f,11.900f,-1052.616f}, 82);
        check("vivienne-jonction", {3670.611f,11.610f,-1054.931f}, {3659.149f,12.370f,-1059.253f}, 77);
        check("vivienne-marches", {3676.138f,10.160f,-1102.279f}, {3673.011f,12.230f,-1093.330f}, 78);
        check("vivienne-jousseaume", {3673.598f,10.240f,-1102.886f}, {3677.962f,10.130f,-1101.133f}, 85);
        check("vivienne-ouest", {3658.968f,10.250f,-1109.683f}, {3636.824f,11.890f,-1116.486f}, 75);
        check("vivienne-rue", {3619.254f,10.610f,-1122.589f}, {3628.134f,11.200f,-1119.505f}, 69);
        check("colbert-petits", {3613.537f,11.660f,-1012.422f}, {3616.312f,12.550f,-1019.947f}, 76);
        check("colbert-nef", {3632.129f,11.250f,-1062.822f}, {3638.912f,14.650f,-1081.211f}, 79);
        check("colbert-rotonde", {3640.900f,11.080f,-1083.654f}, {3642.373f,13.320f,-1090.593f}, 86);
        check("colbert-coupole", {3644.760f,12.380f,-1091.631f}, {3642.082f,22.580f,-1089.805f}, 89);
        check("colbert-ciel", {3645.087f,48.000f,-1086.970f}, {3642.027f,13.350f,-1089.655f}, 66);
        check("colbert-ouest", {3636.228f,11.030f,-1088.680f}, {3641.468f,11.900f,-1092.139f}, 87);
        check("colbert-rue", {3611.284f,10.870f,-1101.175f}, {3618.636f,11.680f,-1098.481f}, 72);
        check("canal-arletty", {5447.45f, 13.8f, -1757.2f}, {5440.6f, 13.9f, -1772.f}, 68, 64);
        check("canal-porte", {5446.f, 24.f, -1760.f}, {5415.4f, 15.f, -1821.f}, 66, 48);
        check("canal-valmy", {5412.7f, 15.92f, -1821.f}, {5401.7f, 14.95f, -1825.95f}, 57);
        check("canal-jemmapes", {5423.f, 16.25f, -1813.7f}, {5421.2f, 14.94f, -1828.f}, 65);
        check("canal-recollets", {5404.63f, 23.8f, -1962.94f}, {5440.f, 14.5f, -2023.f}, 59);
        check("canal-combat", {5647.f, 30.f, -2388.f}, {5677.f, 18.42f, -2435.f}, 63);
        check("canal-pacome", {5704.785f, 20.25f, -2482.683f}, {5726.634f, 21.f, -2520.875f}, 65);
        check("canal-louis-blanc", {5701.f, 40.f, -2464.f}, {5790.f, 20.25f, -2645.f}, 59);
        check("canal-temple", {5629.f, 21.f, -1395.f}, {5584.f, 8.48f, -1488.f}, 61);
        check("canal-vitrine", {5572.4f, 21.23f, -2289.4f}, {5563.69f, 20.86f, -2297.7f}, 54);
        check("canal-cadet", {3904.f, 9.18f, -1974.f}, {3898.25f, 8.4f, -1964.5f}, 56);
        check("canal-martyrs", {3653.8f, 12.35f, -2260.f}, {3659.f, 12.1f, -2285.f}, 59);
        check("canal-richer", {3907.f, 8.3f, -1878.5f}, {3921.f, 7.7f, -1876.3f}, 60);
        check("brady-portail", {4690.75f, 9.66f, -1604.94f}, {4698.21f, 10.44f, -1601.97f}, 73);
        check("brady-velan", {4735.5f, 9.54f, -1587.19f}, {4740.58f, 9.73f, -1583.34f}, 88);
        check("brady-nef", {4774.44f, 9.44f, -1571.74f}, {4764.666f, 10.11f, -1575.61f}, 77);
        check("brady-haut", {4714.475f, 13.65f, -1595.53f}, {4709.36f, 13.82f, -1597.55f}, 88);
        check("brady-verriere", {4731.0f, 48.0f, -1596.0f}, {4740.0f, 14.0f, -1585.0f}, 76);
        check("brady-strasbourg", {4803.0f, 9.9f, -1560.44f}, {4795.0f, 10.0f, -1563.45f}, 66);
        check("brady-est", {4830.0f, 9.45f, -1551.65f}, {4874.0f, 9.9f, -1534.0f}, 78);
        check("brady-porche", {4904.0f, 9.9f, -1518.25f}, {4897.0f, 10.25f, -1522.12f}, 76);
        check("alsace-est", {5027.0f, 21.0f, -2265.0f}, {5032.0f, 24.0f, -2286.0f}, 75);
        check("alsace-haut", {5034.0f, 36.0f, -2308.0f}, {5032.0f, 22.0f, -2288.0f}, 74);
        check("royal-valois", {3568.921f, 8.75f, -869.309f}, {3562.7f, 9.3f, -853.479f}, 85);
        check("royal-jardin", {3551.508f, 8.75f, -852.157f}, {3561.664f, 10.35f, -853.848f}, 86);
        check("royal-chartres", {3444.924f, 8.75f, -743.622f}, {3431.749f, 10.6f, -733.452f}, 85);
        check("foy-lune", {4418.0f, 21.0f, -1408.0f}, {4416.0f, 25.0f, -1394.0f}, 92);
        check("foy-porte", {4483.0f, 12.6f, -1279.9f}, {4485.9f, 12.5f, -1275.96f}, 76);
        check("foy-escalier", {4503.05f, 10.1f, -1261.86f}, {4497.0f, 11.6f, -1264.5f}, 95);
        check("vendome-republique", {5478.612f, 12.0f, -1026.469f}, {5474.157f, 13.0f, -1021.334f}, 80);
        check("vendome-escalier", {5472.251f, 11.8f, -1020.964f}, {5466.878f, 12.1f, -1018.263f}, 80);
        check("vendome-nef", {5429.101f, 13.0f, -1002.329f}, {5439.236f, 17.0f, -1006.604f}, 80);
        check("vendome-courbe", {5453.213f, 13.0f, -1012.065f}, {5457.664f, 17.0f, -1014.377f}, 80);
        check("quartier-terrasse", {2388, 7.1f, -721}, {2420, 6.7f, -705}, 70);
        check("quartier-tremie", {2826, 9.2f, -500.5f}, {2854, 8.9f, -486.5f}, 72);
        check("quartier-allee", {2904, 9.1f, -494.2f}, {2878, 8.8f, -508}, 73);
        check("quartier-port", {3242, 3.8f, -293.7f}, {3270, 3.1f, -284}, 70);
        check("quartier-tranchee", {2850, 6.1f, -482}, {2830, 7.3f, -492}, 72);
        check("quartier-panomont", {3802.1f, 11.6f, -1498.19f}, {3821, 12.5f, -1494.9f}, 82);
        check("quartier-panovar", {3805.1f, 12.0f, -1531.45f}, {3792, 12.7f, -1534.46f}, 82);
        check("quartier-panocroix", {3800.56f, 11.5f, -1494.85f}, {3802.4f, 11.7f, -1498.12f}, 90);
        check("quartier-panosaint", {3822.55f, 11.1f, -1463.73f}, {3824.94f, 11.5f, -1478.08f}, 75);
        check("quartier-maure", {4625.41f, 8.44f, -524.75f}, {4628.63f, 9.63f, -534.62f}, 83);
        check("quartier-ancre", {4599.31f, 9.07f, -800.47f}, {4609.19f, 8.77f, -796.4f}, 78);
        check("quartier-veneur", {5575.88f, 9.55f, -201.41f}, {5584.02f, 9.73f, -201.28f}, 73);
        check("quartier-biches", {5050.62f, 9.58f, -1165.59f}, {5054.25f, 14.14f, -1180.72f}, 74);
        check("quartier-peps", {4607.62f, 8.88f, -798.57f}, {4609.74f, 9.39f, -795.95f}, 85);
        check("quartier-poesie", {4528.47f, 9.85f, -567.85f}, {4528.82f, 10.36f, -570.84f}, 96);
        check("quartier-haendel", {5661, 22.25f, -2263.2f}, {5695, 22, -2270.7f}, 80);
        check("quartier-haendel-haut", {5702, 56, -2254}, {5690, 20, -2269}, 74);
        check("quartier-leon", {4687, 19, -2019}, {4715, 19, -2010}, 77);
        check("quartier-fenelon", {4513, 21.3f, -2339}, {4522, 22, -2364}, 75);
        check("quartier-bossuet", {4590, 21.5f, -2330}, {4590, 22, -2353}, 80);
        check("quartier-goublier", {4896, 10.1f, -1501}, {4883, 10.2f, -1506}, 72);
        check("quartier-industrie", {4683.4f, 9.56f, -1584.1f}, {4694, 10.1f, -1580}, 79);
        check("quartier-dubail", {5053.6f, 12.2f, -1885.6f}, {5064, 12.5f, -1879.3f}, 77);
        check("quartier-magenta", {5081, 10.96f, -1780}, {5086.58f, 12.6f, -1801}, 80);
        check("quartier-avenue", {5384.4f, 17.7f, -2181.65f}, {5398.12f, 17.2f, -2187.66f}, 75);
        check("seuil-montmartre", {3819.4f, 11.12f, -1462.65f}, {3818, 11.25f, -1469.04f}, 83);
        check("seuil-ancre", {4639.85f, 8.82f, -789.6f}, {4633.7f, 8.98f, -791.55f}, 87);
        check("caire-hathor", {4320.54f, 14.76f, -1209.54f}, {4330.22f, 18.1f, -1213.59f}, 68);
        check("caire-entree", {4326.90f, 13.41f, -1212.215f}, {4330.22f, 13.42f, -1213.59f}, 78);
        check("caire-bifurcation", {4349.71f, 13.28f, -1221.65f}, {4356.12f, 14.4f, -1223.18f}, 90);
        check("caire-tissus", {4366.51f, 12.78f, -1218.28f}, {4369.4f, 12.69f, -1216.12f}, 80);
        check("caire-foy", {4401.52f, 12.25f, -1231.97f}, {4409.45f, 15.46f, -1214.5f}, 85);
        check("caire-retour", {4511.6f, 10.44f, -1164.64f}, {4497.62f, 12.55f, -1169.80f}, 77);
        check("caire-verre", {4471.08f, 14.4f, -1179.61f}, {4485.21f, 16.77f, -1174.39f}, 86);
        check("caire-toits", {4388.5f, 85.f, -1177.4f}, {4399.4f, 17.f, -1216.2f}, 71);
        check("caire-denis", {4534.88f, 9.89f, -1157.1f}, {4531.09f, 10.2f, -1158.14f}, 72);
        check("port-royal", {2946.f, 3.2f, -405.5f}, {2970.f, 3.0f, -392.4f}, 78);
        check("port-royalback", {2985.f, 3.4f, -385.7f}, {2964.8f, 3.2f, -395.5f}, 75);
        check("port-arts", {3508.4f, 3.9f, -222.4f}, {3526.f, 3.6f, -218.5f}, 72);
        check("port-artsback", {3540.f, 3.7f, -213.7f}, {3520.f, 3.7f, -220.3f}, 74);
        check("port-artstop", {3531.1f, 12.f, -210.0f}, {3522.f, 6.f, -223.f}, 75);
        check("parvis-lescot2", {4265.10f, 10.40f, -486.46f}, {4246.08f, 11.30f, -504.59f}, 89);
        check("parvis-rivenord", {4170.27f, 10.14f, -569.56f}, {4166.75f, 9.78f, -559.66f}, 87);
        check("parvis-rivesud", {4145.46f, 10.72f, -499.84f}, {4148.61f, 10.16f, -508.69f}, 87);
        check("parvis-riveest", {4205.82f, 10.15f, -522.71f}, {4192.66f, 10.22f, -527.47f}, 87);
        check("parvis-hallebout", {4151.95f, 10.75f, -574.16f}, {4172.81f, 11.02f, -567.17f}, 82);
        check("place-raoul", {5429.f, 18.18f, -2169.f}, {5434.25f, 18.42f, -2178.05f}, 76);
        check("place-arcades", {5468.35f, 18.16f, -2154.26f}, {5457.6f, 18.73f, -2163.f}, 78);
        check("place-metal", {5422.82f, 17.96f, -2174.95f}, {5426.57f, 18.05f, -2182.47f}, 74);
        check("place-marches", {5476.38f, 16.65f, -2141.1f}, {5467.29f, 16.92f, -2146.31f}, 72);
        check("place-raoulhaut", {5469.6f, 32.f, -2126.f}, {5469.1f, 15.f, -2146.f}, 68);
        check("place-rodhain", {5470.63f, 17.76f, -2183.31f}, {5483.f, 17.95f, -2175.44f}, 76);
        check("place-stairswall", {5490.07f, 16.8f, -2166.77f}, {5480.62f, 15.63f, -2165.07f}, 77);
        check("marcel-angle", {4051.0f, 11.6f, -855.7f}, {4072.0f, 11.6f, -838.0f}, 92);
        check("marcel-fork", {4048.4f, 11.6f, -856.8f}, {4073.25f, 11.6f, -838.3f}, 91);
        check("marcel-retour", {4079.0f, 11.85f, -843.8f}, {4055.2f, 9.0f, -852.5f}, 87);
        check("marcel-traversee", {4066.6f, 10.37f, -828.74f}, {4054.9f, 9.12f, -854.3f}, 87);
        check("marcel-nord", {4051.3f, 11.6f, -869.74f}, {4058.75f, 9.0f, -847.36f}, 87);
        check("marcel-haut", {4058.5f, 47.0f, -841.0f}, {4055.7f, 8.6f, -853.35f}, 85);
        check("centre-navarre", {4146.0f, 13.0f, -342.0f}, {4139.0f, 9.0f, -374.0f}, 85);
        check("centre-navnord", {4137.0f, 13.0f, -396.0f}, {4139.0f, 7.0f, -368.0f}, 79);
        check("centre-innocents", {4167.0f, 11.0f, -382.0f}, {4190.0f, 9.0f, -375.0f}, 83);
        check("centre-fontaine", {4277.0f, 11.0f, -355.4f}, {4231.0f, 10.0f, -366.2f}, 80);
        check("pavillons-entree", {3627.0f, 11.6f, -1009.0f}, {3613.0f, 11.7f, -1002.0f}, 77);
        check("pavillons-sortie", {3609.0f, 11.6f, -1000.0f}, {3621.0f, 11.7f, -1006.0f}, 81);
        check("beaujolais-entree", {3481.0f, 10.6f, -1034.0f}, {3491.0f, 10.8f, -1030.0f}, 76);
        check("beaujolais-sortie", {3496.0f, 10.7f, -1028.0f}, {3487.0f, 10.7f, -1031.5f}, 77);
        check("rive-sud", {2977.27f, 6.12f, -491.23f}, {2986.23f, 4.65f, -509.33f}, 72);
        check("rive-nord", {3068.37f, 6.26f, -678.31f}, {3057.6f, 4.68f, -657.18f}, 72);
        check("rive-tunnel", {3052.6f, 4.21f, -646.44f}, {3038.48f, 4.33f, -617.77f}, 76);
        check("rive-aerial", {3053.6f, 23.1f, -658.4f}, {3061.6f, 4.9f, -669.7f}, 76);
        check("rive-carrousel", {3153.05f, 3.78f, -325.9f}, {3172.11f, 3.12f, -315.28f}, 78);
        check("rive-culee", {3179.31f, 3.42f, -313.04f}, {3206.0f, 3.3f, -303.2f}, 80);
        check("rive-marche", {3731.16f, 9.84f, -294.01f}, {3741.0f, 9.2f, -320.89f}, 76);
        check("rive-jardin", {2819.43f, 8.11f, -540.83f}, {2838.12f, 7.69f, -534.26f}, 73);
        check("tissu-ponceau-portail", {4541.31f, 10.37f, -1171.2f}, {4548.5f, 11.15f, -1169.2f}, 73);
        check("tissu-ponceau-jour", {4594.73f, 10.17f, -1156.23f}, {4600.64f, 12.52f, -1154.69f}, 87);
        check("tissu-montmartre", {4016.81f, 8.29f, -990.16f}, {4010.02f, 8.47f, -985.51f}, 73);
        check("tissu-lemoine", {4682.58f, 10.27f, -1247.83f}, {4675.07f, 10.22f, -1250.49f}, 73);
        check("tissu-maure", {4625.68f, 8.27f, -525.46f}, {4627.44f, 9.02f, -530.76f}, 75);
        check("tissu-archives", {4969.65f, 10.61f, -360.56f}, {4964.1f, 10.82f, -365.01f}, 70);
        check("tissu-trinite", {4473.007f, 8.37f, -973.246f}, {4478.158f, 8.8f, -971.32f}, 80);
        check("tissu-impasse", {4450.706f, 8.32f, -925.107f}, {4445.427f, 8.74f, -926.649f}, 80);
        check("tissu-cour", {4441.993f, 8.49f, -894.945f}, {4436.702f, 9.22f, -896.445f}, 80);
        check("tissu-ponceau-est", {4643.67f, 10.02f, -1142.71f}, {4636.662f, 11.25f, -1144.652f}, 80);
        check("tissu-ponceau-haut", {4606.24f, 15.92f, -1153.15f}, {4613.2f, 16.3f, -1151.14f}, 95);
        check("tissu-ponceau-aerien", {4596.01f, 45.92f, -1162.13f}, {4591.97f, 16.9f, -1157.41f}, 89);
        check("garex-wauxhall", {5346.237f, 10.02f, -1323.878f}, {5352.584f, 10.16f, -1328.747f}, 85);
        check("garex-ecuries", {4539.182f, 10.96f, -1690.284f}, {4536.452f, 11.21f, -1682.764f}, 85);
        check("garex-jammes", {5802.952f, 26.69f, -2389.527f}, {5808.115f, 26.96f, -2395.638f}, 85);
        check("garex-taylor", {5070.792f, 13.57f, -1325.479f}, {5068.354f, 13.82f, -1317.86f}, 85);
        check("garex-boutron", {5359.55f, 18.55f, -2174.43f}, {5348.38f, 20.78f, -2181.71f}, 75);
        check("garex-martin", {4951.84f, 13.34f, -1291.81f}, {4966.4f, 15.51f, -1288.49f}, 75);
        check("vero-bouloi", {3654.81f, 10.32f, -655.85f}, {3659.0f, 10.81f, -653.57f}, 78);
        check("vero-damier", {3662.44f, 9.63f, -651.68f}, {3671.8f, 9.7f, -646.55f}, 78);
        check("vero-plafond", {3671.83f, 12.02f, -646.55f}, {3679.73f, 14.19f, -642.23f}, 75);
        check("vero-arts", {3705.92f, 9.79f, -626.44f}, {3709.1f, 9.84f, -628.46f}, 77);
        check("vero-reverse", {3727.0f, 10.18f, -616.4f}, {3719.12f, 10.32f, -620.71f}, 78);
        check("vero-rousseau", {3734.0f, 10.15f, -612.58f}, {3729.5f, 10.95f, -615.05f}, 76);
        check("vero-verre", {3690.26f, 12.85f, -636.48f}, {3695.0f, 15.58f, -633.89f}, 84);
        check("vero-toits", {3697.0f, 82.0f, -619.0f}, {3694.0f, 15.0f, -634.0f}, 72);
        check("bouloi-rue", {3665.49f, 9.91f, -664.96f}, {3683.58f, 10.1f, -678.3f}, 74);
        check("vero-luthier", {3668.5f, 9.84f, -647.43f}, {3669.88f, 9.62f, -649.85f}, 77);
        check("vero-portail", {3652.94f, 10.31f, -656.88f}, {3659.02f, 11.17f, -653.51f}, 75);
        check("palais-potier", {3430.15f, 10.77f, -888.1f}, {3439.0f, 10.6f, -885.0f}, 80);
        check("palais-potiercour", {3442.29f, 10.57f, -883.8f}, {3448.0f, 10.44f, -881.92f}, 84);
        check("palais-potierjardin", {3456.91f, 9.01f, -878.78f}, {3447.58f, 9.55f, -882.02f}, 78);
        check("palais-perron", {3583.0f, 10.23f, -1014.71f}, {3577.26f, 9.2f, -998.34f}, 67);
        check("palais-nemours", {3425.0f, 9.02f, -690.88f}, {3410.0f, 9.07f, -695.93f}, 72);
        check("palais-theatre", {3382.75f, 9.02f, -740.65f}, {3386.0f, 9.07f, -749.32f}, 80);
        check("palais-theatred", {3384.9f, 9.18f, -746.32f}, {3373.0f, 10.77f, -713.0f}, 73);
        check("prado-boulevard", {4682.2f, 11.07f, -1374.9f}, {4685.5f, 11.58f, -1384.5f}, 81);
        check("prado-galerie", {4688.7f, 10.96f, -1393.6f}, {4699.3f, 13.42f, -1424.1f}, 92);
        check("prado-consoles", {4694.0f, 12.22f, -1409.8f}, {4699.3f, 15.4f, -1424.1f}, 84);
        check("prado-rotonde", {4701.5f, 10.85f, -1430.4f}, {4702.8f, 12.38f, -1434.2f}, 98);
        check("prado-coupole", {4702.91f, 10.1f, -1434.23f}, {4702.7f, 15.2f, -1434.2f}, 95);
        check("prado-ouest", {4696.2f, 10.61f, -1436.5f}, {4655.0f, 10.91f, -1450.8f}, 89);
        check("prado-retour", {4664.0f, 10.37f, -1447.55f}, {4697.2f, 11.47f, -1436.1f}, 93);
        check("prado-faubourg", {4637.52f, 10.19f, -1456.8f}, {4646.5f, 10.4f, -1453.6f}, 84);
        check("prado-toits", {4693.0f, 46.3f, -1419.01f}, {4695.2f, 14.0f, -1428.8f}, 93);
        check("prado-sud", {4695.6f, 11.02f, -1413.5f}, {4683.98f, 11.32f, -1379.8f}, 82);
        check("prado-laverie", {4671.13f, 10.37f, -1446.36f}, {4668.6f, 10.4f, -1443.94f}, 92);
        check("prado-filao", {4701.01f, 10.77f, -1425.69f}, {4698.68f, 10.81f, -1428.4f}, 92);
        check("prado-imposte", {4692.0f, 14.37f, -1403.2f}, {4690.0f, 14.3f, -1397.6f}, 85);
        check("jacobins-sud", {3058.9f, 9.84f, -1054.92f}, {3067.1f, 12.02f, -1073.4f}, 88);
        check("jacobins-nord", {3101.89f, 10.1f, -1155.08f}, {3094.12f, 12.04f, -1136.81f}, 86);
        check("jacobins-axe", {3064.02f, 9.75f, -1066.86f}, {3073.09f, 11.59f, -1088.0f}, 93);
        check("jacobins-verre", {3070.33f, 11.32f, -1081.57f}, {3077.61f, 23.88f, -1099.05f}, 93);
        check("jacobins-retour", {3095.58f, 10.01f, -1140.38f}, {3079.8f, 12.18f, -1103.62f}, 82);
        check("jacobins-toits", {3077.55f, 58.35f, -1100.59f}, {3079.8f, 31.0f, -1103.62f}, 83);
        check("jacobins-front", {3104.03f, 21.22f, -1160.32f}, {3098.26f, 18.42f, -1146.62f}, 94);
        check("dauphine-henri", {3775.0f, 11.0f, 11.0f}, {3809.0f, 8.2f, 31.0f}, 79);
        check("dauphine-sud", {3842.0f, 9.5f, 77.3f}, {3861.0f, 7.0f, 104.0f}, 82);
        check("dauphine-nord", {3906.0f, 10.0f, 62.0f}, {3888.0f, 7.8f, 52.0f}, 82);
        check("dauphine-haut", {3860.0f, 91.0f, 96.0f}, {3852.0f, 7.0f, 59.0f}, 83);
        check("village-cour", {3918.58f, 12.0f, -428.0f}, {3924.88f, 10.1f, -457.0f}, 82);
        check("hongrie-est", {4155.2f, 8.96f, -745.48f}, {4142.0f, 8.65f, -746.2f}, 78);
        check("opportune-nord", {4219.65f, 10.25f, -373.35f}, {4216.0f, 10.4f, -353.48f}, 84);
        check("quentin", {4022.0f, 11.0f, -512.86f}, {4046.0f, 8.6f, -504.0f}, 82);
        check("opportune-distant", {4211.08f, 11.57f, -329.08f}, {4216.0f, 16.0f, -353.48f}, 72);
        check("opportune-arches", {4216.88f, 10.74f, -358.86f}, {4218.77f, 10.71f, -369.88f}, 82);
        check("village-devant", {3927.0f, 12.02f, -467.57f}, {3924.88f, 12.58f, -457.27f}, 66);
        check("village-entree", {3923.68f, 11.0f, -451.59f}, {3920.25f, 11.04f, -435.42f}, 81);
        check("hongrie-cour", {4129.0f, 8.86f, -746.81f}, {4116.0f, 8.49f, -747.57f}, 79);
        check("nordx-liszt", {4540.0f, 27.1f, -2373.1f}, {4555.0f, 26.8f, -2370.2f}, 80);
        check("nordx-maubeuge", {4825.0f, 30.1f, -2944.0f}, {4818.0f, 29.4f, -2925.0f}, 80);
        check("nordx-est", {5341.0f, 28.5f, -3008.05f}, {5364.0f, 27.9f, -3008.0f}, 80);
        check("nordx-canal", {5897.0f, 26.0f, -2692.8f}, {5912.0f, 25.7f, -2692.5f}, 80);
        check("nordx-nordhaut", {4965.0f, 67.0f, -2922.0f}, {4977.0f, 32.0f, -3014.0f}, 87);
        check("nordx-esthaut", {5374.0f, 47.0f, -2967.0f}, {5383.0f, 29.0f, -3020.0f}, 81);
        check("nordx-norddessous", {4961.0f, 26.0f, -2975.0f}, {4958.0f, 27.0f, -3003.0f}, 80);
        check("nordx-jaures", {5898.0f, 28.0f, -2693.0f}, {5909.0f, 31.0f, -2686.0f}, 88);
        check("nordx-fenelonbas", {4523.5f, 23.2f, -2373.0f}, {4525.0f, 25.0f, -2385.0f}, 74);
        check("nordx-bossuetbas", {4593.5f, 23.2f, -2360.0f}, {4596.0f, 25.0f, -2370.0f}, 74);
        // The portals are visible from the street clips, but the timing rings and
        // the Sport ghost only exist during the run. Capture the three race states
        // after the static views, using the same unranked driver as the inspections.
        for (int site = passage_site::grandCerf; site <= passage_site::prado; ++site) {
            const int course = trialAt(0, site);
            if (course < 0)
                throw std::runtime_error("Défi absent du passage");
            long_flight::race(p, course, [&](int state) {
                warm(state ? 12 : 54);
                const auto shot = std::string(cityTrials[course].key) + "-" + std::to_string(state) + ".png";
                if (!g.frame(true, (path / shot).string(), true))
                    throw std::runtime_error("Aperçu du défi interrompu");
            });
        }
    }
    d.verify(true);
    std::ofstream txt(out + ".txt");
    txt << "IKAROS = apercus-1\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
        << "\nVideo driver = " << d.video
        << "\nPresent = offscreen\nViewport = 1920x1200\n"
           "Internal = 2112x1320\nFullscreen = 0\nTAA = 1\nMSAA = 4\nTraffic = 1\nMap = "
        << clip::names[map] << "\nSites = " << (districtsOnly ? 2 : count) << "\nFrames = " << clip::frames
        << "\nFPS = " << clip::hz << "\nLocal light zones = " << draw.localZones()
        << "\nLocal light bytes = " << draw.localBytes() << '\n';
    txt.close();
    if (!txt)
        throw std::runtime_error("Rapport des aperçus incomplet");
    std::cout << "Rapport • " << out << ".txt\n";
}
} // namespace ik::gpu::previews
