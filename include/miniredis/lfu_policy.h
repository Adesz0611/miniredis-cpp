#pragma once

/// @file
/// @brief Least-frequently-used eviction.

#include "miniredis/eviction_policy.h"

#include <cstdint>
#include <set>
#include <string>
#include <tuple>
#include <unordered_map>

namespace miniredis {

/// @brief Evicts the least frequently used key; ties are broken by evicting the oldest access.
class LfuPolicy : public EvictionPolicy {
public:
    void onInsert(const std::string& key) override;
    void onAccess(const std::string& key) override;
    void onRemove(const std::string& key) override;
    std::optional<std::string> victim() const override;

private:
    /// Usage of one key.
    struct Stats {
        /// Number of uses.
        std::uint64_t frequency;

        /// Value of tick_ at the last use.
        std::uint64_t lastUsed;
    };

    /// Frequency, last use and key; orders the eviction candidates.
    using Rank = std::tuple<std::uint64_t, std::uint64_t, std::string>;

    /// Logical time, advanced on every use.
    std::uint64_t tick_ = 0;

    /// Usage by key.
    std::unordered_map<std::string, Stats> stats_;

    /// Lowest frequency, then oldest, first.
    std::set<Rank> ranking_;
};

}  // namespace miniredis
