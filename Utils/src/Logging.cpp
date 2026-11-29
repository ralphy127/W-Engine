#include "Utils/Logging.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>

namespace utils {

namespace {

struct PriorityFormat {
    std::string_view label;
    std::string_view colorCode;
};

constexpr std::string_view categoryToString(int category) noexcept {
    switch (category) {
        case SDL_LOG_CATEGORY_APPLICATION: return "APP";
        case SDL_LOG_CATEGORY_ERROR:       return "ERROR";
        case SDL_LOG_CATEGORY_SYSTEM:      return "SYSTEM";
        case SDL_LOG_CATEGORY_RENDER:      return "RENDER";
        case SDL_LOG_CATEGORY_AUDIO:       return "AUDIO";
        case SDL_LOG_CATEGORY_INPUT:       return "INPUT";
        case SDL_LOG_CATEGORY_TEST:        return "TEST";
        case LOG_CATEGORY_SETUP:           return "SETUP";
        case LOG_CATEGORY_CLEANUP:         return "CLEANUP";
        default:                           return "OTHER";
    }
}

constexpr PriorityFormat priorityToFormat(SDL_LogPriority priority) noexcept {
    switch (priority) {
        case SDL_LOG_PRIORITY_CRITICAL: return {"CRITICAL", "\033[1;31m"};
        case SDL_LOG_PRIORITY_ERROR:    return {"ERROR",    "\033[38;5;208m"};
        case SDL_LOG_PRIORITY_WARN:     return {"WARN",     "\033[1;33m"};
        case SDL_LOG_PRIORITY_INFO:     return {"INFO",     "\033[1;34m"};
        case SDL_LOG_PRIORITY_DEBUG:    return {"DEBUG",    "\033[0;37m"};
        case SDL_LOG_PRIORITY_VERBOSE:  return {"VERBOSE",  "\033[1;30m"};
        default:                        return {"UNKNOWN",  "\033[0m"};
    }
}

} // namespace

void consoleSDLLogger(void*, int category, SDL_LogPriority priority, const char* message) {
    const auto nowClock = std::chrono::system_clock::now();
    const auto nowTime = std::chrono::system_clock::to_time_t(nowClock);
    const auto* now = std::localtime(&nowTime);

    std::ostringstream timestamp;
    timestamp << std::put_time(now, "%Y-%m-%d %H:%M:%S");

    const auto categoryStr = categoryToString(category);
    const auto priorityFmt = priorityToFormat(priority);

    constexpr int categoryWidth = 12;
    constexpr int priorityWidth = 8;

    std::cout << "[" << timestamp.str() << "] "
              << std::left << std::setw(categoryWidth) << ("[" + std::string(categoryStr) + "] ")
              << priorityFmt.colorCode << std::left << std::setw(priorityWidth)
              << priorityFmt.label
              << "\033[0m" << " : " << message
              << std::endl;
}

void Logger::logDebugEvery(
    const std::string& key,
    ClockType::duration interval,
    const std::string& message) {

    if (!shouldLog(key, interval)) {
        return;
    }

    SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "[%s] %s", key.c_str(), message.c_str());

    _lastLogTimes[key] = ClockType::now();
}

bool Logger::shouldLog(const std::string& key, ClockType::duration interval) {
    const auto now = ClockType::now();
    const auto [it, inserted] = _lastLogTimes.try_emplace(key, now);

    return inserted || now - it->second >= interval;
}

}