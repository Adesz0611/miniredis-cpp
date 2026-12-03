#pragma once

/// @file
/// @brief One client session.

#include "miniredis/command_factory.h"
#include "miniredis/connection_state.h"
#include "miniredis/pubsub.h"
#include "miniredis/socket.h"
#include "miniredis/store.h"

#include <atomic>
#include <cstddef>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

namespace miniredis {

/// @brief One client session.
///
/// It runs on a single pool thread, but as a Subscriber it is also written to by publisher
/// threads, so all writes to the socket are serialized. Must be owned by a std::shared_ptr.
class Connection : public Subscriber, public std::enable_shared_from_this<Connection> {
public:
    /// @param socket Connected client socket, owned by the connection.
    /// @param store Store the commands work on; must outlive the connection.
    /// @param factory Creates the commands; must outlive the connection.
    /// @param broker Publish/subscribe broker; must outlive the connection.
    Connection(Socket socket, Store& store, const CommandFactory& factory, Broker& broker);

    /// @brief Handles the client until it disconnects or the server stops.
    /// @param running The loop ends when this becomes false.
    void serve(const std::atomic<bool>& running);

    /// @brief Writes "message <channel> <text>" to the client.
    /// @param channel Channel the message was published on.
    /// @param message Text of the message.
    void onMessage(const std::string& channel, const std::string& message) override;

    /// @brief Sends one reply line.
    /// @param line Reply without newline.
    /// @return False if the client is gone.
    bool reply(const std::string& line);

    /// @brief Runs a regular command.
    /// @param line Protocol line without newline.
    /// @return The reply text; an "ERR ..." line for invalid input or a failed log write.
    std::string execute(const std::string& line);

    /// @brief Subscribes to a channel and sends the acknowledgement.
    ///
    /// The acknowledgement is always sent before any message of that channel.
    ///
    /// @param channel Channel name.
    /// @return False if the client is gone.
    bool subscribe(const std::string& channel);

    /// @brief Unsubscribes from a channel and sends the acknowledgement.
    /// @param channel Channel name.
    /// @return False if the client is gone.
    bool unsubscribe(const std::string& channel);

    /// @brief Lists the current subscriptions.
    /// @return Channel names in alphabetical order.
    std::vector<std::string> subscribedChannels() const;

    /// @brief Counts the current subscriptions.
    /// @return Number of subscribed channels.
    std::size_t subscriptionCount() const { return channels_.size(); }

    /// @brief Changes how the following lines are interpreted.
    /// @param state New state; must outlive the connection.
    void setState(const ConnectionState& state) { state_ = &state; }

private:
    /// @brief Receives data and processes it line by line.
    /// @param running The loop ends when this becomes false.
    void readLoop(const std::atomic<bool>& running);

    /// @brief Processes one line.
    /// @param line Line without newline.
    /// @return False if the connection should be closed.
    bool handleLine(const std::string& line);

    /// @brief Sends a line while the caller holds writeMutex_.
    ///
    /// A client that cannot take it is dropped.
    ///
    /// @param line Line without newline.
    /// @return False if the line could not be sent.
    bool sendLocked(const std::string& line);

    /// @brief Sends a final error, then reads and discards what the client still sends.
    ///
    /// Closing with unread data would make TCP reset the connection and the client could lose
    /// the error.
    ///
    /// @param message Error line without newline.
    /// @param running Discarding stops when this becomes false.
    void reject(const std::string& message, const std::atomic<bool>& running);

    /// Client socket.
    Socket socket_;

    /// Store the commands work on.
    Store& store_;

    /// Creates the commands.
    const CommandFactory& factory_;

    /// Publish/subscribe broker.
    Broker& broker_;

    /// Interprets the received lines.
    const ConnectionState* state_ = &normalState();

    /// Channels this client is subscribed to.
    std::set<std::string> channels_;

    /// Serializes writes to the socket.
    std::mutex writeMutex_;
};

}  // namespace miniredis
