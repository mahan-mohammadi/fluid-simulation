#pragma once

#include <iostream>
#include <sstream>
#include <string_view>
#include <mutex>

namespace aqua {

enum class LogLevel {
    Trace,
    Debug,
    Info,
    Warn,
    Error
};

class Logger {
public:
    static void set_level(LogLevel level) noexcept { level_ = level; }

    template <typename... Args>
    static void log(LogLevel level, std::string_view tag, Args&&... args) {
        if (static_cast<int>(level) < static_cast<int>(level_)) {
            return;
        }
        std::ostringstream oss;
        oss << '[' << level_to_str(level) << "] [" << tag << "] ";
        (oss << ... << std::forward<Args>(args));
        oss << '\n';

        std::lock_guard<std::mutex> lock(mutex_);
        auto& out = (level == LogLevel::Error || level == LogLevel::Warn) ? std::cerr : std::cout;
        out << oss.str();
        out.flush();
    }

private:
    static constexpr const char* level_to_str(LogLevel level) noexcept {
        switch (level) {
            case LogLevel::Trace: return "TRACE";
            case LogLevel::Debug: return "DEBUG";
            case LogLevel::Info:  return "INFO";
            case LogLevel::Warn:  return "WARN";
            case LogLevel::Error: return "ERROR";
        }
        return "UNKNOWN";
    }

    inline static LogLevel level_{LogLevel::Info};
    inline static std::mutex mutex_{};
};

} // namespace aqua

#define AQUA_LOG_TRACE(tag, ...) ::aqua::Logger::log(::aqua::LogLevel::Trace, tag, __VA_ARGS__)
#define AQUA_LOG_DEBUG(tag, ...) ::aqua::Logger::log(::aqua::LogLevel::Debug, tag, __VA_ARGS__)
#define AQUA_LOG_INFO(tag, ...)  ::aqua::Logger::log(::aqua::LogLevel::Info,  tag, __VA_ARGS__)
#define AQUA_LOG_WARN(tag, ...)  ::aqua::Logger::log(::aqua::LogLevel::Warn,  tag, __VA_ARGS__)
#define AQUA_LOG_ERROR(tag, ...) ::aqua::Logger::log(::aqua::LogLevel::Error, tag, __VA_ARGS__)
