#pragma once

/// @file
/// @brief Publish/subscribe (Observer pattern).

#include <cstddef>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace miniredis {

/// @brief Observer: receives messages published to the channels it is subscribed to.
class Subscriber {
public:
    /// Virtual destructor for use through the base class.
    virtual ~Subscriber() = default;

    /// @brief Delivers one message.
    ///
    /// Called on the publisher's thread, without any broker lock held.
    ///
    /// @param channel Channel the message was published on.
    /// @param message Text of the message.
    virtual void onMessage(const std::string& channel, const std::string& message) = 0;
};

/// @brief Subject: keeps channels with their subscribers and delivers published messages.
///
/// Subscribers are held weakly, so a destroyed subscriber is simply skipped.
class Broker {
public:
    /// @brief Adds a subscriber; adding it twice has no further effect.
    /// @param channel Channel name.
    /// @param subscriber Receiver of the messages.
    void subscribe(const std::string& channel, const std::shared_ptr<Subscriber>& subscriber);

    /// @brief Removes a subscriber from one channel.
    /// @param channel Channel name.
    /// @param subscriber Subscriber to remove.
    void unsubscribe(const std::string& channel, const Subscriber& subscriber);

    /// @brief Removes a subscriber from every channel.
    /// @param subscriber Subscriber to remove.
    void unsubscribeAll(const Subscriber& subscriber);

    /// @brief Delivers a message to every live subscriber of a channel.
    /// @param channel Channel name.
    /// @param message Text of the message.
    /// @return Number of subscribers the message was handed to.
    std::size_t publish(const std::string& channel, const std::string& message);

    /// @brief Counts the live subscribers of a channel.
    /// @param channel Channel name.
    /// @return Number of subscribers.
    std::size_t subscriberCount(const std::string& channel) const;

private:
    /// Subscribers of one channel.
    using Subscribers = std::vector<std::weak_ptr<Subscriber>>;

    /// Guards channels_.
    mutable std::mutex mutex_;

    /// Subscribers by channel name.
    std::unordered_map<std::string, Subscribers> channels_;
};

}  // namespace miniredis
