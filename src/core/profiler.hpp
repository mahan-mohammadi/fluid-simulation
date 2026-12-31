#pragma once

#include "core/types.hpp"
#include <chrono>
#include <string>
#include <unordered_map>

namespace aqua {

class Profiler {
public:
    using Clock = std::chrono::steady_clock;

    static Profiler& instance() noexcept {
        static Profiler inst;
        return inst;
    }

    void record(const std::string& name, f64 ms) {
        auto& sample = samples_[name];
        sample.last_ms = ms;
        sample.avg_ms = (sample.count == 0) ? ms : (sample.avg_ms * 0.9 + ms * 0.1);
        ++sample.count;
    }

    [[nodiscard]] f64 last_ms(const std::string& name) const {
        auto it = samples_.find(name);
        return it != samples_.end() ? it->second.last_ms : 0.0;
    }

    [[nodiscard]] f64 avg_ms(const std::string& name) const {
        auto it = samples_.find(name);
        return it != samples_.end() ? it->second.avg_ms : 0.0;
    }

    void reset() { samples_.clear(); }

private:
    struct Sample {
        f64 last_ms{0.0};
        f64 avg_ms{0.0};
        u64 count{0};
    };

    std::unordered_map<std::string, Sample> samples_;
};

class ScopedTimer {
public:
    explicit ScopedTimer(std::string name)
        : name_(std::move(name)), start_(Profiler::Clock::now()) {}

    ~ScopedTimer() {
        const auto end = Profiler::Clock::now();
        const f64 ms = std::chrono::duration<f64, std::milli>(end - start_).count();
        Profiler::instance().record(name_, ms);
    }

    ScopedTimer(const ScopedTimer&) = delete;
    ScopedTimer& operator=(const ScopedTimer&) = delete;

private:
    std::string name_;
    Profiler::Clock::time_point start_;
};

} // namespace aqua

#define AQUA_PROFILE_SCOPE(name) ::aqua::ScopedTimer aqua_timer_##__LINE__(name)
