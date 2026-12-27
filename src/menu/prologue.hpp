#pragma once
#include "cinema_choice.hpp"
#include "launch_settings.hpp"
#include "resources.hpp"
#include <SDL3/SDL.h>
#include <array>
#include <cmath>
#include <memory>
#include <iostream>
#if defined(__linux__) && !defined(IKAROS_NO_VIDEO) &&                                                       \
    __has_include(<dav1d/dav1d.h>) && __has_include(<vorbis/vorbisfile.h>)
#define IKAROS_PROLOGUE
#include <dav1d/dav1d.h>
#include <vorbis/vorbisfile.h>
#endif

namespace ik::menu::cinema {
inline bool skip(const SDL_Event &e) {
    return (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat &&
            (e.key.key == SDLK_ESCAPE || e.key.key == SDLK_SPACE)) ||
           (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button == SDL_GAMEPAD_BUTTON_EAST) ||
           e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_FINGER_DOWN;
}
inline SDL_FRect fit(int w, int h) {
    float scale = std::min(w / 16.f, h / 9.f);
    return {(w - 16 * scale) * .5f, (h - 9 * scale) * .5f, 16 * scale, 9 * scale};
}
inline bool diagnostic() {
    return SDL_getenv("IKAROS_PROLOGUE_TRACE") != nullptr;
}
inline void trace(SDL_Renderer *renderer, const char *phase) {
    if (!diagnostic())
        return;
    const char *name = "?";
#if SDL_VERSION_ATLEAST(3, 4, 0)
    if (auto *dev = SDL_GetGPURendererDevice(renderer);
        dev && std::string_view(SDL_GetGPUDeviceDriver(dev)) == "vulkan")
        name = SDL_GetStringProperty(SDL_GetGPUDeviceProperties(dev), SDL_PROP_GPU_DEVICE_NAME_STRING, "?");
#endif
    std::cerr << "FirstFlight " << phase << " | " << SDL_GetCurrentVideoDriver() << " | "
              << SDL_GetRendererName(renderer) << " | " << name << " | " << SDL_GetTicksNS() << std::endl;
}
enum State { Waiting, Frame, End, Failed };
inline constexpr int duration = 78;
#ifdef IKAROS_PROLOGUE
// Only load the libraries when projecting. A binary copied to another Linux machine
// still starts and displays its static preparation card without either library.
struct Module {
    SDL_SharedObject *lib;
    explicit Module(const char *file) : lib(SDL_LoadObject(file)) {}
    template <typename T> T symbol(const char *s) const {
        return lib ? reinterpret_cast<T>(SDL_LoadFunction(lib, s)) : nullptr;
    }
    ~Module() {
        if (lib)
            SDL_UnloadObject(lib);
    }
};
#define IK_BIND(module, name) decltype(&::name) name = module.symbol<decltype(&::name)>(#name)
#define IK_STRING1(x) #x
#define IK_STRING(x) IK_STRING1(x)
struct Decoder {
    Module video{"libdav1d.so." IK_STRING(DAV1D_API_VERSION_MAJOR)};
    IK_BIND(video, dav1d_default_settings);
    IK_BIND(video, dav1d_open);
    IK_BIND(video, dav1d_data_create);
    IK_BIND(video, dav1d_data_unref);
    IK_BIND(video, dav1d_send_data);
    IK_BIND(video, dav1d_get_picture);
    IK_BIND(video, dav1d_picture_unref);
    IK_BIND(video, dav1d_close);
    Dav1dContext *decoder = nullptr;
    std::ifstream bytes;
    SDL_Texture *texture = nullptr;
    int width = 0, height = 0;
    ~Decoder() {
        if (decoder)
            dav1d_close(&decoder);
        SDL_DestroyTexture(texture);
    }
    bool open(SDL_Renderer *r, const char *file, int length) {
        if (!dav1d_default_settings || !dav1d_open || !dav1d_data_create || !dav1d_data_unref ||
            !dav1d_send_data || !dav1d_get_picture || !dav1d_picture_unref || !dav1d_close)
            return false;
        // Fixed format: 8-bit 4:2:0 AV1 in IVF, one temporal unit per tick.
        std::array<unsigned char, 32> h{};
        bytes.open(resource(file), std::ios::binary);
        if (!bytes.read(reinterpret_cast<char *>(h.data()), h.size()) ||
            memcmp(h.data(), "DKIF\0\0 \0AV01", 12))
            return false;
        auto get32 = [&](int i) {
            return unsigned(h[i]) | (h[i + 1] << 8) | (h[i + 2] << 16) | (unsigned(h[i + 3]) << 24);
        };
        width = h[12] + 256 * h[13];
        height = h[14] + 256 * h[15];
        if (!width || width > 1280 || 9 * width != 16 * height || get32(16) != 30 || get32(20) != 1 ||
            get32(24) != unsigned(length))
            return false;
        Dav1dSettings opt;
        dav1d_default_settings(&opt);
        opt.n_threads = 1;
        opt.max_frame_delay = 1;
        opt.frame_size_limit = 1280 * 720;
        opt.apply_grain = 0;
        if (dav1d_open(&decoder, &opt))
            return false;
        auto prop = SDL_CreateProperties();
        SDL_SetNumberProperty(prop, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_IYUV);
        SDL_SetNumberProperty(prop, SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER, SDL_TEXTUREACCESS_STREAMING);
        SDL_SetNumberProperty(prop, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, width);
        SDL_SetNumberProperty(prop, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, height);
        SDL_SetNumberProperty(prop, SDL_PROP_TEXTURE_CREATE_COLORSPACE_NUMBER, SDL_COLORSPACE_BT709_LIMITED);
        texture = SDL_CreateTextureWithProperties(r, prop);
        SDL_DestroyProperties(prop);
        return texture;
    }
    bool next(bool upload) {
        unsigned char header[12];
        if (!bytes.read(reinterpret_cast<char *>(header), 12))
            return false;
        uint32_t size = header[0] | (header[1] << 8) | (header[2] << 16) | (uint32_t(header[3]) << 24);
        if (!size || size > 4 * 1024 * 1024)
            return false;
        Dav1dData data{};
        auto *p = dav1d_data_create(&data, size);
        if (!p)
            return false;
        bool sent = bytes.read(reinterpret_cast<char *>(p), size) && dav1d_send_data(decoder, &data) == 0;
        dav1d_data_unref(&data);
        Dav1dPicture pic{};
        if (!sent || dav1d_get_picture(decoder, &pic))
            return false;
        bool ok = pic.p.bpc == 8 && pic.p.w == width && pic.p.h == height &&
                  pic.p.layout == DAV1D_PIXEL_LAYOUT_I420;
        const auto channel = [&](int n) { return static_cast<const Uint8 *>(pic.data[n]); };
        if (ok && upload)
            ok = SDL_UpdateYUVTexture(texture, nullptr, channel(0), pic.stride[0], channel(1), pic.stride[1],
                                      channel(2), pic.stride[1]);
        dav1d_picture_unref(&pic);
        return ok;
    }
};
struct Audio {
    Module sound{"libvorbisfile.so.3"};
    IK_BIND(sound, ov_fopen);
    IK_BIND(sound, ov_info);
    IK_BIND(sound, ov_clear);
    IK_BIND(sound, ov_read_float);
    IK_BIND(sound, ov_pcm_total);
    OggVorbis_File file{};
    bool active = false;
    float gain = 0;
    SDL_AudioStream *stream = nullptr;
    int sample = 0;
    static constexpr int length = 32000 * duration;
    bool started = false;
    ~Audio() {
        if (stream) {
            SDL_SetAudioStreamGain(stream, 0);
            SDL_DestroyAudioStream(stream);
        }
        if (active)
            ov_clear(&file);
    }
    bool open(const LaunchSettings &s) {
        if (!ov_fopen || !ov_info || !ov_clear || !ov_read_float || !ov_pcm_total)
            return false;
        // The studio master is a complete mix. Never add the old score or motors to it.
        bool music = s.music != 1 && s.musicVolume > 0;
        gain = .01f * s.volume * (music ? .01f * s.musicVolume : 1.f);
        auto path = resource(music ? "docs/v116/film.ogg" : "docs/v116/ambiances.ogg");
        if (ov_fopen(path.c_str(), &file))
            return false;
        active = true;
        auto info = ov_info(&file, -1);
        if (!info || info->rate != 32000 || info->channels != 2 || ov_pcm_total(&file, -1) != length)
            return false;
        if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_InitSubSystem(SDL_INIT_AUDIO))
            return true;
        const SDL_AudioSpec spec{SDL_AUDIO_F32, 2, 32000};
        stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        return true;
    }
    bool pump() {
        if (!stream)
            return true;
        while (sample < length && SDL_GetAudioStreamQueued(stream) < 3200 * 8) {
            const int count = std::min(800, length - sample);
            float mix[1600];
            for (int pos = 0; pos < count;) {
                float **src = nullptr;
                int section = 0;
                long n = ov_read_float(&file, &src, count - pos, &section);
                if (n <= 0 || section != 0)
                    return false;
                for (int i = 0; i < n; ++i)
                    for (int c = 0; c < 2; ++c)
                        mix[2 * (i + pos) + c] = src[c][i] * gain;
                pos += n;
            }
            if (!SDL_PutAudioStreamData(stream, mix, 8 * count))
                return false;
            sample += count;
        }
        if (!started)
            started = SDL_ResumeAudioStreamDevice(stream);
        return true;
    }
};
#undef IK_BIND
#undef IK_STRING
#undef IK_STRING1
#endif

struct Player {
    static constexpr int length = duration * 30;
    int decoded = 0, dropped = 0, shown = 0;
    Uint64 epoch = 0;
    ~Player() {
        if (diagnostic())
            std::cerr << "FirstFlight frames " << shown << " dropped " << dropped << std::endl;
    }
#ifdef IKAROS_PROLOGUE
    std::unique_ptr<Decoder> movie;
    std::unique_ptr<Audio> audio;
    bool open(SDL_Renderer *r, const LaunchSettings &s) {
        decoded = 0;
        epoch = 0;
        movie = std::make_unique<Decoder>();
        if (!movie->open(r, "docs/v116/film.ivf", length))
            return false;
        audio.reset();
        if (!s.muted && s.volume > 0) {
            audio = std::make_unique<Audio>();
            if (!audio->open(s))
                return false;
        }
        if (diagnostic())
            std::cerr << "FirstFlight media film.ivf " << movie->width << "x" << movie->height << " 30fps "
                      << (!audio || !audio->stream ? "silent" : s.music == 1 || !s.musicVolume ? "ambience" : "mix")
                      << std::endl;
        return true;
    }
    State tick(SDL_Renderer *r, const LaunchSettings &s, bool repeat) {
        Uint64 now = SDL_GetTicksNS();
        int due = epoch ? int((now - epoch) * 30 / 1000000000) : 0;
        if (due >= length) {
            if (!repeat)
                return End;
            // The final reflection matches the opening shot of this cut.
            if (!open(r, s))
                return Failed;
            due = 0;
        }
        if (decoded > due)
            return Waiting;
        // Cap work per event loop, even if the machine resumed from sleep.
        if (due - decoded > 18)
            return Failed;
        for (int i = 0; i < 3 && decoded <= due; ++i) {
            bool display = decoded == due;
            if (!movie->next(display))
                return Failed;
            ++decoded;
            if (!display) {
                ++dropped;
                continue;
            }
            if (audio && !audio->pump())
                return Failed;
            if (!epoch)
                epoch = SDL_GetTicksNS();
            ++shown;
            return Frame;
        }
        return Waiting;
    }
    int delay() const {
        auto now = SDL_GetTicksNS();
        auto target = epoch + Uint64(decoded) * 1000000000 / 30;
        return int(now >= target ? 0 : std::min<Uint64>((target - now + 999999) / 1000000, 34));
    }
    bool paint(SDL_Renderer *r, int hbar = 0) {
        int w = 0, h = 0;
        if (!SDL_GetRenderOutputSize(r, &w, &h) || h <= hbar)
            return false;
        auto frame = fit(w, h - hbar);
        SDL_SetRenderDrawColor(r, 5, 12, 22, 255);
        return SDL_RenderClear(r) && SDL_RenderTexture(r, movie->texture, nullptr, &frame);
    }
    void hush() {
        if (audio && audio->stream)
            SDL_SetAudioStreamGain(audio->stream, 0);
    }
#else
    bool open(SDL_Renderer *, const LaunchSettings &) { return false; }
    State tick(SDL_Renderer *, const LaunchSettings &, bool) { return Failed; }
    int delay() const { return 0; }
    bool paint(SDL_Renderer *, int = 0) { return false; }
    void hush() {}
#endif
};
} // namespace ik::menu::cinema
