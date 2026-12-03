#pragma once

/// @file
/// @brief RAII wrapper for TCP sockets.

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <sys/types.h>

namespace miniredis {

/// @brief Owning wrapper around a TCP socket file descriptor.
///
/// Closes the descriptor on destruction. Functions that fail unexpectedly throw
/// std::system_error.
class Socket {
public:
    /// Creates an invalid socket that owns nothing.
    Socket() = default;

    /// @brief Takes ownership of a descriptor.
    /// @param fd Open socket descriptor.
    explicit Socket(int fd) : fd_(fd) {}

    /// Closes the descriptor.
    ~Socket();

    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    /// @brief Move constructor.
    /// @param other Source, left invalid.
    Socket(Socket&& other) noexcept;

    /// @brief Move assignment; closes the currently owned descriptor.
    /// @param other Source, left invalid.
    /// @return This socket.
    Socket& operator=(Socket&& other) noexcept;

    /// @brief Creates a listening socket on 127.0.0.1.
    /// @param port TCP port; 0 lets the OS pick a free one.
    /// @param backlog Length of the queue of pending connections.
    /// @return The listening socket.
    /// @throws std::system_error on failure.
    static Socket listenLoopback(std::uint16_t port, int backlog = 128);

    /// @brief Connects to a server on 127.0.0.1.
    /// @param port TCP port of the server.
    /// @return The connected socket.
    /// @throws std::system_error on failure.
    static Socket connectLoopback(std::uint16_t port);

    /// @brief Checks ownership.
    /// @return True if the socket owns a descriptor.
    bool valid() const { return fd_ >= 0; }

    /// @brief Reads the bound port.
    /// @return The local TCP port.
    /// @throws std::system_error on failure.
    std::uint16_t localPort() const;

    /// @brief Waits for a pending connection and accepts it.
    /// @param timeoutMs Longest wait in milliseconds.
    /// @return The client socket, or std::nullopt on timeout.
    /// @throws std::system_error on failure.
    std::optional<Socket> acceptFor(int timeoutMs);

    /// @brief Waits until the socket can be read.
    /// @param timeoutMs Longest wait in milliseconds.
    /// @return True if data or end of stream can be read without blocking.
    /// @throws std::system_error if polling fails.
    bool waitReadable(int timeoutMs) const;

    /// @brief Receives data.
    /// @param buffer Destination.
    /// @param length Size of the destination.
    /// @return Number of bytes read, 0 on end of stream, -1 on error.
    ssize_t recv(char* buffer, std::size_t length);

    /// @brief Sends the whole data.
    /// @param data Bytes to send.
    /// @param timeout Longest time for the whole call; without it the call blocks as long as
    ///        needed.
    /// @return False if the peer is gone or the data could not be handed over in time.
    bool sendAll(std::string_view data,
                 std::optional<std::chrono::milliseconds> timeout = std::nullopt);

    /// Signals end of stream to the peer while keeping the receive side open.
    void shutdownWrite();

    /// Ends both directions: pending and later calls return at once.
    void shutdownBoth();

    /// Closes the descriptor; safe to call more than once.
    void close();

private:
    /// Owned descriptor, -1 if none.
    int fd_ = -1;
};

}  // namespace miniredis
