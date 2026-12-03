#pragma once

/// @file
/// @brief State pattern for client sessions.

#include <string>

namespace miniredis {

class Connection;

/// @brief State: decides how a connection interprets the lines it receives.
///
/// States hold no data, so the same instance is shared by all connections.
class ConnectionState {
public:
    /// Virtual destructor for use through the base class.
    virtual ~ConnectionState() = default;

    /// @brief Processes one received line.
    /// @param connection Connection that received the line.
    /// @param line Non-blank line without newline.
    /// @return False if the connection should be closed.
    virtual bool handle(Connection& connection, const std::string& line) const = 0;
};

/// @brief State for regular commands, plus SUBSCRIBE to enter the subscribed state.
/// @return The shared instance.
const ConnectionState& normalState();

/// @brief State that allows only SUBSCRIBE, UNSUBSCRIBE and QUIT.
///
/// It returns to the normal state after the last unsubscribe.
///
/// @return The shared instance.
const ConnectionState& subscribedState();

}  // namespace miniredis
