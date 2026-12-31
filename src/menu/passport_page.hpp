#pragma once
#include "flight_stats.hpp"
#include "passport.hpp"

namespace ik::menu {
// Only open the files when entering the passport. The session owns a snapshot,
// so merely browsing the album never edits the current flight plan.
struct PassportPage {
    enum Tab { Overview, Records, Album, Map };
    static constexpr int photos = int(mystery::places.size());
    static constexpr int train = photos + 1, lastTrain = train + 1, firstTrial = lastTrain + 1;
    static_assert(firstTrial + int(cityTrials.size()) == passport::Profile::total);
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
        if (id == lastTrain)
            return profile.lastTrain;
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
    int suggestion(bool preferVulkan) const {
        // Keep the global rank and records intact. Filter suggestions only.
        for (int i = preferVulkan ? 0 : firstTrial; i < profile.total; ++i)
            if (!entry(i).completed())
                return i;
        // Even a pilot with all golds can improve a personal time.
        int best = firstTrial;
        for (int i = firstTrial + 1; i < profile.total; ++i)
            if (entry(i).medal < entry(best).medal)
                best = i;
        return best;
    }
    int selected(bool preferVulkan = true) const {
        if (tab == Records)
            return record;
        if (tab == Album && !pictures.empty())
            return pictures[image];
        if (tab == Map && !pins.empty())
            return pins[pin];
        // Empty photo tabs still describe a photo, never a time trial
        // (which would incorrectly suggest that a race fills the album).
        if (tab == Album || tab == Map) {
            for (int i = 0; i < photos; ++i)
                if (!entry(i).completed())
                    return i;
            return 0;
        }
        return suggestion(preferVulkan);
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
