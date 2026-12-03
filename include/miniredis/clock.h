#pragma once

/// @file
/// @brief Injectable time source.

#include <chrono>

namespace miniredis {

/// @brief Source of time, injected so that expiry can be tested deterministically.
class Clock {
public:
    /// Point in time of a monotonic clock.
    using TimePoint = std::chrono::steady_clock::time_point;

    /// Virtual destructor for use through the base class.
    virtual ~Clock() = default;

    /// @brief Reads the clock.
    /// @return The current time.
    virtual TimePoint now() const = 0;
};

/// @brief Clock backed by std::chrono::steady_clock.
class SystemClock : public Clock {
public:
    TimePoint now() const override { return std::chrono::steady_clock::now(); }

    /// @brief Shared instance used by default.
    /// @return Reference that stays valid for the whole program.
    static const SystemClock& instance() {
        static const SystemClock clock;
        return clock;
    }
};

}  // namespace miniredis
