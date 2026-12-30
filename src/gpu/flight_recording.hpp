#pragma once
#include "../freestyle.hpp"
#include "gpu/device.hpp"
#include "sound.hpp"
#include <csignal>
#include <cstdio>
#include <semaphore>
#include <thread>

namespace ik::gpu {
// Only submitted game frames enter the encoder. No audio device, desktop
// capture, screen permissions, wall-clock sampling or duplicated frames.
class FlightMovie {
    static constexpr int count = 10;
    std::array<std::vector<Uint8>, count> slots;
    std::counting_semaphore<count> freeSlots{count}, filled{0};
    int next = 0;
    bool ok = false;
    std::jthread writer;
    const std::string sound, movie;
    bool sixtyHz = false;
    void finish() {
        if (!writer.joinable())
            return;
        freeSlots.acquire();
        slots[next].clear();
        filled.release();
        writer.join();
    }

  public:
    static constexpr Uint32 width = 1920, height = 1200;
    static constexpr size_t bytes = size_t(width) * height * 4;
    // Silent visual inspection only. No desktop stream, input device or
    // audio track. The file cadence is independent of the host's clock.
    static constexpr int inspectionHz = 30;
    explicit FlightMovie(const std::string &stem) : movie("captures/" + stem + ".mp4"),
                                                   sixtyHz(stem.starts_with("verrieres-sport-") ||
                                                           stem.starts_with("cathedrale-sport-") ||
                                                           stem.starts_with("rives-seine-")) {
        if ((!sixtyHz && !stem.starts_with("inspection-")) ||
            stem.find_first_not_of("abcdefghijklmnopqrstuvwxyz-0123456789") != std::string::npos ||
            std::filesystem::exists(movie))
            throw std::runtime_error("Nom du contrôle visuel invalide");
        for (auto &slot : slots)
            slot.resize(bytes);
    }
    FlightMovie(const std::string &stamp, const std::vector<freestyle::Sample> &course)
        : sound("runs/freestyle-" + stamp + ".f32"), movie("captures/freestyle-" + stamp + ".mp4") {
        if (stamp.empty() || stamp.find_first_not_of("0123456789") != std::string::npos ||
            std::filesystem::exists(movie))
            throw std::runtime_error("Nom de capture non disponible");
        for (auto &slot : slots)
            slot.resize(bytes);
        // Same dry onboard mixer as the flight films, exactly 800 stereo
        // samples per frame. The precomputed soundtrack never drifts on pause.
        Sound mixer;
        std::array<float, 1600> pcm;
        auto *file = std::fopen(sound.c_str(), "wbx");
        if (!file)
            throw std::runtime_error("Création de la piste sonore impossible");
        bool written = true;
        for (const auto &r : course) {
            double t = r.flight.flying, end = course.size() / 60.;
            double gain = .33 * sm(0., .25, t) * (1. - sm(end - .55, end, t));
            mixer.synth(pcm.data(), 800, r.flight, true, true, gain, 0);
            if (std::fwrite(pcm.data(), 1, sizeof(pcm), file) != sizeof(pcm)) {
                written = false;
                break;
            }
        }
        if (std::fclose(file) || !written) {
            std::remove(sound.c_str());
            throw std::runtime_error("Écriture de la piste sonore impossible");
        }
    }
    void start(bool bgra, int duskFrame = 0) {
        if (sound.empty()) {
            if (!bgra && !sixtyHz)
                throw std::runtime_error("Format de contrôle incorrect");
            // Optional day-to-dusk dip in the raw frames. No retiming,
            // blending across camera paths, or second encoding generation.
            std::string dip;
            if (duskFrame >= 16) {
                const auto cut = std::to_string(duskFrame);
                dip = ",fade=t=out:s=" + std::to_string(duskFrame - 16) +
                      ":n=16:c=0x080F1C:enable='lt(n," + cut + ")',fade=t=in:s=" + cut +
                      ":n=16:c=0x080F1C:enable='gte(n," + cut + ")'";
            }
            encode(std::string("ffmpeg -v error -nostdin -n -filter_threads 2 -f rawvideo -pix_fmt ") +
                   (bgra ? "bgra" : "rgba") + " -s 1920x1200 -framerate " +
                   std::to_string(sixtyHz ? 60 : inspectionHz) +
                   " -i pipe:0 -an -vf \"scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" + dip + "\" "
                   "-colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:v libx264 "
                   "-threads:v 6 -preset veryfast -crf " + (sixtyHz ? "14" : "16") +
                   " -g 60 -movflags +faststart " +
                   movie);
            return;
        }
        // Fixed options. The only variable filename suffix is a decimal timestamp.
        const std::string cmd =
            std::string("ffmpeg -v error -nostdin -n -filter_threads 2 -f rawvideo -pix_fmt ") +
            (bgra ? "bgra" : "rgba") + " -s 1920x1200 -framerate 60 -i pipe:0 -f f32le -ar 48000 -ac 2 -i " +
            sound +
            " -vf scale=out_color_matrix=bt709:out_range=tv,format=yuv420p -colorspace bt709"
            " -color_primaries bt709 -color_trc bt709 -c:v libx264 -threads:v 6 -preset veryfast -crf 16"
            " -g 120 -c:a aac -b:a 192k -shortest -movflags +faststart -metadata title='IKAROS | Paris - "
            "Perth | FPV Freestyle' " +
            movie;
        encode(cmd);
    }

  private:
    void encode(const std::string &cmd) {
        writer = std::jthread([this, cmd] {
            // A failed encoder must not kill the simulator or block presentation.
            auto *pipe = popen(cmd.c_str(), "w");
#ifdef SIGPIPE
            sigset_t mask;
            sigemptyset(&mask);
            sigaddset(&mask, SIGPIPE);
            pthread_sigmask(SIG_BLOCK, &mask, nullptr);
#endif
            bool complete = pipe;
            for (int i = 0;; i = (i + 1) % count) {
                filled.acquire();
                const auto &slot = slots[i];
                if (slot.empty())
                    break;
                if (complete && std::fwrite(slot.data(), 1, bytes, pipe) != bytes)
                    complete = false;
                freeSlots.release();
            }
            ok = pipe && pclose(pipe) == 0 && complete;
        });
    }

  public:
    void push(const void *pixels) {
        freeSlots.acquire();
        std::memcpy(slots[next].data(), pixels, bytes);
        next = (next + 1) % count;
        filled.release();
    }
    void close() {
        finish();
        if (!ok)
            throw std::runtime_error("Échec de l'encodage FFmpeg");
        std::cout << "Vidéo • " << movie << std::endl;
    }
    ~FlightMovie() {
        finish();
        if (!sound.empty())
            std::remove(sound.c_str());
    }
};

// The swapchain is write-only. Resolve once, then use that same colour
// target for presentation and for the frame readback in the existing fence.
class FlightCapture {
    SDL_GPUDevice *dev;
    Transfer download;
    FlightMovie &movie;

  public:
    SDL_GPUTexture *image;
    unsigned submitted = 0;
    FlightCapture(SDL_GPUDevice *d, SDL_GPUTextureFormat format, FlightMovie &output)
        : dev(d), download(d, FlightMovie::bytes), movie(output) {
        SDL_GPUTextureCreateInfo ci{};
        ci.type = SDL_GPU_TEXTURETYPE_2D;
        ci.format = format;
        ci.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
        ci.width = FlightMovie::width;
        ci.height = FlightMovie::height;
        ci.layer_count_or_depth = ci.num_levels = 1;
        image = requireGPU(SDL_CreateGPUTexture(dev, &ci), "Image du vol FPV");
    }
    FlightCapture(const FlightCapture &) = delete;
    ~FlightCapture() { SDL_ReleaseGPUTexture(dev, image); }
    void copy(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *swap) {
        constexpr auto w = FlightMovie::width, h = FlightMovie::height;
        SDL_GPUBlitInfo blit{};
        blit.source = {image, 0, 0, 0, 0, w, h};
        blit.destination = {swap, 0, 0, 0, 0, w, h};
        blit.load_op = SDL_GPU_LOADOP_DONT_CARE;
        SDL_BlitGPUTexture(cmd, &blit);
        SDL_GPUTextureRegion from{image, 0, 0, 0, 0, 0, w, h, 1};
        SDL_GPUTextureTransferInfo to{download.buffer, 0, w, h};
        auto *pass = requireGPU(SDL_BeginGPUCopyPass(cmd), "Copie du vol FPV");
        SDL_DownloadFromGPUTexture(pass, &from, &to);
        SDL_EndGPUCopyPass(pass);
    }
    void send() {
        auto *bytes = requireGPU(SDL_MapGPUTransferBuffer(dev, download.buffer, false), "Pixels du vol FPV");
        movie.push(bytes);
        SDL_UnmapGPUTransferBuffer(dev, download.buffer);
        ++submitted;
    }
};
} // namespace ik::gpu
