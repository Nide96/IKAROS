#pragma once
#include "blackbox.hpp"
#include "i18n.hpp"
#include <curl/curl.h>
#include <thread>
#include <mutex>
namespace ik {
// Le modèle ne reçoit que des agrégats numériques et des énumérations.
// Il ne peut choisir qu'une leçon existante. Aucune commande n'est exécutée.
struct Advice {
    std::string text;
    int next = -1;
};
inline Advice decodeAdvice(const std::string &body) {
    Json response(json_tokener_parse(body.c_str()), json_object_put);
    auto choices = field(response.get(), "choices");
    if (!choices || !json_object_is_type(choices, json_type_array))
        return {};
    auto content = strval(field(field(json_object_array_get_idx(choices, 0), "message"), "content"));
    auto pos = content.rfind("</think>");
    if (pos != std::string::npos)
        content.erase(0, pos + 8);
    auto first = content.find('{');
    if (first == std::string::npos)
        return {};
    Json ans(json_tokener_parse(content.c_str() + first), json_object_put);
    auto lesson = field(ans.get(), "exercice");
    int n = json_object_get_int(lesson);
    auto t = strval(field(ans.get(), "conseil"));
    if (!lesson || !json_object_is_type(lesson, json_type_int) || n < 1 || n > 10 || t.empty() ||
        t.size() > 230)
        return {};
    for (char &c : t)
        if ((unsigned char)c < 32)
            c = ' ';
    return {t, n - 1};
}
inline std::string facts(const Review &r, const Log &log, const Record &run) {
    std::ostringstream s;
    s << std::fixed << std::setprecision(2) << "Durée " << log.duration() << " s. ";
    if (!log.frames.empty()) {
        auto &last = log.frames.back();
        s << "Mode " << modes[last.mode] << ". ";
        if (run.trial >= 0)
            s << (run.paris ? "Paris. " : "Perth. ") << cityTrials[run.trial].fr
              << ". Chrono " << run.raceSeconds << " s. ";
        else if (run.perth)
            s << (run.paris ? "Paris. Circuit sous le pont d’Iéna à 2 m. Balises "
                            : "Perth. Huit sous le pont à 2 m. Balises ")
              << run.beacons << "/37. Posés hors ponton " << run.stops << ". " << siteName(run.resting)
              << " ";
        else
            s << "Cercles " << last.passed << "/3. ";
        if (log.unlimited)
            s << "Vol libre à autonomie illimitée. ";
        else
            s << "Batterie consommée " << last.mah << " mAh. ";
        if (run.result == "crash")
            s << "Collision. Vitesse horizontale " << r.lateral << " m/s. ";
        if (run.result == "landed")
            s << "Posé réussi. ";
        if (run.assisted)
            s << "Vol assisté. ";
    }
    if (r.descent > 0)
        s << "Descente au contact " << r.descent << " m/s, maximum admis 1.65. ";
    for (int i = 0; i < 3; i++)
        if (r.offset[i] >= 0)
            s << "Cercle " << i + 1 << " à " << r.time[i] << " s, écarts droite et haut en m " << r.miss[i].x
              << ", " << r.miss[i].y << ". ";
    s << "Exercice suggéré " << r.next + 1 << ".";
    return s.str();
}
struct Coach {
    std::mutex guard;
    std::jthread job;
    bool pending = false;
    Advice answer;
    std::string status;
    void cancel() {
        if (job.joinable()) {
            job.request_stop();
            job.join();
        }
        pending = false;
        answer = {};
        status.clear();
    }
    ~Coach() { cancel(); }
    static size_t collect(char *p, size_t size, size_t n, void *dest) {
        auto &s = *static_cast<std::string *>(dest);
        if (n * size > 65536 - s.size())
            return 0;
        s.append(p, n * size);
        return n * size;
    }
    static int stop(void *p, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
        return static_cast<std::stop_token *>(p)->stop_requested();
    }
    static std::string request(const char *route, std::stop_token token, const std::string &body = {}) {
        std::string out, url = "http://127.0.0.1:5000/v1/";
        url += route;
        std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> c(curl_easy_init(), curl_easy_cleanup);
        if (!c || token.stop_requested())
            return {};
        auto h = c.get();
        auto headers = curl_slist_append(nullptr, "Content-Type: application/json");
        if (auto k = std::getenv("IKAROS_TABBY_KEY"); k && !strpbrk(k, "\r\n"))
            headers = curl_slist_append(headers, (std::string("Authorization: Bearer ") + k).c_str());
        curl_easy_setopt(h, CURLOPT_URL, url.c_str());
        curl_easy_setopt(h, CURLOPT_PROXY, "");
        curl_easy_setopt(h, CURLOPT_FOLLOWLOCATION, 0L);
        curl_easy_setopt(h, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(h, CURLOPT_CONNECTTIMEOUT_MS, 900L);
        curl_easy_setopt(h, CURLOPT_TIMEOUT, 35L);
        curl_easy_setopt(h, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(h, CURLOPT_WRITEFUNCTION, collect);
        curl_easy_setopt(h, CURLOPT_WRITEDATA, &out);
        curl_easy_setopt(h, CURLOPT_XFERINFOFUNCTION, stop);
        curl_easy_setopt(h, CURLOPT_XFERINFODATA, &token);
        curl_easy_setopt(h, CURLOPT_NOPROGRESS, 0L);
        if (!body.empty())
            curl_easy_setopt(h, CURLOPT_POSTFIELDS, body.c_str());
        auto ok = curl_easy_perform(h);
        long code = 0;
        curl_easy_getinfo(h, CURLINFO_RESPONSE_CODE, &code);
        curl_slist_free_all(headers);
        return ok == CURLE_OK && code == 200 ? out : "";
    }
    static std::string model(const std::string &data) {
        Json list(json_tokener_parse(data.c_str()), json_object_put);
        auto cards = field(list.get(), "data");
        if (!cards || !json_object_is_type(cards, json_type_array))
            return {};
        for (size_t i = 0; i < json_object_array_length(cards); i++) {
            auto id = strval(field(json_object_array_get_idx(cards, i), "id"));
            auto low = id;
            for (char &c : low)
                c = char(std::tolower((unsigned char)c));
            if (low.find("qwen4") != std::string::npos && low.find("dflash") == std::string::npos &&
                low.find("mtp") == std::string::npos)
                return id;
        }
        return {};
    }
    void ask(std::string summary) {
        cancel();
        pending = true;
        status = tr("Consultation de Qwen4 en local…", "Asking local Qwen4…");
        job = std::jthread([this, summary](std::stop_token token) {
            auto raw = request("models", token);
            auto id = model(raw);
            Advice a;
            if (!id.empty()) {
                Json j(json_object_new_object(), json_object_put);
                auto add = [&](const char *k, json_object *v) { json_object_object_add(j.get(), k, v); };
                add("model", json_object_new_string(id.c_str()));
                add("max_tokens", json_object_new_int(250));
                add("stream", json_object_new_boolean(false));
                add("temperature", json_object_new_double(.2));
                auto messages = json_object_new_array();
                add("messages", messages);
                auto message = [&](const char *role, const std::string &text) {
                    auto o = json_object_new_object();
                    json_object_object_add(o, "role", json_object_new_string(role));
                    json_object_object_add(o, "content", json_object_new_string(text.c_str()));
                    json_object_array_add(messages, o);
                };
                std::string guide =
                    tr("Tu es mon instructeur dans un jeu FPV. Donne un seul geste précis en français, 110 "
                       "caractères maximum, et choisis la prochaine leçon. Réponds uniquement en JSON "
                       "{\"conseil\":\"...\",\"exercice\":1}. Leçons disponibles ",
                       "You are my instructor in an FPV game. Read the French flight summary. Recommend one "
                       "specific action in English in at most 110 characters and choose the next lesson. "
                       "Reply only in JSON {\"conseil\":\"...\",\"exercice\":1}. Available lessons ");
                for (int i = 0; i < 10; i++)
                    guide += std::to_string(i + 1) + " " + lesson(i).name + ". ";
                message("system", guide);
                message("user", summary + " /no_think");
                a = decodeAdvice(request("chat/completions", token, json_object_to_json_string(j.get())));
            }
            std::lock_guard lock(guard);
            answer = a;
            status = !a.text.empty() ? "Qwen4   /   EXL3 Studio"
                     : raw.empty()
                         ? tr("Studio inaccessible ou clé requise", "Studio unavailable or key required")
                     : id.empty() ? tr("Qwen4 non chargé", "Qwen4 not loaded")
                                  : tr("Réponse inexploitable", "Invalid response");
            pending = false;
        });
    }
};
} // namespace ik
