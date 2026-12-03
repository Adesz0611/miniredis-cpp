#pragma once

/// @file
/// @brief Strategy interface for eviction.

#include <optional>
#include <string>

namespace miniredis {

/// @brief Decides which key to evict when the store is full.
///
/// The store calls these methods with its lock held, so implementations need no locking.
class EvictionPolicy {
public:
    /// Virtual destructor for use through the base class.
    virtual ~EvictionPolicy() = default;

    /// @brief A new key was added to the store.
    /// @param key The added key.
    virtual void onInsert(const std::string& key) = 0;

    /// @brief An existing key was read or overwritten.
    /// @param key The accessed key.
    virtual void onAccess(const std::string& key) = 0;

    /// @brief A key left the store.
    /// @param key The removed key.
    virtual void onRemove(const std::string& key) = 0;

    /// @brief Picks the key that should be evicted next.
    /// @return The key, or std::nullopt if no keys are tracked.
    virtual std::optional<std::string> victim() const = 0;
};

}  // namespace miniredis
