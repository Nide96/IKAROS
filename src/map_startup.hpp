#pragma once
#include <algorithm>
#include <exception>
#include <system_error>
#include <thread>

namespace ik::map_startup {
// The count includes the caller. Leave headroom for graphics and the launcher.
inline unsigned lanes(unsigned available = std::thread::hardware_concurrency()) {
    return std::clamp(available, 1u, 6u);
}

// Each operation writes its own storage. Destruction joins during unwinding,
// including when an independent read fails before the explicit wait.
class Task {
    std::exception_ptr error;
    std::jthread worker;

  public:
    template <class Work> Task(bool parallel, Work work) {
        if (parallel)
            try {
                worker = std::jthread([this, work]() mutable {
                    try {
                        work();
                    } catch (...) {
                        error = std::current_exception();
                    }
                });
                return;
            } catch (const std::system_error &) {
                // Thread quotas must not prevent a map from loading.
            }
        work();
    }
    Task(const Task &) = delete;
    Task &operator=(const Task &) = delete;
    void wait() {
        if (worker.joinable())
            worker.join();
        if (error)
            std::rethrow_exception(error);
    }
};
} // namespace ik::map_startup
