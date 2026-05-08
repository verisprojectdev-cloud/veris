#pragma once
#include <iostream>
#include <mutex>
#include <sstream>

// Thread-safe logger for Veris
// Usage: VLOG("[Miner] Block found");
// All threads share one mutex — output never interleaves again.

namespace veris {

inline std::mutex& logMutex() {
    static std::mutex m;
    return m;
}

template<typename T>
inline void vlog(T&& msg) {
    std::lock_guard<std::mutex> lock(logMutex());
    std::cout << std::forward<T>(msg) << "\n";
}

} // namespace veris

// Convenience macro — works anywhere
#define VLOG(msg) do { \
    std::lock_guard<std::mutex> _vlog_lock(veris::logMutex()); \
    std::cout << msg << "\n"; \
} while(0)