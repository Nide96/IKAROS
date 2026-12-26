#pragma once
#include "view.hpp"

namespace ik::menu {
// Only this explicit action opens a playback device. Never start (or
// restart) the soundtrack behind the menu on launch, pause or return.
struct Preview {
    std::unique_ptr<FlightMusic> player;
    SDL_AudioStream *stream = nullptr;
    unsigned cursor = 0;
    static constexpr unsigned frames = 15 * FlightMusic::rate;
    ~Preview() { stop(); }
    void stop() {
        if (stream)
            SDL_DestroyAudioStream(stream);
        stream = nullptr;
        player.reset();
    }
    bool start(const Settings &s) {
        stop();
        if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_InitSubSystem(SDL_INIT_AUDIO))
            return false;
        SDL_AudioSpec spec{SDL_AUDIO_F32, 2, FlightMusic::rate};
        stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (!stream)
            return false;
        cursor = 0;
        player = std::make_unique<FlightMusic>();
        if (s.track)
            player->firstTrack(s.track);
        else
            player->shuffle(unsigned(SDL_GetTicksNS()), s.sportMusic());
        return fill(s) && SDL_ResumeAudioStreamDevice(stream);
    }
    bool fill(const Settings &s) {
        constexpr unsigned chunk = 480;
        float pcm[chunk * 2];
        int queued = SDL_GetAudioStreamQueued(stream);
        if (queued < 0 || (cursor == frames && !queued))
            return false;
        const double gain = s.volume * s.musicVolume * .0001;
        while (queued < 8 * int(sizeof(pcm)) && cursor < frames) {
            for (unsigned i = 0; i < chunk; i++, cursor++) {
                double l = 0, r = 0;
                player->mix(l, r, s.sportMusic(), false);
                const double fade = gain * std::min(1., double(frames - cursor) / FlightMusic::rate);
                pcm[2 * i] = float(std::clamp(l * fade, -1., 1.));
                pcm[2 * i + 1] = float(std::clamp(r * fade, -1., 1.));
            }
            if (!SDL_PutAudioStreamData(stream, pcm, sizeof(pcm)))
                return false;
            queued += sizeof(pcm);
            if (cursor == frames)
                SDL_FlushAudioStream(stream);
        }
        return true;
    }
};

enum Result { Stay = -2, Leave = -1, Launch = 0, FirstTool = 5 };
struct Controls {
    Model m;
    Preview preview;
    unsigned clipAction = 0;
    int result = Stay, drag = -1;
    Rect rail{};
    std::string notice;
    Controls(Settings s, bool vk) : m(s, vk) {}
    void dropGhost(const std::filesystem::path &file) {
        int id = -1;
        if (!trial::importFile(file, id)) {
            notice = tr("Import impossible. Vérifie le fichier .ikg et le parcours.",
                        "Import failed. Check the .ikg file and course.");
            return;
        }
        drag = -1;
        m.switchTab(FlightPlan);
        m.chooseMap(cityTrials[id].map);
        m.displayedCourse = -1;
        m.s.activity = 3;
        m.s.trial = id;
        m.s.trialSector = 0;
        m.s.trialGhost = trial::Imported;
        m.rebuild();
        for (int i = 0; i < int(m.rows.size()); ++i)
            if (m.rows[i].field == &Settings::trialGhost)
                m.row = i;
        notice = tr("Fantôme importé. Le record personnel est conservé.",
                    "Ghost imported. Personal best preserved.");
    }
    void fly() {
        if (m.editingRadio()) {
            notice = tr("Enregistre ou annule tes réglages avant de décoller.",
                        "Save or discard your radio settings before takeoff.");
            return;
        }
        if (m.canLaunch()) {
            result = Launch;
            return;
        }
        m.switchTab(FlightPlan);
        m.row = 0;
        notice = tr("Vulkan est indisponible. Choisis Auto ou OpenGL pour décoller.",
                    "Vulkan is unavailable. Select Auto or OpenGL to fly.");
    }
    void syncAudio() {
        if (!m.playing && preview.stream)
            preview.stop();
    }
    void openChart() {
        if (m.tab != FlightPlan || (m.s.activity && m.s.activity != 3) || m.s.map >= 2 || m.popup >= 0)
            return;
        for (int i = 0; i < int(m.rows.size()); ++i)
            if (m.rows[i].field == (m.s.activity == 3 ? &Settings::trial : &Settings::site) &&
                m.rows[i].enabled) {
                m.row = i;
                select();
                return;
            }
    }
    void select() {
        if (m.popup >= 0)
            return m.choose(m.popup);
        if (m.row < 0) {
            fly();
            return;
        }
        auto &r = m.rows[m.row];
        if (!r.enabled)
            return;
        if (m.tab == RadioTab)
            return m.radioAction(r.action);
        if (r.action == PrepareAcro)
            return m.preset(2);
        if (r.action == ResetExpert) {
            const bool confirmed = m.confirmReset;
            if (confirmed)
                m.s.resetExpert();
            m.rebuild(!confirmed);
            if (confirmed)
                notice = tr("Réglages Expert réinitialisés.", "Expert settings restored.");
            return;
        }
        if (r.action == Listen) {
            m.playing = !m.playing;
            if (m.playing && !preview.start(m.s)) {
                notice = tr("Sortie audio indisponible.", "Audio output unavailable.");
                m.playing = false;
            }
            m.rebuild();
        } else if (r.action != Edit)
            result = FirstTool + int(r.action) - int(School);
        else if (r.isToggle)
            m.change(1);
        else if (!r.slider()) {
            m.popup = r.selected(m.s);
            if (m.chartOpen())
                m.browseCity(m.s.map);
        }
    }
    void adjust(int d) {
        if (m.chartOpen())
            return m.zoomBy(d);
        if (m.popup >= 0) {
            const int count = int(m.rows[m.row].choices.size());
            if (count > 9) {
                const int lines = (count + 1) / 2;
                m.popup = m.popup >= lines ? m.popup - lines : std::min(count - 1, m.popup + lines);
                return;
            }
        }
        m.change(d);
    }
    void language(int n) {
        m.s.language = n;
        m.rebuild();
    }
    void searchText(std::string_view input) {
        if (!m.chartOpen() || !m.typing || m.query.size() + input.size() > 56)
            return;
        m.query += input;
        m.refreshSites();
    }
    void key(SDL_Keycode k, bool shift = false, bool repeat = false) {
        if (m.chartOpen() && m.typing) {
            if (k == SDLK_BACKSPACE) {
                if (!m.query.empty()) {
                    auto i = m.query.size() - 1;
                    while (i && (m.query[i] & 0xc0) == 0x80)
                        --i;
                    m.query.resize(i);
                    m.refreshSites();
                }
                return;
            }
            if (k == SDLK_ESCAPE) {
                m.query.clear();
                m.refreshSites();
                m.typing = false;
                return;
            }
            if (k != SDLK_RETURN && k != SDLK_KP_ENTER && k != SDLK_UP && k != SDLK_DOWN && k != SDLK_TAB)
                return;
            m.typing = false;
        }
        if (repeat && k != SDLK_LEFT && k != SDLK_RIGHT && k != SDLK_UP && k != SDLK_DOWN)
            return;
        notice.clear();
        switch (k) {
        case SDLK_ESCAPE:
            if (m.switchPage && m.radio.listening < 0)
                m.radioAction(RadioBack);
            else if (m.editingRadio())
                m.radioAction(RadioCancel);
            else if (m.popup >= 0)
                m.popup = -1;
            else if (m.confirmReset)
                m.rebuild();
            else if (m.tab != FlightPlan)
                m.switchTab(FlightPlan);
            else
                result = Leave;
            break;
        case SDLK_DELETE:
        case SDLK_BACKSPACE:
            m.clearBinding();
            break;
        case SDLK_PAGEUP:
        case SDLK_PAGEDOWN:
            m.pageBy(k == SDLK_PAGEUP ? -1 : 1);
            break;
        case SDLK_C:
            if (m.chartOpen())
                m.browseCity(1 - m.chartMap);
            break;
        case SDLK_M:
            if (m.chartOpen())
                m.popup = -1;
            else
                openChart();
            break;
        case SDLK_P:
            if (m.previewSite().valid())
                ++clipAction;
            break;
        case SDLK_SLASH:
            if (m.chartOpen())
                m.typing = m.chartList = true;
            break;
        case SDLK_F:
            if (m.chartOpen())
                m.toggleStar();
            break;
        case SDLK_S:
            m.selectSector((m.sector + 1) % 3);
            break;
        case SDLK_TAB:
            if (m.chartOpen())
                m.setFilter((m.filter + (shift ? 2 : 1)) % 3);
            else if (m.popup < 0)
                m.switchTab(m.tab + (shift ? -1 : 1));
            break;
        case SDLK_UP:
            m.move(-1);
            break;
        case SDLK_DOWN:
            m.move(1);
            break;
        case SDLK_LEFT:
            adjust(-1);
            break;
        case SDLK_RIGHT:
            adjust(1);
            break;
        case SDLK_KP_ENTER:
        case SDLK_RETURN:
            select();
            break;
        case SDLK_SPACE:
            if (m.popup >= 0)
                select();
            else
                fly();
            break;
        case SDLK_1:
        case SDLK_2:
        case SDLK_3:
        case SDLK_4:
            m.preset(int(k - SDLK_1));
            break;
        case SDLK_X:
            if (m.chartOpen()) {
                if (m.filter == Model::Timed)
                    m.selectSite(m.popup, false);
                else
                    m.selectChartTrial();
            } else if (m.tab == FlightPlan)
                m.preset((m.presetIndex() + 1) % int(std::size(presets)));
            break;
        case SDLK_L:
            language(!m.s.language);
            break;
        }
        syncAudio();
    }
    void pad(Uint8 button) {
        if (m.chartOpen()) {
            m.typing = false;
            if (button == SDL_GAMEPAD_BUTTON_NORTH)
                return key(SDLK_TAB);
            if (button == SDL_GAMEPAD_BUTTON_LEFT_STICK)
                return key(SDLK_F);
            if (button == SDL_GAMEPAD_BUTTON_BACK)
                return key(SDLK_S);
        }
        switch (button) {
        case SDL_GAMEPAD_BUTTON_LEFT_STICK:
            return key(SDLK_M);
        case SDL_GAMEPAD_BUTTON_RIGHT_STICK:
            return key(SDLK_P);
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
            return key(SDLK_RIGHT);
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
            return key(SDLK_LEFT);
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
            return key(SDLK_DOWN);
        case SDL_GAMEPAD_BUTTON_DPAD_UP:
            return key(SDLK_UP);
        case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
            return key(m.chartOpen() ? SDLK_C : SDLK_TAB);
        case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
            return key(m.chartOpen() ? SDLK_C : SDLK_TAB, true);
        case SDL_GAMEPAD_BUTTON_NORTH:
            return key(SDLK_L);
        case SDL_GAMEPAD_BUTTON_WEST:
            return key(m.switchPage ? SDLK_DELETE : SDLK_X);
        case SDL_GAMEPAD_BUTTON_SOUTH:
            return key(SDLK_RETURN);
        case SDL_GAMEPAD_BUTTON_EAST:
            return key(SDLK_ESCAPE);
        case SDL_GAMEPAD_BUTTON_START:
            return key(SDLK_SPACE);
        }
    }
    void slide(float x) {
        if (drag < 0 || drag != m.row || m.popup >= 0)
            return;
        const auto &r = m.rows[drag];
        if (!r.slider())
            return;
        float fraction = std::clamp((x - rail.x) / rail.w, 0.f, 1.f);
        int start = r.choices.front().value, span = r.choices.back().value - start;
        int value = start + 5 * int(std::round(fraction * span / 5));
        m.s.*r.field = value;
        m.rebuild();
        syncAudio();
    }
    void click(const Hit &h, float x) {
        notice.clear();
        drag = -1;
        if (m.confirmReset && (h.kind != RowBody || h.index != m.row))
            m.rebuild();
        m.typing = false;
        switch (h.kind) {
        case ToggleList:
            m.chartList = !m.chartList;
            break;
        case SearchField:
            m.typing = m.chartList = true;
            break;
        case ClearSearch:
            m.query.clear();
            m.refreshSites();
            break;
        case FilterSites:
            m.setFilter(h.index);
            break;
        case Favorite:
            m.toggleStar();
            break;
        case ChartSector:
            m.selectSector(h.index);
            break;
        case ChartFree:
            m.selectSite(h.index, false);
            break;
        case ClipArea:
            if (m.previewSite().valid())
                ++clipAction;
            break;
        case ChartTrial:
            m.selectSite(h.index, true);
            break;
        case ChartPage:
            m.pageBy(h.index);
            break;
        case ChartCity:
            if (m.chartOpen() && m.chartMap != h.index)
                m.browseCity(h.index);
            break;
        case OpenChart:
            openChart();
            break;
        case Zoom:
            m.zoomBy(h.index);
            break;
        case ChartArea:
            break;
        case Marker:
            m.pickSite(h.index);
            break;
        case RowBody:
            m.row = h.index;
            select();
            break;
        case ClearSwitch:
            m.row = h.index;
            m.clearBinding();
            break;
        case Decrease:
        case Increase:
            m.row = h.index;
            m.change(h.kind == Increase ? 1 : -1);
            break;
        case SetEngine:
            m.row = 0;
            for (size_t i = 0; i < m.rows.front().choices.size(); ++i)
                if (m.rows.front().choices[i].value == h.index) {
                    m.choose(int(i));
                    break;
                }
            break;
        case SetPreset:
            m.preset(h.index);
            break;
        case SetPhysics:
            m.row = 0;
            m.choose(h.index);
            break;
        case SetTab:
            m.switchTab(h.index);
            break;
        case SetMap:
            m.chooseMap(h.index);
            break;
        case SetLang:
            language(h.index);
            break;
        case Exit:
            result = Leave;
            break;
        case Fly:
            fly();
            break;
        case Pick:
            if (m.chartOpen())
                m.pickSite(h.index);
            else
                m.choose(h.index);
            break;
        case Outside:
            m.popup = -1;
            break;
        case Panel:
            break;
        case Scale:
            rail = h.rect;
            drag = m.row = h.index;
            slide(x);
            break;
        }
        syncAudio();
    }
};
} // namespace ik::menu
