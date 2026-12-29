#pragma once
#include <cerrno>
#include <chrono>
#include <mutex>

namespace bezwrite {
// Rate-limit repeated user retries after an OS permission denial. No automatic retry.
class LaunchRetryGate {
public:
    using Clock=std::chrono::steady_clock;
    std::chrono::seconds remaining(Clock::time_point now=Clock::now()) const {
        std::lock_guard lock(mutex_);
        return now<deadline_?std::chrono::ceil<std::chrono::seconds>(deadline_-now):std::chrono::seconds::zero();
    }
    void recordResult(int result,Clock::time_point now=Clock::now()) {
        std::lock_guard lock(mutex_);
        deadline_=(result==EPERM||result==EACCES)?now+std::chrono::seconds(5):Clock::time_point::min();
    }
private:
    mutable std::mutex mutex_;
    Clock::time_point deadline_=Clock::time_point::min();
};
}
