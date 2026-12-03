#pragma once

/// @file
/// @brief Clock for tests.

#include "miniredis/clock.h"

/// @brief Clock that only moves when the test advances it.
class ManualClock : public miniredis::Clock {
public:
    TimePoint now() const override { return now_; }

    /// @brief Moves the time forward.
    /// @param d Amount of time.
    void advance(std::chrono::nanoseconds d) { now_ += d; }

private:
    /// Current time.
    TimePoint now_{};
};
