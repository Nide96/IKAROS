#pragma once
#include "flight_stats.hpp"
#include "passport.hpp"

namespace ik::menu {
// Only open the files when entering the passport. The session owns a snapshot,
// so merely browsing the album never edits the current flight plan.
struct PassportPage {
    enum Tab { Overview, Records, Album, Map };
    static constexpr int photos = int(mystery::places.size());
    static constexpr int train = photos + 1, firstTrial = train + 1;
    passport::Profile profile = passport::load();
    flight_stats::Stats stats = flight_stats::load();
    std::vector<int> pictures, pins;
    int tab = Overview, record = 0, image = 0, pin = 0;
    bool reveal = false;
    PassportPage() {
        for (int i = 0; i <= photos; ++i)
            if (!entry(i).file.empty())
                pictures.push_back(i);
        setPins(false);
    }
    const passport::Entry &entry(int id) const {
        if (id < photos)
            return profile.photos.at(id);
        if (id == photos)
            return profile.blue;
        if (id == train)
            return profile.train;
        return profile.trials.at(id - firstTrial);
    }
    void setPins(bool all) {
        reveal = all;
        int previous = pins.empty() ? -1 : pins[pin];
        pins.clear();
        pin = 0;
        for (int i = 0; i < photos; ++i) {
            if (!all && !entry(i).completed())
                continue;
            if (i == previous)
                pin = int(pins.size());
            pins.push_back(i);
        }
    }
    int nextPhoto() const {
        for (int i = 0; i < photos; ++i)
            if (!entry(i).completed())
                return i;
        return 0;
    }
    int selected() const {
        if (tab == Records)
            return record;
        if (tab == Album && !pictures.empty())
            return pictures[image];
        if (tab == Map && !pins.empty())
            return pins[pin];
        return nextPhoto();
    }
    void move(int delta) {
        auto step = [delta](int &value, int n) {
            if (n)
                value = (value + delta % n + n) % n;
        };
        if (tab == Records)
            step(record, firstTrial + int(cityTrials.size()));
        if (tab == Album)
            step(image, int(pictures.size()));
        if (tab == Map)
            step(pin, int(pins.size()));
    }
};
} // namespace ik::menu
