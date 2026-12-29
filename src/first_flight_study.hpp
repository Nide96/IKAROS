#pragma once
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string_view>

// Opt-in, local 0.51 study. The menu and game are separate Linux processes.
// CLOCK_MONOTONIC shares their epoch with Python's time.monotonic_ns().
namespace ik::study {
inline void note(const char *event, const char *course = "-", const char *result = "-") {
    const char *setting = std::getenv("IKAROS_STUDY_057");
    const bool keyed = setting && std::string_view(setting) == "1";
    const char *enabled = std::getenv("IKAROS_STUDY_051");
    if (!keyed && (!enabled || std::string_view(enabled) != "1"))
        return;
    timespec t{};
    if (clock_gettime(CLOCK_MONOTONIC, &t) != 0)
        return;
    if (FILE *file = std::fopen(keyed ? "local/study-057.tsv" : "local/study.tsv", "a")) {
        const auto ns = t.tv_sec * 1000000000LL + t.tv_nsec;
        if (keyed)
            std::fprintf(file, "%lld\t%s\t%s\t%s\n", ns, event, course, result);
        else
            std::fprintf(file, "%lld\t%s\n", ns, event);
        std::fclose(file);
    }
}
} // namespace ik::study

#include <filesystem>
#include <stdexcept>
namespace ik::study {
inline void requireRehearsal() {
    namespace fs = std::filesystem;
    const auto dir = fs::current_path();
    const char *profile = std::getenv("IKAROS_REHEARSAL_051");
    if (!profile || dir != fs::path(profile) || !dir.filename().string().starts_with("decouverte-") ||
        dir.parent_path().filename() != "build" || !fs::is_directory("local") || fs::is_symlink("local") ||
        !fs::is_regular_file("local/benchmark-gpu.txt") || fs::exists("local/defis"))
        throw std::runtime_error("Ce scénario nécessite un profil jetable du relais.");
}
} // namespace ik::study
