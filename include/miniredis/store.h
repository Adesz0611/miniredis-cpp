#pragma once

/// @file
/// @brief Thread-safe key-value storage.

#include "miniredis/clock.h"
#include "miniredis/eviction_policy.h"

#include <chrono>
#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace miniredis {

/// @brief Thread-safe in-memory key-value storage with optional per-key expiry.
class Store {
public:
    /// @brief Creates a store without a key limit.
    /// @param clock Time source; must outlive the store.
    explicit Store(const Clock& clock = SystemClock::instance());

    /// @brief Creates a store holding a limited number of keys.
    ///
    /// When it is full, the policy picks the key to evict.
    ///
    /// @param capacity Maximum number of keys, 0 means unlimited.
    /// @param policy Eviction policy; required if @p capacity is not zero.
    /// @param clock Time source; must outlive the store.
    /// @throws std::invalid_argument if there is a limit but no policy.
    Store(std::size_t capacity, std::unique_ptr<EvictionPolicy> policy,
          const Clock& clock = SystemClock::instance());

    /// @brief Writes a key and clears any expiry on it.
    /// @param key Key to write.
    /// @param value New value.
    void set(const std::string& key, std::string value);

    /// @brief Reads a key.
    /// @param key Key to read.
    /// @return The value, or std::nullopt if the key is missing or expired.
    std::optional<std::string> get(const std::string& key) const;

    /// @brief Removes a key.
    /// @param key Key to remove.
    /// @return True if a live key was removed.
    bool del(const std::string& key);

    /// @brief Makes a key expire.
    /// @param key Key to change.
    /// @param ttl Time from now until the key expires.
    /// @return False if the key does not exist.
    bool expire(const std::string& key, std::chrono::milliseconds ttl);

    /// @brief Result of ttl().
    struct TtlInfo {
        /// True if the key is present and not expired.
        bool exists = false;

        /// Time left; empty if the key never expires.
        std::optional<std::chrono::milliseconds> remaining;
    };

    /// @brief Queries the expiry of a key.
    ///
    /// Does not count as an access for the eviction policy.
    ///
    /// @param key Key to query.
    /// @return Whether the key exists and how long it has left.
    TtlInfo ttl(const std::string& key) const;

    /// @brief Drops all expired keys.
    /// @return Number of removed keys.
    std::size_t removeExpired();

    /// @brief One key in a snapshot.
    struct SnapshotItem {
        /// The key.
        std::string key;

        /// Its value.
        std::string value;

        /// Time left; empty if the key never expires.
        std::optional<std::chrono::milliseconds> ttl;
    };

    /// @brief Takes a consistent copy of all live keys.
    /// @return The keys in unspecified order.
    std::vector<SnapshotItem> snapshot() const;

    /// @brief Counts the live keys.
    /// @return Number of keys that are not expired.
    std::size_t size() const;

private:
    /// Stored data of one key.
    struct Entry {
        /// The value.
        std::string value;

        /// Expiry time; empty if the key never expires.
        std::optional<Clock::TimePoint> expiresAt;
    };

    /// @brief Checks the expiry of an entry.
    /// @param entry Entry to check.
    /// @return True if its time has passed.
    bool isExpired(const Entry& entry) const;

    /// @brief Drops all expired keys; the caller holds mutex_.
    /// @return Number of removed keys.
    std::size_t removeExpiredLocked();

    /// Evicts keys until a new one fits; the caller holds mutex_.
    void makeRoom();

    /// Time source.
    const Clock& clock_;

    /// Maximum number of keys, 0 means unlimited.
    std::size_t capacity_ = 0;

    /// Chooses the keys to evict; may be empty.
    std::unique_ptr<EvictionPolicy> policy_;

    /// Guards data_ and policy_.
    mutable std::mutex mutex_;

    /// Entries by key.
    std::unordered_map<std::string, Entry> data_;
};

}  // namespace miniredis
