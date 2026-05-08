#pragma once
#include <iostream>
#include <mutex>
#include <string>

namespace veris {

inline std::mutex& logMutex() {
    static std::mutex m;
    return m;
}

} // namespace veris

// Single-line macro — no backslash-continuation warning
#define VLOG(msg) do { std::lock_guard<std::mutex> _lg(veris::logMutex()); std::cout << msg << "\n"; } while(0)