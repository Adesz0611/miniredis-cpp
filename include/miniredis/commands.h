#pragma once

/// @file
/// @brief Concrete protocol commands.

#include "miniredis/command.h"

#include <chrono>
#include <string>

namespace miniredis {

class Broker;
class CommandFactory;

/// @brief SET: stores a value and replies "OK".
class SetCommand : public Command {
public:
    /// @param key Key to write.
    /// @param value New value of the key.
    SetCommand(std::string key, std::string value);
    std::string execute(Store& store) const override;

private:
    /// Key the command works on.
    std::string key_;
    /// Value to store.
    std::string value_;
};

/// @brief GET: replies with the value, or "(nil)" if the key is missing.
class GetCommand : public Command {
public:
    /// @param key Key to read.
    explicit GetCommand(std::string key);
    std::string execute(Store& store) const override;

private:
    /// Key the command works on.
    std::string key_;
};

/// @brief DEL: replies "1" if a key was removed, otherwise "0".
class DelCommand : public Command {
public:
    /// @param key Key to remove.
    explicit DelCommand(std::string key);
    std::string execute(Store& store) const override;

private:
    /// Key the command works on.
    std::string key_;
};

/// @brief EXPIRE: replies "1" if the expiry was set, "0" if the key is missing.
class ExpireCommand : public Command {
public:
    /// @param key Key that should expire.
    /// @param ttl Time until the key expires.
    ExpireCommand(std::string key, std::chrono::seconds ttl);
    std::string execute(Store& store) const override;

private:
    /// Key the command works on.
    std::string key_;
    /// Time until the key expires.
    std::chrono::seconds ttl_;
};

/// @brief TTL: replies with the seconds left (rounded up), -1 if the key never expires, -2 if it
/// is missing.
class TtlCommand : public Command {
public:
    /// @param key Key to query.
    explicit TtlCommand(std::string key);
    std::string execute(Store& store) const override;

private:
    /// Key the command works on.
    std::string key_;
};

/// @brief PUBLISH: replies with the number of subscribers that received the message.
class PublishCommand : public Command {
public:
    /// @param broker Broker that delivers the message; must outlive the command.
    /// @param channel Channel to publish on.
    /// @param message Text of the message.
    PublishCommand(Broker& broker, std::string channel, std::string message);
    std::string execute(Store&) const override;

private:
    /// Broker that delivers the message.
    Broker& broker_;
    /// Channel to publish on.
    std::string channel_;
    /// Text of the message.
    std::string message_;
};

/// @brief Adds PUBLISH to the factory.
///
/// PUBLISH needs a broker, which the built-in commands do not.
///
/// @param factory Factory to extend.
/// @param broker Broker used by the created commands; must outlive the factory.
void registerPublish(CommandFactory& factory, Broker& broker);

}  // namespace miniredis
