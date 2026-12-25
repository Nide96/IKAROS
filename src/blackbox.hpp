#pragma once
#include "school.hpp"
#include "immersion.hpp"
#include "impact.hpp"
#include <deque>
#include <json-c/json.h>
#include <limits>
#include <memory>
namespace ik {
struct Sample {
    Pose a;
    Sticks u;
    V w, wind;
    double t, mah, amps, volts;
    std::array<double, 4> rpm;
    int passed;
    Mode mode;
    double streetOffset = 0;
    int actorWeather = -1; // Older logs follow the current weather preset.
    int actorLight = -1;   // Day and blue hour can have different street activities.
};
struct Log {
    std::deque<Sample> frames;
    Immersion water;
    Impact impact;
    int ticks = 0;
    double play = 0;
    bool assisted = false, perth = false, paris = false, unlimited = false;
    void clear() {
        frames.clear();
        water = {};
        impact = {};
        ticks = 0;
        play = 0;
        assisted = perth = paris = unlimited = false;
    }
    void push(const Flight &f, Sticks u, bool sampled = false) {
        if (!frames.empty() && f.flying <= frames.back().t) {
            // A moving vehicle can hit a parked aircraft. Flying time
            // stopped at touchdown, but the road clock kept advancing.
            if (!f.crashed || f.flying < frames.back().t || f.streetOffset <= frames.back().streetOffset)
                return;
            frames.pop_back();
        }
        if (!sampled && ticks++ % 16 && !f.grounded && !f.crashed && !f.done && !f.gateSample())
            return;
        perth = f.perth;
        paris = f.paris;
        unlimited = f.unlimited;
        frames.push_back({f.a, u, f.w, f.wind, f.flying, f.mah, f.amps, f.volts, f.rpm, f.passed, f.mode,
                          f.streetOffset, f.actorWeather, f.actorLight});
        if (f.inWater())
            water.start(f.a, f.w, f.c.totalMass(), f.c.arm, f.waterRpm, f.perth);
        else if (f.crashed && f.impactRpm >= 0)
            impact.start(f);
        if (frames.size() > 36000)
            frames.pop_front();
    }
    double duration() const { return frames.empty() ? 0 : frames.back().t - frames.front().t; }
    double sequenceLength() const {
        return water.valid() ? Immersion::length : impact.valid() ? impact.duration() : 0.;
    }
    double replayLength() const { return duration() + sequenceLength(); }
    WaterView immersionAt(double elapsed) const {
        if (impact.water.valid())
            return {&impact.water, elapsed - impact.waterAt};
        return {&water, elapsed};
    }
    WaterView immersion() const { return immersionAt(play - duration()); }
    ImpactView collision() const { return {&impact, play - duration()}; }
    size_t cursor(double seconds) const {
        if (frames.empty())
            return 0;
        if (seconds >= duration())
            return frames.size() - 1;
        auto it = std::upper_bound(frames.begin(), frames.end(), seconds + frames.front().t,
                                   [](double t, const Sample &s) { return t < s.t; });
        return it == frames.begin() ? 0 : size_t(it - frames.begin() - 1);
    }
    Flight at(const Flight &f) const {
        if (frames.empty())
            return f;
        auto i = cursor(play);
        auto &a = frames[i];
        auto &b = frames[min(i + 1, frames.size() - 1)];
        Flight r = f;
        r.perth = perth;
        r.paris = paris;
        // Waiting on the ground is skipped on the flight timeline. Apply
        // that jump only at the next sample, never across the approach.
        r.streetOffset = a.streetOffset;
        if (a.actorWeather >= 0)
            r.actorWeather = a.actorWeather;
        if (a.actorLight >= 0)
            r.actorLight = a.actorLight;
        r.unlimited = unlimited;
        if (perth)
            r.freeFly = true;
        double s = b.t > a.t ? sat((play + frames.front().t - a.t) / (b.t - a.t)) : 0.;
        r.a = a.a;
        r.a.p = glm::mix(a.a.p, b.a.p, s);
        r.a.q = glm::slerp(a.a.q, b.a.q, s);
        r.a.v = glm::mix(a.a.v, b.a.v, s);
        r.w = a.w;
        r.rpm = a.rpm;
        r.t = r.flying = glm::mix(a.t, b.t, s);
        r.volts = a.volts;
        r.mah = a.mah;
        r.amps = a.amps;
        r.passed = a.passed;
        r.wind = a.wind;
        r.mode = a.mode;
        r.grounded = r.done = r.crashed = false;
        r.waterRpm = -1;
        r.impactRpm = -1;
        r.impactNormal = V(0);
        r.impactVelocity = V(0);
        if (auto wet = immersion()) {
            r.a = wet.pose();
            r.rpm.fill(r.a.rpm);
        } else if (auto hit = collision()) {
            r.a = hit.pose();
            r.rpm.fill(r.a.rpm);
        }
        return r;
    }
    bool save(const Flight &f, const Training &school, bool freeFlight = false) const {
        if (frames.size() < 2)
            return false;
        auto stamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::system_clock::now().time_since_epoch())
                         .count();
        std::string base;
        do {
            base = "runs/vol-" + std::to_string(stamp++);
        } while (std::filesystem::exists(base + ".csv") || std::filesystem::exists(base + ".json"));
        std::ofstream out(base + ".csv");
        const bool withClock = perth && frames.front().actorWeather >= 0;
        const bool withLight = withClock && frames.front().actorLight >= 0;
        out << "t_s,x_m,y_m,z_m,vx,vy,vz,qw,qx,qy,qz,wx,wy,wz,gas,yaw,roll,pitch,fl_rpm,fr_rpm,rr_rpm,rl_rpm,"
               "V,A,mAh,wind_x,wind_y,wind_z,gates,mode"
            << (withClock ? ",street_offset_s,actor_weather" : "") << (withLight ? ",actor_light" : "") << '\n';
        out << std::setprecision(9);
        for (auto &x : frames) {
            if (f.rush.active || (&x == &frames.back() && impact.valid()))
                out << std::setprecision(17);
            auto p = x.a.p, v = x.a.v;
            auto q = x.a.q;
            out << x.t << ',' << p.x << ',' << p.y << ',' << p.z << ',' << v.x << ',' << v.y << ',' << v.z
                << ',' << q.w << ',' << q.x << ',' << q.y << ',' << q.z << ',' << x.w.x << ',' << x.w.y << ','
                << x.w.z << ',' << x.u.gas << ',' << x.u.yaw << ',' << x.u.roll << ',' << x.u.pitch;
            for (auto n : x.rpm)
                out << ',' << n;
            out << ',' << x.volts << ',' << x.amps << ',' << x.mah << ',' << x.wind.x << ',' << x.wind.y
                << ',' << x.wind.z << ',' << x.passed << ',' << modes[x.mode];
            if (withClock)
                out << ',' << std::setprecision(17) << x.streetOffset << ',' << x.actorWeather
                    << std::setprecision(9);
            if (withLight)
                out << ',' << x.actorLight;
            out << '\n';
        }
        std::ofstream json(base + ".json");
        json << "{\n  \"schema\": \"ikaros.flight.v1\",\n";
        if (perth)
            json << std::setprecision(12) << "  \"street_offset_s\": " << frames.front().streetOffset << ",\n";
        if (f.rush.active) {
            const auto &s = f.rush.split;
            // A ghost exported after reopening the recording must keep the original splits.
            json << std::setprecision(std::numeric_limits<double>::max_digits10)
                 << "  \"course\": \"" << f.rush.route().key
                 << "\",\n  \"start_sector\": " << f.rush.first + 1
                 << ",\n  \"race_seconds\": " << f.rush.elapsed(f.flying) << ",\n  \"sector_seconds\": ["
                 << s[0] << ", " << s[1] << ", " << s[2] << "],\n";
        }
        if (impact.valid())
            json << std::setprecision(17) << "  \"impact_rpm\": " << f.impactRpm
                 << ",\n  \"impact_normal\": [" << f.impactNormal.x << ", " << f.impactNormal.y << ", "
                 << f.impactNormal.z << "],\n  \"impact_velocity_mps\": [" << f.impactVelocity.x << ", "
                 << f.impactVelocity.y << ", " << f.impactVelocity.z << "],\n";
        json << "  \"assisted\": " << (assisted ? "true" : "false") << ",\n  \"result\": \""
             << (school.id >= 0 && school.finished ? "passed"
                 : f.rush.active && f.done         ? "passed"
                 : f.done                          ? "landed"
                 : f.crashed                       ? "crash"
                                                   : "stopped")
             << "\",\n  \"cause\": \"" << f.cause << "\",\n  \"seconds\": " << f.flying
             << ",\n  \"distance_m\": " << f.dist << ",\n  \"max_speed_mps\": " << f.maxSpeed
             << ",\n  \"max_altitude_m\": " << f.maxHeight << ",\n  \"gates\": " << f.passed
             << ",\n  \"score\": "
             << (school.id >= 0 && !school.course() ? int(school.progress() * 1000) : f.score())
             << ",\n  \"exercise\": " << school.id + 1 << ",\n  \"landing_mps\": " << f.landing
             << ",\n  \"urban_stops\": " << f.stops << ",\n  \"resting_site\": \""
             << (f.perth && f.grounded && f.started ? siteName(f.resting) : "") << "\""
             << ",\n  \"beacons\": " << f.beacon << ",\n  \"map\": \""
             << (f.paris   ? "paris-seine-v1"
                 : f.perth ? "perth-quay-v1"
                           : "alps")
             << "\""
             << ",\n  \"free\": " << (freeFlight ? "true" : "false")
             << ",\n  \"unlimited\": " << (f.unlimited ? "true" : "false")
             << ",\n  \"battery_C\": " << f.temperature << ",\n  \"mass_kg\": " << f.c.totalMass()
             << ",\n  \"arm_m\": " << f.c.arm << ",\n  \"water_rpm\": " << f.waterRpm
             << ",\n  \"mAh\": " << f.mah << "\n}\n";
        return bool(json.flush()) && bool(out.flush());
    }
};
using Json = std::unique_ptr<json_object, decltype(&json_object_put)>;
inline json_object *field(json_object *j, const char *key) {
    return j ? json_object_object_get(j, key) : nullptr;
}
inline std::string strval(json_object *j) {
    return j && json_object_is_type(j, json_type_string) ? json_object_get_string(j) : "";
}
struct Record {
    std::string base, result, cause;
    int trial = -1, firstSector = 0;
    std::array<double, 3> split{};
    double raceSeconds = 0, streetOffset = 0;
    bool assisted = false, free = false, perth = false, paris = false, unlimited = false;
    int score = 0, exercise = 0, beacons = 0, stops = 0;
    Site resting = Site::None;
    double landing = 0, mass = .665, arm = .084, waterRpm = -1;
    double impactRpm = -1;
    V impactNormal{0}, impactVelocity{0};
    bool validGhost() const {
        return trial < 0 && !assisted && !free && (result == "landed" || result == "passed") &&
               (exercise == 0 || exercise == 6 || exercise == 8);
    }
};
inline std::vector<Record> listLogs(const std::filesystem::path &dir = "runs") {
    using namespace std::filesystem;
    std::vector<Record> entries;
    std::error_code e;
    for (auto &file : directory_iterator(dir, e)) {
        auto p = file.path();
        if (p.extension() != ".json" || !p.filename().string().starts_with("vol-") ||
            !file.is_regular_file(e) || file.file_size(e) > 32768)
            continue;
        Json meta(json_object_from_file(p.c_str()), json_object_put);
        auto val = [&](const char *key) { return field(meta.get(), key); };
        if (strval(val("schema")) != "ikaros.flight.v1")
            continue;
        auto base = p.replace_extension().string();
        if (!is_regular_file(base + ".csv", e))
            continue;
        Record item;
        item.base = base;
        item.result = strval(val("result"));
        item.cause = strval(val("cause"));
        item.assisted = json_object_get_boolean(val("assisted"));
        item.beacons = clamp(json_object_get_int(val("beacons")), 0, Flight::totalBeacons);
        item.paris = strval(val("map")) == "paris-seine-v1";
        item.perth = item.paris || strval(val("map")) == "perth-quay-v1";
        double offset = json_object_get_double(val("street_offset_s"));
        if (item.perth && std::isfinite(offset) && offset >= 0. && offset <= 31536000.)
            item.streetOffset = offset;
        const auto key = strval(val("course"));
        if (item.perth && !key.empty())
            for (int i = 0; i < int(cityTrials.size()); ++i)
                if (cityTrials[i].key == key && cityTrials[i].map == (item.paris ? 0 : 1))
                    item.trial = i;
        if (item.trial >= 0) {
            item.firstSector = std::clamp(json_object_get_int(val("start_sector")), 1, 3) - 1;
            auto sectors = val("sector_seconds");
            if (json_object_is_type(sectors, json_type_array) && json_object_array_length(sectors) == 3)
                for (int i = item.firstSector; i < 3; ++i) {
                    double t = json_object_get_double(json_object_array_get_idx(sectors, i));
                    if (std::isfinite(t) && t > 0. && t < 86400.)
                        item.split[i] = t;
                }
            double seconds = json_object_get_double(val("race_seconds"));
            item.raceSeconds = std::isfinite(seconds) && seconds >= 0. ? seconds : 0.;
        }
        item.stops = max(0, json_object_get_int(val("urban_stops")));
        if (item.perth) {
            auto name = strval(val("resting_site"));
            for (auto site : {Site::Terrain, Site::Deck, Site::Roof, Site::Pad})
                if (name == siteName(site))
                    item.resting = site;
        }
        item.free = json_object_get_boolean(val("free"));
        item.unlimited = json_object_get_boolean(val("unlimited"));
        item.exercise = json_object_get_int(val("exercise"));
        item.score = json_object_get_int(val("score"));
        item.landing = json_object_get_double(val("landing_mps"));
        if (val("mass_kg"))
            item.mass = json_object_get_double(val("mass_kg"));
        if (val("arm_m"))
            item.arm = json_object_get_double(val("arm_m"));
        if (val("water_rpm"))
            item.waterRpm = json_object_get_double(val("water_rpm"));
        auto normal = val("impact_normal");
        if (val("impact_rpm") && json_object_is_type(normal, json_type_array) &&
            json_object_array_length(normal) == 3) {
            item.impactRpm = json_object_get_double(val("impact_rpm"));
            for (int i = 0; i < 3; ++i)
                item.impactNormal[i] = json_object_get_double(json_object_array_get_idx(normal, i));
            auto velocity = val("impact_velocity_mps");
            if (json_object_is_type(velocity, json_type_array) && json_object_array_length(velocity) == 3) {
                V v;
                for (int i = 0; i < 3; ++i)
                    v[i] = json_object_get_double(json_object_array_get_idx(velocity, i));
                if (glm::length(v) <= 150.)
                    item.impactVelocity = v;
            }
        }
        if (std::isfinite(item.landing) && item.exercise >= 0 && item.exercise <= 10)
            entries.push_back(item);
    }
    std::sort(entries.begin(), entries.end(), [](auto &a, auto &b) { return a.base > b.base; });
    return entries;
}
inline bool readLog(const Record &item, Log &dest) {
    std::ifstream in(item.base + ".csv");
    Log log;
    std::string line;
    if (!std::getline(in, line) || !line.starts_with("t_s,x_m,y_m,z_m,"))
        return false;
    const bool withLight = line.ends_with(",mode,street_offset_s,actor_weather,actor_light");
    const bool withClock = withLight || line.ends_with(",mode,street_offset_s,actor_weather");
    while (std::getline(in, line)) {
        if (log.frames.size() >= 36000 || line.size() > 2048)
            return false;
        Sample s{};
        double n[29];
        const char *p = line.c_str();
        for (auto &v : n) {
            char *next = nullptr;
            v = std::strtod(p, &next);
            if (next == p || *next != ',' || !std::isfinite(v) || abs(v) > 1.e8)
                return false;
            p = next + 1;
        }
        std::string_view name(p);
        s.streetOffset = item.streetOffset;
        if (withClock) {
            auto sep = name.find(',');
            if (sep == std::string_view::npos)
                return false;
            name = name.substr(0, sep);
            const char *offset = p + sep + 1;
            char *end = nullptr;
            s.streetOffset = std::strtod(offset, &end);
            if (offset == end || *end != ',' || !std::isfinite(s.streetOffset) || s.streetOffset < 0 ||
                s.streetOffset > 31536000. || end[1] < '0' || end[1] > '3')
                return false;
            s.actorWeather = end[1] - '0';
            if (withLight) {
                if (end[2] != ',' || end[3] < '0' || end[3] > '2' || end[4])
                    return false;
                s.actorLight = end[3] - '0';
            } else if (end[2])
                return false;
        }
        int mode = 0;
        while (mode < modeCount && name != modes[mode])
            ++mode;
        if (mode >= modeCount || n[28] < 0 || n[28] > 3 || n[0] < 0 ||
            (!log.frames.empty() && n[0] <= log.frames.back().t))
            return false;
        s.mode = Mode(mode);
        s.t = n[0];
        s.a.p = {n[1], n[2], n[3]};
        s.a.v = {n[4], n[5], n[6]};
        s.a.q = {n[7], n[8], n[9], n[10]};
        if (abs(glm::length(s.a.q) - 1) > .01)
            return false;
        s.a.q = glm::normalize(s.a.q);
        s.w = {n[11], n[12], n[13]};
        s.u = {n[14], n[15], n[16], n[17]};
        for (int i = 0; i < 4; i++) {
            s.rpm[i] = n[18 + i];
            s.a.rpm += .25 * s.rpm[i];
        }
        s.volts = n[22];
        s.amps = n[23];
        s.mah = n[24];
        s.wind = {n[25], n[26], n[27]};
        s.passed = int(n[28]);
        log.frames.push_back(s);
    }
    if (log.frames.size() < 2 || in.bad())
        return false;
    if (item.result == "crash" && item.cause == "Amerrissage") {
        auto &last = log.frames.back();
        double blades = item.waterRpm >= 0 ? item.waterRpm : log.frames[log.frames.size() - 2].a.rpm;
        log.water.start(last.a, last.w, item.mass, item.arm, blades, item.perth);
    } else if (item.result == "crash" && item.impactRpm >= 0) {
        auto &last = log.frames.back();
        log.impact.start(last.a, last.w, item.mass, item.arm, item.impactRpm, item.impactNormal,
                         item.cause == "Sapin", item.perth, item.paris, item.impactVelocity,
                         last.t + last.streetOffset);
    }
    log.assisted = item.assisted;
    log.perth = item.perth;
    log.paris = item.paris;
    log.unlimited = item.unlimited;
    dest = std::move(log);
    return true;
}
inline int loadBest(std::vector<Record> items, Log &out) {
    std::stable_sort(items.begin(), items.end(), [](auto &a, auto &b) { return a.score > b.score; });
    for (auto &r : items)
        if (r.validGhost() && readLog(r, out) && out.frames.back().passed == 3)
            return r.score;
    out.clear();
    return -1;
}
// Centre de chaque anneau, avec approche horizontale suivie d'une descente verticale.
inline V linePoint(double u) {
    const V knots[] = {start + foot * up, {0, 6, -6},  gate[0],        gate[1],
                       gate[2],           {2, 5, -99}, {2, 4.4, -102}, finish + foot * up};
    int i = clamp(int(u), 0, 6);
    double t = sat(u - i);
    V a = knots[max(0, i - 1)], b = knots[i], c = knots[i + 1], d = knots[min(7, i + 2)];
    return b + .5 * t * ((c - a) + t * ((2. * a - 5. * b + 4. * c - d) + t * (3. * (b - c) + d - a)));
}
struct Review {
    std::array<double, 3> offset{-1, -1, -1}, time{};
    std::array<V, 3> miss{};
    int weak = -1, next = 0;
    double riskAt = 0, descent = 0, lateral = 0;
    std::string headline, tip;
    void examine(const Log &l, const Record &r) {
        *this = Review{};
        if (l.frames.empty())
            return;
        auto &end = l.frames.back();
        riskAt = l.duration();
        descent = r.landing;
        lateral = horiz(end.a.v);
        for (size_t i = 1; i < l.frames.size(); ++i) {
            auto &a = l.frames[i - 1];
            auto &b = l.frames[i];
            int g = a.passed;
            if (g < 0 || g >= 3 || b.passed != g + 1 || a.a.p.z <= b.a.p.z)
                continue;
            double s = sat((gate[g].z - a.a.p.z) / (b.a.p.z - a.a.p.z));
            miss[g] = glm::mix(a.a.p, b.a.p, s) - gate[g];
            offset[g] = glm::length(miss[g]);
            time[g] = std::lerp(a.t, b.t, s) - l.frames.front().t;
            if (weak < 0 || offset[g] > offset[weak])
                weak = g;
        }
        if (r.perth) {
            next = 4;
            if (r.trial >= 0) {
                const auto &track = cityTrials[r.trial];
                std::string_view status =
                    r.result == "passed"
                        ? (r.assisted ? tr("Entraînement", "Practice") : tr("Arrivée", "Finish"))
                        : (r.cause.empty() ? tr("Interruption", "Interrupted") : causeText(r.cause));
                headline = r.result == "passed" ? std::string(track.name()) + " · " + std::string(status)
                                                : std::string(status);
                std::ostringstream result;
                result << track.name() << "   /   " << std::fixed << std::setprecision(3) << r.raceSeconds
                       << " s";
                if (r.result == "passed" && !r.assisted && !r.firstSector)
                    result << "   /   " << medalName(track.medals.award(r.raceSeconds));
                tip = result.str();
                return;
            }
            if (r.cause == "Amerrissage") {
                headline = r.paris ? tr("Immersion dans la Seine", "Splashdown in the Seine")
                                   : tr("Immersion dans la Swan", "Splashdown in the Swan");
                tip = tr("Stabilise la hauteur à 2 m avant de passer sous le pont.",
                         "Hold your altitude at 2 m before flying under the bridge.");
                next = 1;
            } else if (r.result == "crash") {
                headline = causeText(r.cause);
                tip = r.cause == "Atterrissage brutal" ? tr("Freine et descends avec Maj + Ctrl ou L2.",
                                                            "Brake, then descend with Shift + Ctrl or L2.")
                      : r.cause == "Appui insuffisant"
                          ? tr("Vise une zone dégagée avec quatre appuis loin du bord.",
                               "Aim for a clear area where all four feet can land away from the edge.")
                          : tr("Anticipe la sortie du virage et réduis la vitesse avant de changer de cap.",
                               "Look ahead to the exit of the turn and slow down before changing direction.");
            } else if (r.result == "landed") {
                headline = r.paris ? tr("Circuit d’Iéna réussi", "Iéna circuit complete")
                                   : tr("Huit réussi à Perth", "Perth figure eight complete");
                tip = tr("Répète le parcours avec la caméra FPV.", "Fly the route again in FPV.");
                next = 7;
            } else if (r.resting != Site::None) {
                headline =
                    std::string(tr("Posé réussi   /   ", "Landed   /   ")) + siteText(siteName(r.resting));
                tip = tr("Posés hors ponton pendant ce vol   ", "Landings away from the pier   ") +
                      std::to_string(r.stops);
            } else {
                headline = (r.paris ? "Paris  /  " : "Perth  /  ") + std::to_string(r.beacons) +
                           tr(" balises sur 37", " of 37 beacons");
                tip = tr("Rejoins le cercle doré à 2 m de hauteur pour poursuivre le parcours.",
                         "Fly to the gold ring at 2 m to continue the course.");
            }
            return;
        }
        if (r.result == "crash") {
            if (r.cause == "Amerrissage") {
                descent = max(0., -end.a.v.y);
                headline = lateral > 4 ? tr("Impact oblique sur le lac", "Glancing impact on the lake")
                                       : tr("Immersion dans le lac", "Lake splashdown");
                tip = lateral > 4 ? tr("Freine avant de descendre. Garde une marge au-dessus du lac.",
                                       "Brake before descending. Leave some room above the water.")
                      : end.mode == GPS || end.mode == SPORT
                          ? tr("Repasse au neutre plus tôt et stabilise-toi à 2 m du lac.",
                               "Centre the sticks earlier and level off 2 m above the lake.")
                          : tr("Compense ta descente avant de raser la surface.",
                               "Stop descending before skimming the water.");
                next = 1;
            } else if (descent > 1.65) {
                headline = tr("Descente trop rapide", "Descending too fast");
                tip = tr("Relâche les gaz plus tôt. Vise moins de 1 m/s au contact.",
                         "Ease off the throttle sooner. Aim for less than 1 m/s at touchdown.");
            } else if (r.cause == "Impact sur la plateforme" && lateral > 2.25) {
                headline = tr("Trop de vitesse horizontale", "Too much horizontal speed");
                tip = tr("Stabilise le drone au-dessus du H avant de descendre.",
                         "Hover over the H before descending.");
                next = 1;
            } else {
                headline = r.cause.empty() ? "Contact" : causeText(r.cause);
                tip = tr("Ralentis en amont et corrige un axe à la fois.",
                         "Slow down earlier and correct one axis at a time.");
                next = r.exercise > 0 ? r.exercise - 1 : 3;
                if (r.cause == "Sapin") {
                    tip = tr("Prends de la hauteur avant de virer et garde la cime en vue.",
                             "Climb before turning and keep the treetop in sight.");
                    next = 3;
                }
            }
        } else if (r.exercise > 0 && r.exercise != 6 && r.exercise != 8) {
            next = r.result == "passed" ? min(9, r.exercise) : r.exercise - 1;
            headline = r.result == "passed" ? tr("Objectif atteint", "Goal reached")
                                            : tr("Exercice à reprendre", "Try the lesson again");
            tip = lesson(next).tip;
        } else if (weak >= 0 && offset[weak] > .95) {
            riskAt = time[weak];
            next = 5;
            headline = tr("Précision au cercle ", "Accuracy at ring ") + std::to_string(weak + 1);
            auto m = miss[weak];
            tip = std::string(tr("À l’approche, ", "On approach, ")) +
                  (abs(m.x) > abs(m.y) ? (m.x > 0 ? tr("décale-toi vers la gauche.", "move left.")
                                                  : tr("décale-toi vers la droite.", "move right."))
                                       : (m.y > 0 ? tr("descends légèrement.", "descend slightly.")
                                                  : tr("monte légèrement.", "climb slightly.")));
        } else if (r.result == "landed" || r.result == "passed") {
            next = descent > .95 ? 0 : 7;
            headline = next ? tr("Trajectoire maîtrisée", "Course mastered")
                            : tr("Adoucir le posé", "Soften the landing");
            tip = lesson(next).tip;
        } else {
            next = r.free ? 9 : 0;
            headline =
                r.free ? tr("Vol libre", "Free flight") : tr("Approche à terminer", "Complete the approach");
            tip = lesson(next).tip;
        }
    }
};
} // namespace ik
