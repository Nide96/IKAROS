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
        m.passportPage.reset();
        m.home = m.photoMenu = -1;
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
        if (m.monitor)
            return;
        if (m.editingRadio()) {
            notice = tr("Enregistre ou annule tes réglages avant de décoller.",
                        "Save or discard your radio settings before takeoff.");
            return;
        }
        if (m.street.open()) {
            if (m.editingDestination || !m.street.validation.ok)
                return;
            m.closeStreet(true);
        }
        if (m.canLaunch() && m.s.streetLaunch() &&
            !street_launch::inspect(m.s.streetId, StreetPlan::saved(m.s)).ok) {
            m.switchTab(FlightPlan);
            m.startStreet();
            return;
        }
        if (m.canLaunch()) {
            result = Launch;
            return;
        }
        m.switchTab(FlightPlan);
        m.row = 0;
        if (m.s.streetLaunch()) {
            notice = tr("Ma rue nécessite Vulkan.", "Street takeoff requires Vulkan.");
            return;
        }
        if (m.s.mission()) {
            notice = tr("Vulkan est requis pour cette mission.", "This mission requires Vulkan.");
            return;
        }
        notice = tr("Vulkan est indisponible. Choisis Auto ou OpenGL pour décoller.",
                    "Vulkan is unavailable. Select Auto or OpenGL to fly.");
    }
    void syncAudio() {
        if (!m.playing && preview.stream)
            preview.stop();
    }
    void toggleMission(int mission) {
        if (m.tab != FlightPlan || m.s.map != 0 || m.popup >= 0)
            return;
        if (m.s.activity == mission)
            m.s.activity = 0;
        else if (!m.s.activity && m.available && m.s.engine == Settings::vulkan)
            m.s.activity = mission;
        else
            return;
        m.row = -1;
        m.rebuild();
        m.missionMap = m.s.activity == Settings::parisMystery;
    }
    void openChart() {
        if (m.tab == FlightPlan && m.s.mission() && m.popup < 0) {
            m.compareShot = false;
            m.missionMap = !m.missionMap;
            return;
        }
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
    void openDestination() {
        if (!m.canNavigate())
            return;
        m.destinationFromPlan = !m.chartOpen();
        if (!m.street.open() && m.destinationFromPlan)
            openChart();
        if (!m.street.open() && !m.chartOpen())
            return;
        m.editingDestination = m.typing = true;
        m.favoritesOnly = false;
        // The game can change this file while the launcher is suspended.
        m.favoriteError = !m.favorites.load();
        m.destinationQuery.clear();
        m.suggest();
    }
    void select() {
        if (m.editingDestination) return m.closeDestination(true);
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
        if (r.field == &Settings::mysteryId)
            return openChart();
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
            if (m.playing && !preview.start(m.s.forFlight())) {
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
        if (m.editingDestination) {
            if (m.destinationQuery.size() + input.size() <= 96) {
                m.destinationQuery += input;
                m.suggest();
            }
            return;
        }
        if (!m.chartOpen() || !m.typing || m.query.size() + input.size() > 56)
            return;
        m.query += input;
        m.refreshSites();
    }
    void streetKey(SDL_Keycode k, bool shift, bool repeat) {
        auto &street = m.street;
        const double step = shift ? 5. : 1.;
        switch (k) {
        case SDLK_ESCAPE:
            return m.closeStreet(false);
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
            if (!repeat)
                m.closeStreet(true);
            return;
        case SDLK_SPACE:
            if (!repeat)
                fly();
            return;
        case SDLK_F:
            if (!repeat)
                m.closeStreet(false, true);
            return;
        case SDLK_N:
            if (!repeat)
                openDestination();
            return;
        case SDLK_R:
            return street.select(street.id);
        case SDLK_EQUALS:
        case SDLK_PLUS:
        case SDLK_KP_PLUS:
            return street.zoomBy(1);
        case SDLK_MINUS:
        case SDLK_KP_MINUS:
            return street.zoomBy(-1);
        case SDLK_LEFT: street.point.x -= step; break;
        case SDLK_RIGHT: street.point.x += step; break;
        case SDLK_UP: street.point.z -= step; break;
        case SDLK_DOWN: street.point.z += step; break;
        case SDLK_PAGEUP: street.point.height += 1; break;
        case SDLK_PAGEDOWN: street.point.height -= 1; break;
        case SDLK_Q: street.point.heading -= 5; break;
        case SDLK_E: street.point.heading += 5; break;
        default: return;
        }
        street.check();
    }
    void mysteryKey(SDL_Keycode k, bool repeat) {
        const auto &s = m.s;
        if (repeat && k != SDLK_UP && k != SDLK_DOWN && k != SDLK_LEFT && k != SDLK_RIGHT)
            return;
        notice.clear();
        if (m.compareShot) {
            if (k == SDLK_ESCAPE || k == SDLK_C || k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_M)
                m.compareShot = false;
            return;
        }
        switch (k) {
        case SDLK_PAGEUP:
        case SDLK_PAGEDOWN: {
            constexpr int pages = (int(mystery::places.size()) + 14) / 15;
            int page = (s.mysteryId / 15 + (k == SDLK_PAGEUP ? pages-1 : 1)) % pages;
            return m.browseMystery(page * 15, s.mysteryLevel);
        }
        case SDLK_UP: return m.browseMystery(s.mysteryId - 1, s.mysteryLevel);
        case SDLK_DOWN: return m.browseMystery(s.mysteryId + 1, s.mysteryLevel);
        case SDLK_LEFT: return m.browseMystery(s.mysteryId, s.mysteryLevel - 1);
        case SDLK_RIGHT: return m.browseMystery(s.mysteryId, s.mysteryLevel + 1);
        case SDLK_1:
        case SDLK_2:
        case SDLK_3: return m.browseMystery(s.mysteryId, int(k - SDLK_1));
        case SDLK_U: return m.startStreet();
        case SDLK_F: m.s.mysteryStreet = 0; break;
        case SDLK_J: return toggleMission(Settings::parisMystery);
        case SDLK_SPACE: return fly();
        case SDLK_C:
            m.compareShot = !m.journal().scores[s.mysteryId][s.mysteryLevel].file.empty();
            if (!m.compareShot)
                notice = tr("Pas encore de photo à ce niveau.", "No photo yet at this level.");
            break;
        case SDLK_L:
            language(!s.language);
            m.missionMap = true;
            break;
        case SDLK_M:
        case SDLK_ESCAPE:
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
            m.missionMap = false;
            break;
        }
    }
    void showHome() {
        m.intro = Settings::None;
        m.missionMap = m.compareShot = false;
        m.passportPage.reset();
        m.fromHome = true;
        m.home = m.s.activity == 3 ? Model::TimedRuns : m.s.activity == Settings::trainFollow ? Model::Train
               : m.s.activity == Settings::lastTrain ? Model::LastTrain
               : m.s.mission() ? Model::Photos : Model::Free;
        m.photoMenu = -1;
        notice.clear();
    }
    void offerOpenGL() {
        // Keep the failed plan intact until the pilot explicitly chooses a
        // standard departure or a time trial. Plan still opens the original.
        showHome();
        m.home = Model::Free;
        m.openGLAlternative = true;
        notice = m.available
            ? tr("Échec du vol. V ou C sous OpenGL, P pour revoir le plan.",
                 "Flight failed. V or C for OpenGL, P to review the plan.")
            : tr("Vulkan indisponible. V ou C sous OpenGL, P pour le plan.",
                 "Vulkan unavailable. V or C for OpenGL, P for the plan.");
    }
    bool replayFilm=false;
    void homeKey(SDL_Keycode k) {
        if (m.intro != Settings::None) {
            if (k == SDLK_ESCAPE)
                m.intro = Settings::None;
            else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)
                result = Launch;
            else if (m.home == Model::Tunnel) {
                if (k == SDLK_G) m.intro = Settings::Tunnel;
                if (k == SDLK_S) m.intro = Settings::Sprint;
                if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN || k == SDLK_TAB)
                    m.intro = m.intro == Settings::Tunnel ? Settings::Sprint : Settings::Tunnel;
            }
            return;
        }
        switch (k) {
        case SDLK_ESCAPE: result = Leave; return;
        case SDLK_F7: replayFilm=true; return;
        case SDLK_F8:
            if(changeFilmAuto(!m.autoplay)) {m.autoplay=!m.autoplay;notice.clear();}
            else notice=tr("Préférence non enregistrée.", "Could not save setting.");
            return;
        case SDLK_L: return language(!m.s.language);
        case SDLK_LEFT: case SDLK_RIGHT: case SDLK_UP: case SDLK_DOWN: case SDLK_TAB:
            return m.moveHome(k);
        case SDLK_J:
        case SDLK_H:
            m.home = Model::Photos;
            openPhotos();
            return photoKey(k);
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
        case SDLK_SPACE: break;
        default: {
            auto it = std::find(std::begin(Model::homeKeys), std::end(Model::homeKeys), k);
            if (it == std::end(Model::homeKeys))
                return;
            m.home = int(it - std::begin(Model::homeKeys));
        }
        }
        const int chosen = m.home;
        if (chosen == Model::Discover || chosen == Model::Tunnel) {
            notice.clear();
            m.intro = chosen == Model::Discover ? Settings::Iena : Settings::Tunnel;
            return;
        }
        if (chosen == Model::Passport) {
            notice.clear();
            m.passportPage.emplace();
            return;
        }
        if (chosen == Model::Photos) {
            openPhotos();
            return;
        }
        if ((chosen == Model::Train || chosen == Model::LastTrain) && !m.available) {
            notice = tr("Vulkan est requis pour le suivi du train.", "Train tracking requires Vulkan.");
            return;
        }
        m.home = -1;
        notice.clear();
        if (chosen == Model::Free || chosen == Model::TimedRuns)
            m.useCompatibleRenderer();
        if (chosen == Model::Free)
            m.s.activity = 0;
        else if (chosen == Model::TimedRuns) {
            if (m.s.map >= 2)
                m.chooseMap(0);
            m.s.activity = 3;
        } else if (chosen == Model::LastTrain)
            selectParisMission(m.s, Settings::lastTrain);
        else if (chosen == Model::Train)
            selectTrainFollow(m.s);
        m.switchTab(FlightPlan);
        if (chosen == Model::TimedRuns)
            openChart();
    }
    void openPhotos() {
        m.photoCursor = m.s.mysteryId;
        m.photoMenu = m.s.activity == Settings::blueHour ? 1 : 0;
    }
    void photoKey(SDL_Keycode k) {
        switch (k) {
        case SDLK_D:
        case SDLK_ESCAPE:
            m.photoMenu = -1;
            return;
        case SDLK_LEFT:
            if (m.photoMenu)
                m.photoMenu = 0;
            else if (m.photoCursor % 5)
                --m.photoCursor;
            return;
        case SDLK_RIGHT:
            if (m.photoCursor % 5 == 4)
                m.photoMenu = 1;
            else if (!m.photoMenu)
                ++m.photoCursor;
            return;
        case SDLK_UP:
        case SDLK_DOWN:
            if (!m.photoMenu)
                m.photoCursor = (m.photoCursor + (k == SDLK_UP ? 45 : 5)) % 50;
            return;
        case SDLK_PAGEUP:
        case SDLK_PAGEDOWN:
            m.photoMenu = 0;
            m.photoCursor = (m.photoCursor + 25) % 50;
            return;
        case SDLK_TAB:
            m.photoMenu = 1 - m.photoMenu;
            return;
        case SDLK_J: m.photoMenu = 0; break;
        case SDLK_H: m.photoMenu = 1; break;
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
        case SDLK_SPACE: break;
        default: return;
        }
        if (!m.available)
            return;
        const int mission = m.photoMenu ? Settings::blueHour : Settings::parisMystery;
        if (mission == Settings::parisMystery)
            m.s.mysteryId = m.photoCursor;
        m.home = m.photoMenu = -1;
        selectParisMission(m.s, mission);
        m.row = -1;
        m.rebuild();
        m.missionMap = mission == Settings::parisMystery;
    }
    void passportKey(SDL_Keycode k, bool shift) {
        auto &page = *m.passportPage;
        switch (k) {
        case SDLK_ESCAPE:
        case SDLK_K: m.passportPage.reset(); return;
        case SDLK_LEFT: page.tab = (page.tab + 3) % 4; return;
        case SDLK_TAB: case SDLK_RIGHT: page.tab = (page.tab + (shift ? 3 : 1)) % 4; return;
        case SDLK_PAGEDOWN: case SDLK_PAGEUP:
            if (page.tab == PassportPage::Records)
                page.record = std::clamp(page.record+(k==SDLK_PAGEUP?-9:9),0,page.profile.total-1);
            return;
        case SDLK_DOWN: page.move(1); return;
        case SDLK_UP: page.move(-1); return;
        case SDLK_X:
            if (page.tab == PassportPage::Map) page.setPins(!page.reveal);
            return;
        case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_SPACE: break;
        default: return;
        }
        int id = page.selected(m.preferVulkan());
        if (id < PassportPage::firstTrial && !m.available) return;
        m.passportPage.reset();
        if (id <= PassportPage::photos) {
            openPhotos();
            if (id < PassportPage::photos) m.photoCursor = id;
            photoKey(id == PassportPage::photos ? SDLK_H : SDLK_J);
        } else if (id == PassportPage::train || id == PassportPage::lastTrain)
            homeKey(id == PassportPage::train ? SDLK_T : SDLK_M);
        else {
            int idx = id - PassportPage::firstTrial;
            m.home = -1;
            m.useCompatibleRenderer();
            m.switchTab(FlightPlan);
            m.chooseMap(cityTrials[idx].map);
            m.s.activity = 3;
            m.s.trial = idx;
            m.s.trialSector = 0;
            m.displayedCourse = -1;
            m.rebuild();
        }
    }
    void key(SDL_Keycode k, bool shift = false, bool repeat = false) {
        if (m.passportPage) {
            if (!repeat || k == SDLK_UP || k == SDLK_DOWN) passportKey(k, shift);
            return;
        }
        if (m.photoMenu >= 0) {
            if (!repeat)
                photoKey(k);
            return;
        }
        if (m.home >= 0) {
            if (!repeat)
                homeKey(k);
            return;
        }
        if (k == SDLK_D && !repeat && m.tab == FlightPlan && !m.editingDestination && !m.street.open() &&
            !m.compareShot && m.popup < 0 && !m.chartOpen()) {
            notice.clear();
            openPhotos();
            return;
        }
        if (m.mysteryBook())
            return mysteryKey(k, repeat);
        if (m.missionMap) {
            if (!repeat && (k == SDLK_M || k == SDLK_ESCAPE || k == SDLK_RETURN || k == SDLK_KP_ENTER))
                m.missionMap = false;
            return;
        }
        if (m.editingDestination) {
            switch (k) {
            case SDLK_LEFT:
            case SDLK_RIGHT:
                if (!m.suggestions.empty()) {
                    int count = int(m.suggestions.size());
                    int pages = (count + 6) / 7;
                    int page = (m.suggestion / 7 + pages + (k == SDLK_LEFT ? -1 : 1)) % pages;
                    m.suggestion = std::min(count - 1, 7 * page + m.suggestion % 7);
                }
                break;
            case SDLK_F2:
                if (!repeat)
                    m.toggleDestinationFavorite();
                break;
            case SDLK_TAB:
                if (!repeat)
                    m.filterFavorites();
                break;
            case SDLK_ESCAPE:
                m.closeDestination(false);
                break;
            case SDLK_DELETE:
                if (!repeat)
                    m.closeDestination(true, true);
                break;
            case SDLK_KP_ENTER:
            case SDLK_RETURN:
                if (!repeat)
                    m.closeDestination(true);
                break;
            case SDLK_DOWN:
            case SDLK_UP:
                m.moveSuggestion(k == SDLK_UP ? -1 : 1);
                break;
            case SDLK_BACKSPACE:
                if (!m.destinationQuery.empty()) {
                    auto i = m.destinationQuery.size() - 1;
                    while (i && (m.destinationQuery[i] & 0xc0) == 0x80)
                        --i;
                    m.destinationQuery.resize(i);
                    m.suggest();
                }
                break;
            }
            return;
        }
        if (m.street.open())
            return streetKey(k, shift, repeat);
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
            if (m.monitor || (m.switchPage && m.radio.listening < 0))
                m.radioAction(RadioBack);
            else if (m.editingRadio())
                m.radioAction(RadioCancel);
            else if (m.popup >= 0)
                m.popup = -1;
            else if (m.confirmReset)
                m.rebuild();
            else if (m.tab != FlightPlan)
                m.switchTab(FlightPlan);
            else if (m.fromHome)
                showHome();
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
        case SDLK_U:
            if (m.popup < 0 || (m.chartOpen() && m.chartMap == 0))
                m.startStreet();
            break;
        case SDLK_J:
            toggleMission(Settings::parisMystery);
            break;
        case SDLK_T:
            toggleMission(m.s.activity == Settings::lastTrain ? Settings::lastTrain : Settings::trainFollow);
            break;
        case SDLK_H:
            toggleMission(Settings::blueHour);
            break;
        case SDLK_N:
            openDestination();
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
        if (m.passportPage) {
            switch (button) {
            case SDL_GAMEPAD_BUTTON_EAST: case SDL_GAMEPAD_BUTTON_BACK: return key(SDLK_ESCAPE);
            case SDL_GAMEPAD_BUTTON_WEST: return key(SDLK_X);
            case SDL_GAMEPAD_BUTTON_SOUTH: case SDL_GAMEPAD_BUTTON_START: return key(SDLK_RETURN);
            case SDL_GAMEPAD_BUTTON_DPAD_LEFT: case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return key(SDLK_LEFT);
            case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return key(SDLK_RIGHT);
            case SDL_GAMEPAD_BUTTON_DPAD_UP: return key(SDLK_UP);
            case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return key(SDLK_DOWN);
            default: return;
            }
        }
        if (m.intro != Settings::None) {
            switch (button) {
            case SDL_GAMEPAD_BUTTON_BACK: case SDL_GAMEPAD_BUTTON_EAST: return key(SDLK_ESCAPE);
            case SDL_GAMEPAD_BUTTON_SOUTH: case SDL_GAMEPAD_BUTTON_START: return key(SDLK_RETURN);
            case SDL_GAMEPAD_BUTTON_DPAD_LEFT: case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
            case SDL_GAMEPAD_BUTTON_DPAD_UP: case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return key(SDLK_TAB);
            default: return;
            }
        }
        if (m.home >= 0 && m.photoMenu < 0 && button == SDL_GAMEPAD_BUTTON_NORTH)
            return key(SDLK_K);
        if (m.photoMenu >= 0) {
            if (button == SDL_GAMEPAD_BUTTON_WEST)
                return key(SDLK_PAGEDOWN);
            if (button == SDL_GAMEPAD_BUTTON_BACK || button == SDL_GAMEPAD_BUTTON_EAST)
                return key(SDLK_ESCAPE);
            if (button == SDL_GAMEPAD_BUTTON_SOUTH || button == SDL_GAMEPAD_BUTTON_START)
                return key(SDLK_RETURN);
            if (button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER || button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)
                return key(SDLK_TAB);
            if (button == SDL_GAMEPAD_BUTTON_DPAD_LEFT) return key(SDLK_LEFT);
            if (button == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) return key(SDLK_RIGHT);
            if (button == SDL_GAMEPAD_BUTTON_DPAD_UP) return key(SDLK_UP);
            if (button == SDL_GAMEPAD_BUTTON_DPAD_DOWN) return key(SDLK_DOWN);
            return;
        }
        if (m.home >= 0) {
            if (button == SDL_GAMEPAD_BUTTON_LEFT_STICK) return key(SDLK_M);
            if (button == SDL_GAMEPAD_BUTTON_RIGHT_STICK) return key(SDLK_V);
            if (button == SDL_GAMEPAD_BUTTON_WEST) return key(SDLK_I);
            if (button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) return key(SDLK_F7);
            if (button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) return key(SDLK_F8);
            if (button == SDL_GAMEPAD_BUTTON_BACK)
                return key(SDLK_P);
            if (button == SDL_GAMEPAD_BUTTON_EAST)
                return;
        }
        if (m.mysteryBook()) {
            switch (button) {
            case SDL_GAMEPAD_BUTTON_NORTH: return key(SDLK_U);
            case SDL_GAMEPAD_BUTTON_WEST: return key(SDLK_C);
            case SDL_GAMEPAD_BUTTON_RIGHT_STICK: return key(SDLK_F);
            case SDL_GAMEPAD_BUTTON_BACK: return key(SDLK_J);
            case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return key(SDLK_LEFT);
            case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return key(SDLK_RIGHT);
            default: break;
            }
        }
        if (m.editingDestination) {
            if (button == SDL_GAMEPAD_BUTTON_LEFT_STICK)
                return m.startStreet();
            if (button == SDL_GAMEPAD_BUTTON_EAST)
                return key(SDLK_ESCAPE);
            if (button == SDL_GAMEPAD_BUTTON_SOUTH)
                return key(SDLK_RETURN);
            if (button == SDL_GAMEPAD_BUTTON_WEST)
                return key(SDLK_TAB);
            if (button == SDL_GAMEPAD_BUTTON_NORTH)
                return key(SDLK_F2);
            if (button == SDL_GAMEPAD_BUTTON_RIGHT_STICK)
                return key(SDLK_DELETE);
            if (button == SDL_GAMEPAD_BUTTON_DPAD_LEFT)
                return key(SDLK_LEFT);
            if (button == SDL_GAMEPAD_BUTTON_DPAD_RIGHT)
                return key(SDLK_RIGHT);
            if (button == SDL_GAMEPAD_BUTTON_DPAD_UP)
                return key(SDLK_UP);
            if (button == SDL_GAMEPAD_BUTTON_DPAD_DOWN)
                return key(SDLK_DOWN);
            return;
        }
        if (m.street.open()) {
            switch (button) {
            case SDL_GAMEPAD_BUTTON_NORTH: return key(SDLK_PAGEUP);
            case SDL_GAMEPAD_BUTTON_WEST: return key(SDLK_PAGEDOWN);
            case SDL_GAMEPAD_BUTTON_LEFT_STICK: return key(SDLK_N);
            case SDL_GAMEPAD_BUTTON_RIGHT_STICK: return key(SDLK_F);
            case SDL_GAMEPAD_BUTTON_BACK: return key(SDLK_R);
            case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return key(SDLK_Q);
            case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return key(SDLK_E);
            default: break;
            }
        }
        if (m.chartOpen()) {
            if (button == SDL_GAMEPAD_BUTTON_START && m.canNavigate())
                return openDestination();
            m.typing = false;
            if (button == SDL_GAMEPAD_BUTTON_NORTH)
                return key(SDLK_TAB);
            if (button == SDL_GAMEPAD_BUTTON_LEFT_STICK)
                return key(SDLK_F);
            if (button == SDL_GAMEPAD_BUTTON_BACK)
                return key(SDLK_S);
        }
        switch (button) {
        case SDL_GAMEPAD_BUTTON_BACK:
            return key(m.s.activity == Settings::blueHour ? SDLK_H : SDLK_D);
        case SDL_GAMEPAD_BUTTON_LEFT_STICK:
            return key(SDLK_M);
        case SDL_GAMEPAD_BUTTON_RIGHT_STICK:
            return key(m.popup < 0 && m.tab == FlightPlan ? SDLK_T : SDLK_P);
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
    void click(const Hit &h, float x, float y = 0) {
        notice.clear();
        drag = -1;
        if (m.confirmReset && (h.kind != RowBody || h.index != m.row))
            m.rebuild();
        m.typing = m.editingDestination;
        switch (h.kind) {
        case PassportTab:
            if (m.passportPage) m.passportPage->tab = h.index;
            break;
        case PassportItem:
            if (m.passportPage) {
                if (m.passportPage->tab == PassportPage::Records) m.passportPage->record = h.index;
                if (m.passportPage->tab == PassportPage::Map) m.passportPage->pin = h.index;
            }
            break;
        case PhotoTile:
            if (m.photoMenu >= 0) {
                m.photoCursor = h.index;
                key(SDLK_J);
            }
            break;
        case MysteryKey:
            key(SDL_Keycode(h.index));
            break;
        case MysteryPlace:
            if (m.mysteryBook())
                m.browseMystery(h.index, m.s.mysteryLevel);
            break;
        case MysteryLevel:
            if (m.mysteryBook())
                m.browseMystery(m.s.mysteryId, h.index);
            break;
        case OpenStreet:
            m.startStreet();
            break;
        case StreetPoint:
            if (m.street.open()) {
                auto &draft = m.street;
                draft.point.x = draft.centreX + (x - h.rect.x - h.rect.w * .5) * draft.scale();
                draft.point.z = draft.centreZ + (y - h.rect.y - h.rect.h * .5) * draft.scale();
                draft.check();
            }
            break;
        case StreetAdjust:
            key(SDL_Keycode(h.index));
            break;
        case ToggleTrain:
            toggleMission(m.s.activity == Settings::lastTrain ? Settings::lastTrain : Settings::trainFollow);
            break;
        case TogglePhoto:
            toggleMission(Settings::blueHour);
            break;
        case OpenDestination:
            openDestination();
            break;
        case DestinationFavorite:
            m.toggleDestinationFavorite();
            break;
        case DestinationFilter:
            m.filterFavorites();
            break;
        case DestinationRow:
            if (size_t(h.index) < m.suggestions.size())
                m.suggestion = h.index;
            break;
        case DestinationSet:
            m.closeDestination(true);
            break;
        case DestinationCancel:
            m.closeDestination(false);
            break;
        case DestinationRemove:
            m.closeDestination(true, true);
            break;
        case DestinationReset:
            m.destinationQuery.clear();
            m.suggest();
            break;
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
        case ChartStreet:
            if (m.canPickStreet() && street_launch::validStreet(h.index)) {
                m.popup = -1;
                m.street = {};
                m.street.select(h.index);
            }
            break;
        case ChartArea:
            if (m.canPickStreet() && h.rect.contains(x, y)) {
                Chart chart(h.rect, 0, m.chartAnchor, m.zoom, &m);
                const V p = chart.unproject(x, y);
                if (parisBoundary(p).gap < 1.) {
                    notice = tr("Hors de la zone de vol", "Outside the flight area");
                    break;
                }
                const int id = nav::nearest(p.x, p.z, std::clamp(3. * chart.metres, 6., 30.));
                if (!street_launch::validStreet(id)) {
                    notice = tr("Visez une rue sur la carte", "Pick a street on the map");
                    break;
                }
                // Preview the nearest point on this road. Only the user's
                // explicit confirmation can change a saved departure.
                m.popup = -1;
                m.street = {};
                m.street.id = id;
                m.street.point = street_launch::snap(id, p.x, p.z);
                m.street.center();
                m.street.check();
            }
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
