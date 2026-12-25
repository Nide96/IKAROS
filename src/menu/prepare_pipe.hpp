#pragma once
#ifdef __linux__
#include <charconv>
#include <cstdlib>
#include <fcntl.h>
#include <string_view>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace ik::menu {
// Only the process that replaced jouer.sh can own this write end. Closing
// it also handles failures, crashes and returns before a window was shown.
// The in-menu progress channel for the flight uses a separate lifetime.
inline void finishPreparation() {
#ifdef __linux__
    static const bool closed = [] {
        constexpr char key[] = "IKAROS_PREPARATION_PIPE";
        const char *tag = std::getenv(key);
        if (!tag)
            return false;
        int pid = -1, fd = -1;
        const char *end = tag + std::string_view(tag).size();
        const auto id = std::from_chars(tag, end, pid);
        if (id.ec != std::errc{} || pid != getpid() || id.ptr == end || *id.ptr != ':')
            return false;
        const auto number = std::from_chars(id.ptr + 1, end, fd);
        struct stat st{};
        if (number.ec != std::errc{} || number.ptr != end || fd < 10 || fstat(fd, &st) ||
            !S_ISFIFO(st.st_mode) || (fcntl(fd, F_GETFL) & O_ACCMODE) != O_WRONLY)
            return false;
        unsetenv(key);
        return close(fd) == 0;
    }();
    (void)closed;
#endif
}
} // namespace ik::menu
