#pragma once
#include "gpu/preview_path.hpp"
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

template <class Game> void capture(Game &g, const std::string &stamp) {
    auto &d = g.d;
    auto &p = g.pilot;
    auto &draw = g.draw;
    if (!d.offscreen || d.window || !draw.taa || draw.samples != SDL_GPU_SAMPLECOUNT_4 || !p.traffic ||
        d.color != SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM || draw.budget.profile != Budget::Extreme110 ||
        d.testWidth != 4 * clip::width || d.testHeight != 4 * clip::height)
        throw std::runtime_error("Rendu de départ hors écran indisponible");
    const int map = p.alpine() ? 2 : p.f.paris ? 0 : 1;
    const int count = int(map == 2 ? alpineSites.size() : map == 1 ? perthSites.size() : parisSites.size());
    const auto id = std::string("apercus-") + clip::names[map] + "-" + stamp;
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
    for (int site = 0; site < count; ++site) {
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
        warm(site ? 26 : 64);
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
    if (map == 0) {
        auto check = [&](const std::string &name, F eye, F aim, float angle, int preparation = 48) {
            Pose camera;
            camera.p = V(eye);
            camera.q = glm::quatLookAtRH(glm::normalize(V(aim - eye)), up);
            p.observePose(camera, 12.);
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
    }
    d.verify(true);
    std::ofstream txt(out + ".txt");
    txt << "IKAROS = apercus-1\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
        << "\nVideo driver = " << d.video
        << "\nPresent = offscreen\nViewport = 1920x1200\n"
           "Internal = 2112x1320\nFullscreen = 0\nTAA = 1\nMSAA = 4\nTraffic = 1\nMap = "
        << clip::names[map] << "\nSites = " << count << "\nFrames = " << clip::frames
        << "\nFPS = " << clip::hz << "\nLocal light zones = " << draw.localZones()
        << "\nLocal light bytes = " << draw.localBytes() << '\n';
    txt.close();
    if (!txt)
        throw std::runtime_error("Rapport des aperçus incomplet");
    std::cout << "Rapport • " << out << ".txt\n";
}
} // namespace ik::gpu::previews
