#pragma once

/// @file
/// @brief TCP server.

#include "miniredis/command_factory.h"
#include "miniredis/pubsub.h"
#include "miniredis/socket.h"
#include "miniredis/store.h"
#include "miniredis/thread_pool.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <thread>

namespace miniredis {

/// @brief Line-based TCP server.
///
/// Every connection occupies one pool thread while it is open, so the number of threads is
/// also the number of clients served concurrently.
class Server {
public:
    /// @param store Store shared by all clients; must outlive the server.
    /// @param factory Creates the commands; must outlive the server.
    /// @param broker Publish/subscribe broker; must outlive the server.
    /// @param threads Number of worker threads.
    /// @throws std::system_error if the threads cannot be started.
    Server(Store& store, const CommandFactory& factory, Broker& broker, std::size_t threads);

    /// Stops the server and waits for the worker threads.
    ~Server();

    /// @brief Starts listening on 127.0.0.1 and accepting clients.
    /// @param port TCP port; 0 picks a free one.
    /// @return The bound port.
    /// @throws std::logic_error if the server is already running.
    /// @throws std::system_error if the port cannot be bound.
    std::uint16_t start(std::uint16_t port);

    /// Stops accepting clients and tells the open connections to end.
    void stop();

private:
    /// Accepts clients and hands them to the pool until the server stops.
    void acceptLoop();

    /// Store shared by all clients.
    Store& store_;

    /// Creates the commands.
    const CommandFactory& factory_;

    /// Publish/subscribe broker.
    Broker& broker_;

    /// Listening socket.
    Socket listener_;

    /// Thread running acceptLoop().
    std::thread acceptor_;

    /// Cleared to make the loops end.
    std::atomic<bool> running_{false};

    /// Serves the connections. Declared last, because its tasks read running_ and it must
    /// be destroyed first.
    ThreadPool pool_;
};

}  // namespace miniredis
