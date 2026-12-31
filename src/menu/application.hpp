#pragma once
#include "first_flight_study.hpp"
#include "control.hpp"
#include "rcn3/bridge.hpp"
#include "gamepad_identity.hpp"
#include "startup.hpp"
#include "prepare_pipe.hpp"
#include "prologue.hpp"
#include <iostream>
#include <optional>

namespace ik::menu {
namespace fs = std::filesystem;
inline bool vulkanBuild(const fs::path &dir) {
#ifdef IKAROS_MENU_VULKAN
    return !SDL_GetHintBoolean("IKAROS_DISABLE_VULKAN", false) &&
           access((dir / "ikaros_gpu").c_str(), X_OK) == 0 &&
           access((dir / "gpu/city.vert.spv").c_str(), R_OK) == 0;
#else
    (void)dir;
    return false;
#endif
}

// Run only a sibling binary and pass fixed arguments, never a shell command.
// Audio and pad are released before spawning. The launch surface goes
// away on the first visible frame, or immediately without progress support.
enum class Outcome { Normal, Recovered, Failed, BothFailed };
struct Window;
inline int runChild(const char **args, Window *app, bool vk, bool retry, bool &presented);
inline Outcome runGame(const fs::path &dir, Settings &config, bool deck, int action, Window *app = nullptr) {
    const bool gpu = config.engine && action == Launch;
    const auto tool = std::to_string(action);
    bool presented = false;
    auto run = [&](bool vk, bool retry) {
        const auto binary = dir / (vk ? "ikaros_gpu" : "ikaros");
        const char *args[5]{};
        int i = 0;
        args[i++] = binary.c_str();
        if (deck && !vk)
            args[i++] = "--deck";
        args[i++] = retry ? "--fallback-gl" : "--configured";
        if (action >= FirstTool)
            args[i++] = tool.c_str();
        else if (action == Launch && config.intro != Settings::None)
            args[i++] = Settings::introArgs[config.intro];
        return runChild(args, action == Launch ? app : nullptr, vk, retry, presented);
    };
    // The launcher saved the entire plan before spawning the game. Reload the
    // same snapshot as the camera so a later save from a second launcher is
    // not silently overwritten when this window is closed.
    auto returned = [&](Outcome result) {
        if (std::ifstream(Settings::file))
            config = Settings::load();
        return result;
    };
    const int code = run(gpu, false);
    if (!code)
        return returned(Outcome::Normal);
    // 126/127 are executable and loader failures. Never retry a signal,
    // a wait error, a tool or a game error after the first image.
    if (presented || !gpu || !config.canFallbackGL() ||
        (code != Settings::startupFailure && code != 126 && code != 127))
        return returned(Outcome::Failed);
    std::cerr << tr("IKAROS • Vulkan indisponible, démarrage avec OpenGL.",
                    "IKAROS • Vulkan unavailable, starting OpenGL.")
              << '\n';
    return returned(run(false, true) == 0 ? Outcome::Recovered : Outcome::BothFailed);
}

struct Desktop {
    Desktop() {
        SDL_SetAppMetadata("IKAROS", nullptr, "io.github.Nide96.IKAROS");
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5, "1");
        if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS))
            throw std::runtime_error(SDL_GetError());
        SDL_InitSubSystem(SDL_INIT_GAMEPAD);
    }
    ~Desktop() { SDL_Quit(); }
    Desktop(const Desktop &) = delete;
};
struct Window : Controls {
    Desktop desktop;
    rcn3::Bridge dji{rcn3::Bridge::requested()};
    Artwork art;
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    SDL_Texture *texture = nullptr;
    SDL_Texture *video = nullptr;
    SitePreview film;
    unsigned lastAction = 0;
    Uint64 nextRadioPoll = 0;
    SDL_FRect screen{};
    bool upload = false;
    SDL_Gamepad *controller = nullptr;
    std::optional<rc::Profile> savedSwitches;
    std::vector<Hit> hits;
    float mouseX = -1, mouseY = -1, ux = 1, uy = 1;
    int stick[2]{};
    bool panning = false;
    std::optional<Hit> pendingStreet;
    float pressX = 0, pressY = 0;
    bool dirty = true, padHints = false, deckHost;
    GamepadIdentity identity{};
    Window(Settings config, bool vk, bool deck = false) : Controls(config, vk), deckHost(deck) {
        m.djiState = dji.state();
        if (m.djiState != rcn3::State::Disabled)
            m.djiModel = rcn3::model();
        SDL_Rect area{};
        float size = 1;
        if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &area))
            size = std::clamp(std::min((area.w - 24) / 1280.f, (area.h - 56) / 800.f), .60f, 1.f);
        // Wayland need not expose a writable window framebuffer. Let SDL choose
        // a presentation backend instead of requiring a native CPU surface.
        // Request fullscreen before Wayland maps the window. Otherwise a
        // tiling compositor can put the menu next to the launching terminal.
        const auto flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY |
                           (m.s.fullscreen ? SDL_WINDOW_FULLSCREEN : 0);
        if (!SDL_CreateWindowAndRenderer("IKAROS", int(1280 * size), int(800 * size), flags, &window,
                                         &renderer))
            throw std::runtime_error(std::string("SDL · ") + SDL_GetCurrentVideoDriver() + " · " +
                                     SDL_GetError());
        SDL_SetWindowMinimumSize(window, std::min(880, int(1280 * size)), std::min(540, int(800 * size)));
        findPad();
    }
    void releaseInput() {
        preview.stop();
        m.usb.open = false;
        m.monitor.reset();
        if (m.tab == RadioTab)
            m.radio.leave();
        if (controller) {
            SDL_CloseGamepad(controller);
            controller = nullptr;
        }
        dji.stop();
        if (const auto systems = SDL_WasInit(SDL_INIT_GAMEPAD | SDL_INIT_AUDIO))
            SDL_QuitSubSystem(systems);
    }
    void releaseWindow() {
        if (!window)
            return;
        // The renderer owns both textures. Do not retain a hidden GPU
        // surface or a Wayland window during the flight.
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        window = nullptr;
        renderer = nullptr;
        texture = video = nullptr;
        // A flight can last hours. Release decoded menu art while waiting.
        for (auto &photo : art.photo)
            photo = {};
        art.charts = {};
        art.references = {};
        art.personal = {};
        film.select({}, 0);
        std::vector<uint8_t>().swap(film.pixels);
    }
    ~Window() {
        releaseInput();
        releaseWindow();
    }
    // Outside the Radio tab keep ordinary gamepad navigation, except for
    // explicitly assigned flight switches. No profile I/O during polling.
    void syncSwitches() {
        savedSwitches.reset();
        if (!controller)
            return;
        const auto key = rc::selected();
        if (key.empty())
            return;
        for (const auto &device : rc::devices({SDL_GetGamepadID(controller)})) {
            rc::Profile profile;
            if (device.key == key && rc::load(device, profile))
                savedSwitches.emplace().switches = profile.switches;
        }
    }
    void findPad() {
        if (controller || !SDL_WasInit(SDL_INIT_GAMEPAD))
            return;
        int n = 0;
        auto *ids = SDL_GetGamepads(&n);
        for (int i = 0; i < n && !controller; ++i)
            controller = SDL_OpenGamepad(ids[i]);
        SDL_free(ids);
        padHints = controller != nullptr;
        identity = identifyGamepad(controller, deckHost);
        syncSwitches();
        dirty = true;
    }
    std::string guide;
    int paintedCity = -1;
    void paint(StartupView *startup = nullptr) {
        dirty = false;
        const bool search = !startup && (m.chartOpen() || m.editingDestination) && m.typing;
        if (search != SDL_TextInputActive(window)) {
            if (search)
                SDL_StartTextInput(window);
            else
                SDL_StopTextInput(window);
        }
        if (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED)
            return;
        int w = 0, h = 0, pw = 0, ph = 0;
        if (!SDL_GetWindowSize(window, &w, &h) || !SDL_GetRenderOutputSize(renderer, &pw, &ph))
            throw std::runtime_error(SDL_GetError());
        if (w < 1 || h < 1 || pw < 1 || ph < 1)
            return;
        if (!texture || texture->w != pw || texture->h != ph) {
            if (texture)
                SDL_DestroyTexture(texture);
            texture =
                SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, pw, ph);
            if (!texture || !SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE))
                throw std::runtime_error(SDL_GetError());
        }
        if (startup) {
            screen = {};
            return uploadCanvas(startup->frame(art, pw, ph, m.s));
        }
        Canvas c{art, pw, ph};
        ux = c.w / w;
        uy = c.h / h;
        View v{m, c};
        v.clipState = film.key == m.previewSite() ? film.state : SitePreview::Pending;
        v.mouseX = mouseX;
        v.mouseY = mouseY;
        v.controllerConnected = controller != nullptr;
        v.pad = padHints;
        v.sony = controller && !identity.xbox;
        v.dualSense = identity.dualSense;
        v.notice = notice;
        if (preview.player)
            v.previewName = preview.player->name();
        v.draw();
        if (!guide.empty()) {
            c.box({0, 0, c.w, 74}, ink);
            c.box({0, 70, c.w, 4}, mint);
            c.label(guide, c.w / 2, 45, 24, mint, Bold, .5f, 0, c.w - 32);
        }
        paintedCity = m.chartOpen() ? m.chartMap : -1;
        hits = std::move(v.hits);
        screen = {};
        for (const Hit &hit : hits)
            if (hit.kind == ClipArea) {
                const Rect b = hit.rect;
                screen = {float(c.px(b.x)), float(c.px(b.y)), float(c.px(b.x + b.w) - c.px(b.x)),
                          float(c.px(b.y + b.h) - c.px(b.y))};
            }
        uploadCanvas(c);
        // Only a successfully presented, usable home starts the clock.
        static bool firstHome = true;
        if (!startup && m.home >= 0 && firstHome) {
            firstHome = false;
            study::note("home");
        }
    }
    void uploadCanvas(Canvas &c) {
        c.makeOpaque();
        if (!SDL_UpdateTexture(texture, nullptr, c.pixels.data(), c.width * int(sizeof(Color))))
            throw std::runtime_error(SDL_GetError());
        present();
    }
    // Keep the map, text, controls and hit boxes untouched between movie frames.
    void present() {
        if (!texture || !SDL_RenderClear(renderer) || !SDL_RenderTexture(renderer, texture, nullptr, nullptr))
            throw std::runtime_error(SDL_GetError());
        if (screen.w > 0 && film.shown && m.previewSite() == film.key) {
            if (!video) {
                video = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_BGRA32, SDL_TEXTUREACCESS_STREAMING,
                                          clip::width, clip::height);
                upload = true;
            }
            if (!video ||
                (upload && !SDL_UpdateTexture(video, nullptr, film.pixels.data(), clip::width * 4)) ||
                !SDL_RenderTexture(renderer, video, nullptr, &screen)) {
                film.unavailable();
                dirty = true;
            } else {
                upload = false;
                SDL_FRect progress{screen.x, screen.y + screen.h - 2, screen.w * film.shown / clip::frames,
                                   2};
                SDL_SetRenderDrawColor(renderer, 119, 241, 216, 255);
                SDL_RenderFillRect(renderer, &progress);
            }
        }
        if (!SDL_RenderPresent(renderer))
            throw std::runtime_error(SDL_GetError());
        finishPreparation();
    }
    void animate(uint64_t now) {
        const auto hidden =
            SDL_GetWindowFlags(window) & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN | SDL_WINDOW_OCCLUDED);
        if (m.usb.poll() && m.monitor) {
            m.rebuild();
            dirty = true;
        }
        if (m.requestDji) {
            if (!*m.requestDji)
                dji.enable(false);
            else if (!dji.select(m.djiModel)) {
                notice = tr("Impossible d’activer ce modèle.", "Could not enable this model.");
                m.djiModel = dji.state() == rcn3::State::Disabled ? rcn3::Model::Auto : rcn3::model();
                m.rebuild();
            }
            m.requestDji.reset();
            nextRadioPoll = 0;
        }
        if (m.tab != RadioTab)
            dji.stop();
        if (m.tab == RadioTab && now >= nextRadioPoll) {
            nextRadioPoll = now + (hidden ? 250 : 25);
            dji.tick();
            if (!hidden) {
                const auto state = dji.state();
                if (m.radio.tick() || m.djiState != state) {
                    m.djiState = state;
                    if (m.monitor)
                        m.monitor->select(m.radio.list);
                    m.rebuild();
                    dirty = true;
                }
                if (m.monitor)
                    dirty |= m.monitor->sample();
            }
        }
        const auto old = film.state;
        dirty |= film.select(hidden ? clip::Key{} : m.previewSite(), now);
        if (lastAction != clipAction)
            film.toggle(now);
        lastAction = clipAction;
        const bool changed = film.update(now);
        dirty |= film.state != old;
        upload |= changed;
        if (!dirty && changed && texture)
            present();
    }
    int hover(float x, float y) const {
        for (int i = int(hits.size()) - 1; i >= 0; --i)
            if (hits[i].rect.contains(x, y))
                return i;
        return -1;
    }
    void pointer(float x, float y) {
        const int before = hover(mouseX, mouseY);
        if (pendingStreet) {
            if (std::hypot(x * ux - pressX, y * uy - pressY) <= 4)
                return;
            pendingStreet.reset();
        }
        if (panning && m.chartOpen() && m.zoom && x >= 0 && y >= 0) {
            m.panX += mouseX - x * ux;
            m.panY += mouseY - y * uy;
            mouseX = x * ux;
            mouseY = y * uy;
            dirty = true;
            return;
        }
        mouseX = x * ux;
        mouseY = y * uy;
        if (drag >= 0)
            slide(mouseX);
        const int over = hover(mouseX, mouseY);
        if (over >= 0 && m.photoMenu >= 0 && hits[over].kind == PhotoTile) {
            m.photoCursor = hits[over].index;
            m.photoMenu = 0;
        }
        if (over >= 0 && hits[over].kind == MysteryKey) {
            const int key = hits[over].index;
            if (m.photoMenu >= 0) {
                if (key == SDLK_J || key == SDLK_H)
                    m.photoMenu = key == SDLK_H ? 1 : 0;
            } else if (m.home >= 0 && !m.passportPage && m.intro == Settings::None) {
                for (int i = 0; i < int(std::size(Model::homeKeys)); ++i)
                    if (key == int(Model::homeKeys[i]))
                        m.home = i;
            }
        }
        // Keep Enter/A in sync with what the user sees. Moving across a pin
        // should never slide the map out from under the pointer.
        if (m.hasMatch() && !m.pinned && !m.typing && paintedCity == m.chartMap && over >= 0 &&
            (hits[over].kind == Marker || hits[over].kind == Pick || hits[over].kind == ChartTrial)) {
            int index = hits[over].index;
            dirty |= m.popup != index;
            m.focusSite(index, hits[over].kind == Pick);
        } else if (m.previewSite().map == 2 && over >= 0 && hits[over].kind == Pick &&
                   hits[over].index < int(alpineSites.size())) {
            dirty |= m.popup != hits[over].index;
            m.popup = hits[over].index;
        }
        dirty |= drag >= 0 || before != over;
    }
    void event(const SDL_Event &e) {
        const int wasFullscreen = m.s.fullscreen;
        const bool onRadioTab = m.tab == RadioTab;
        switch (e.type) {
        case SDL_EVENT_DROP_FILE:
            if (e.drop.data)
                dropGhost(e.drop.data);
            break;
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            result = Leave;
            return;
        case SDL_EVENT_RENDER_DEVICE_RESET:
            if (video) {
                SDL_DestroyTexture(video);
                video = nullptr;
            }
            if (texture) {
                SDL_DestroyTexture(texture);
                texture = nullptr;
            }
            dirty = true;
            return;
        case SDL_EVENT_RENDER_TARGETS_RESET:
        case SDL_EVENT_WINDOW_RESTORED:
        case SDL_EVENT_WINDOW_EXPOSED:
        case SDL_EVENT_WINDOW_RESIZED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            dirty = true;
            return;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            pendingStreet.reset();
            panning = false;
            drag = -1;
            stick[0] = stick[1] = 0;
            return;
        case SDL_EVENT_WINDOW_MOUSE_LEAVE:
            if (drag < 0)
                pointer(-1, -1);
            return;
        case SDL_EVENT_MOUSE_MOTION:
            pointer(e.motion.x, e.motion.y);
            return;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            // A drag is a pan, never a request to change streets.
            if (pendingStreet && e.button.button == SDL_BUTTON_LEFT &&
                std::hypot(e.button.x * ux - pressX, e.button.y * uy - pressY) <= 4 && m.canPickStreet()) {
                click(*pendingStreet, pressX, pressY);
                dirty = true;
            }
            pendingStreet.reset();
            panning = false;
            drag = -1;
            return;
        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            pendingStreet.reset();
            if (e.button.button == SDL_BUTTON_RIGHT) {
                key(SDLK_ESCAPE);
                break;
            }
            if (e.button.button != SDL_BUTTON_LEFT)
                return;
            if (dirty)
                paint();
            pointer(e.button.x, e.button.y);
            int i = hover(mouseX, mouseY);
            panning = m.chartOpen() && m.zoom && i >= 0 && hits[i].kind == ChartArea;
            if (i >= 0 && hits[i].kind == ChartArea && m.canPickStreet()) {
                pendingStreet = hits[i];
                pressX = mouseX;
                pressY = mouseY;
            } else if (i >= 0)
                click(hits[i], mouseX, mouseY);
            break;
        }
        case SDL_EVENT_MOUSE_WHEEL: {
            if (!e.wheel.y)
                return;
            if (dirty)
                paint();
            // Keyboard and controller navigation hide the hover cursor. SDL
            // still provides the current position even without a motion event.
            if (drag >= 0)
                return;
            pointer(e.wheel.mouse_x, e.wheel.mouse_y);
            int delta = e.wheel.y < 0 ? 1 : -1;
            if (e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED)
                delta = -delta;
            if (m.passportPage) {
                m.passportPage->move(delta);
                break;
            }
            if (m.photoMenu >= 0)
                break;
            if (m.mysteryBook()) {
                if (!m.compareShot)
                    m.browseMystery(m.s.mysteryId + delta, m.s.mysteryLevel);
            } else if (m.street.open()) {
                if (m.editingDestination)
                    m.moveSuggestion(delta);
                else
                    m.street.zoomBy(-delta);
            } else if (m.chartOpen()) {
                const int i = hover(mouseX, mouseY);
                if (i >= 0 && (hits[i].kind == ChartArea || hits[i].kind == ChartStreet || hits[i].kind == Marker || hits[i].kind == Zoom)) {
                    m.zoomBy(-delta);
                    mouseX = mouseY = -1;
                } else {
                    m.move(delta);
                    mouseX = mouseY = -1;
                }
            } else if (m.popup >= 0)
                m.move(delta);
            else {
                const int i = hover(mouseX, mouseY);
                if (i < 0)
                    return;
                const auto &h = hits[i];
                if (h.kind != RowBody && h.kind != Decrease && h.kind != Increase && h.kind != Scale &&
                    h.kind != SetEngine)
                    return;
                m.row = h.kind == SetEngine ? 0 : h.index;
                m.change(m.rows[m.row].slider() ? -delta : delta);
                syncAudio();
            }
            notice.clear();
            break;
        }
        case SDL_EVENT_GAMEPAD_ADDED:
            findPad();
            return;
        case SDL_EVENT_GAMEPAD_REMAPPED:
            if (controller && e.gdevice.which == SDL_GetGamepadID(controller)) {
                identity = identifyGamepad(controller, deckHost);
                dirty = true;
            }
            return;
        case SDL_EVENT_GAMEPAD_REMOVED:
            if (controller && e.gdevice.which == SDL_GetGamepadID(controller)) {
                SDL_CloseGamepad(controller);
                controller = nullptr;
                stick[0] = stick[1] = 0;
                findPad();
            }
            return;
        case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
        case SDL_EVENT_JOYSTICK_BUTTON_UP:
            // Momentary buttons may be released between two live panel refreshes.
            if (m.monitor)
                dirty |= m.monitor->press(e.jbutton);
            if (m.tab == RadioTab && m.radio.captureButton(e.jbutton)) {
                m.rebuild();
                dirty = true;
            }
            return;
        case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
            if (!controller || e.gaxis.which != SDL_GetGamepadID(controller) ||
                e.gaxis.axis > SDL_GAMEPAD_AXIS_LEFTY)
                return;
            const int a = e.gaxis.axis, v = e.gaxis.value;
            // Moving a stick for calibration must never change the selected row or device.
            if (m.tab == RadioTab) {
                stick[a] = std::abs(v) < 10500 ? 0 : v < 0 ? -1 : 1;
                return;
            }
            if (std::abs(v) < 10500)
                stick[a] = 0;
            // Fast reversals can jump across the centre between two samples.
            const int direction = v < 0 ? -1 : 1;
            if (std::abs(v) < 20500 || stick[a] == direction)
                return;
            stick[a] = direction;
            key(a == SDL_GAMEPAD_AXIS_LEFTY ? (v < 0 ? SDLK_UP : SDLK_DOWN)
                                            : (v < 0 ? SDLK_LEFT : SDLK_RIGHT));
            break;
        }
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN: {
            // A tested pad must not also toggle RC-N, leave diagnostics or navigate.
            if (m.monitor && m.monitor->testing(e.gbutton.which))
                return;
            if (!controller || e.gbutton.which != SDL_GetGamepadID(controller)) {
                if (m.monitor && controller && m.monitor->testing(SDL_GetGamepadID(controller)))
                    pad(e.gbutton.button);
                break;
            }
            // A learned flight switch (including Start or a D-pad button)
            // must not double as a launcher shortcut during setup.
            const auto button = SDL_GamepadButton(e.gbutton.button);
            if (onRadioTab ? m.radio.consumes(controller, button)
                           : savedSwitches && rc::reservesButton(controller, button, *savedSwitches))
                return;
            pad(e.gbutton.button);
            break;
        }
        case SDL_EVENT_TEXT_INPUT:
            if (e.text.text)
                searchText(e.text.text);
            break;
        case SDL_EVENT_KEY_DOWN:
            if (m.chartOpen() && !m.typing && e.key.key == SDLK_F && (e.key.mod & SDL_KMOD_CTRL))
                m.typing = m.chartList = true;
            else if (e.key.key == SDLK_F11 && !e.key.repeat)
                m.s.fullscreen = !m.s.fullscreen;
            // Same physical number row on French AZERTY and English QWERTY.
            else if (e.key.scancode >= SDL_SCANCODE_1 && e.key.scancode <= SDL_SCANCODE_4)
                key(SDLK_1 + e.key.scancode - SDL_SCANCODE_1, false, e.key.repeat);
            else
                key(e.key.key, (e.key.mod & SDL_KMOD_SHIFT) != 0, e.key.repeat);
            break;
        default:
            return;
        }
        if (onRadioTab && m.tab != RadioTab)
            syncSwitches();
        if (wasFullscreen != m.s.fullscreen) {
            if (!SDL_SetWindowFullscreen(window, m.s.fullscreen)) {
                m.s.fullscreen = wasFullscreen;
                notice = tr("Changement de fenêtre impossible.", "Could not change window mode.");
            }
            drag = -1;
            mouseX = mouseY = -1;
        }
        if (e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
            e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION) {
            padHints = e.type != SDL_EVENT_KEY_DOWN;
            drag = -1;
            mouseX = mouseY = -1;
        } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_WHEEL)
            padHints = false;
        dirty = true;
    }
    void watch() {
        replayFilm=false;
        preview.stop();
        m.playing=false;
        notice.clear();
        dirty=true;
        cinema::Player show;
        bool ok=show.open(renderer,m.s);
        bool leave=false;
        while(ok && !leave){
            auto state=show.tick(renderer,m.s,false);
            if(state==cinema::End)break;
            if(state==cinema::Failed || (state==cinema::Frame && (!show.paint(renderer)||!SDL_RenderPresent(renderer)))){ok=false;break;}
            SDL_Event e{};
            if(SDL_WaitEventTimeout(&e,show.delay()))do{
                if(e.type==SDL_EVENT_QUIT || e.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED){result=Leave;return;}
                if(cinema::skip(e))leave=true;
                if(e.type==SDL_EVENT_GAMEPAD_ADDED || e.type==SDL_EVENT_GAMEPAD_REMOVED ||
                   e.type==SDL_EVENT_RENDER_DEVICE_RESET)event(e);
                if(e.type==SDL_EVENT_RENDER_DEVICE_RESET)ok=false;
            }while(SDL_PollEvent(&e));
        }
        show.hush();
        if(!ok)notice=tr("Film indisponible sur cette installation.","Film unavailable on this installation.");
    }
    int run() {
        while (result == Stay) {
            if(replayFilm){watch(); if(result!=Stay)break;}
            animate(SDL_GetTicks());
            if (dirty)
                paint();
            SDL_Event e{};
            int delay = dirty ? 0 : film.delay(SDL_GetTicks());
            if (m.tab == RadioTab) {
                const auto now = SDL_GetTicks();
                const int next = nextRadioPoll > now ? int(nextRadioPoll - now) : 0;
                delay = delay < 0 ? next : std::min(delay, next);
            }
            if (m.usb.busy() && (delay < 0 || delay > 100))
                delay = 100;
            if (m.playing && (delay < 0 || delay > 12))
                delay = 12;
            if (delay < 0 ? SDL_WaitEvent(&e) : SDL_WaitEventTimeout(&e, delay)) {
                event(e);
                while (result == Stay && SDL_PollEvent(&e))
                    event(e);
            }
            if (m.playing && !preview.fill(m.s)) {
                preview.stop();
                m.playing = false;
                m.rebuild();
                dirty = true;
            }
        }
        return result;
    }
    // Keep resize/expose responsive. The saved plan is immutable until
    // the child exits, so menu clicks and hotplug never claim its controls.
    bool loadingEvents() {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                return false;
            case SDL_EVENT_RENDER_DEVICE_RESET:
            case SDL_EVENT_RENDER_TARGETS_RESET:
            case SDL_EVENT_WINDOW_RESTORED:
            case SDL_EVENT_WINDOW_EXPOSED:
            case SDL_EVENT_WINDOW_RESIZED:
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                event(e);
            }
        }
        return true;
    }
};

inline int runChild(const char **args, Window *app, bool vk, bool retry, bool &presented) {
    StartupChannel link;
    if (app && app->window) {
        app->releaseInput();
        app->dirty = true;
    }
    auto *game = link.spawn(args, app && app->window);
    if (!game) {
        std::cerr << args[0] << " • " << SDL_GetError() << '\n';
        return Settings::startupFailure;
    }
    int code = -1;
    bool exited = false;
    if (app && app->window) {
        StartupView view{startup::Stage::Launch, vk, retry};
        // Old game binaries may not report any milestones. The handshake
        // timeout only dismisses the menu, never aborts or relaunches a game.
        const Uint64 helloBy = SDL_GetTicks() + 2000;
        while (link.enabled) {
            app->dirty |= link.update(view.stage);
            if (view.stage == startup::Stage::Ready) {
                presented = true;
                break;
            }
            if (SDL_WaitProcess(game, false, &code)) {
                exited = true;
                break;
            }
            if (!app->loadingEvents() || (view.stage == startup::Stage::Launch && SDL_GetTicks() > helloBy))
                break;
            if (app->dirty)
                try {
                    app->paint(&view);
                } catch (const std::exception &e) {
                    std::cerr << "IKAROS • " << e.what() << '\n';
                    break;
                }
            SDL_Delay(12);
        }
        if (!exited)
            app->releaseWindow();
    }
    const bool done = exited || SDL_WaitProcess(game, true, &code);
    // A fast exit or a dismissed progress screen can race the first frame.
    if (link.enabled && !presented) {
        auto last = startup::Stage::Launch;
        presented = link.update(last) && last == startup::Stage::Ready;
        if (presented && app)
            app->releaseWindow();
    }
    SDL_DestroyProcess(game);
    if (!done || code)
        std::cerr << args[0] << " • exit " << code << '\n';
    return done ? code : -1;
}
} // namespace ik::menu
