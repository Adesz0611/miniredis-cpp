#pragma once

/// @file
/// @brief Client for server tests.

#include "miniredis/socket.h"

#include <cstdint>
#include <string>

/// @brief Minimal blocking line-based client for integration tests.
class TestClient {
public:
    /// @brief Connects to a server on 127.0.0.1.
    /// @param port Port of the server.
    explicit TestClient(std::uint16_t port) : sock_(miniredis::Socket::connectLoopback(port)) {}

    /// @brief Sends raw data.
    /// @param data Bytes to send.
    void send(const std::string& data) { sock_.sendAll(data); }

    /// @brief Reads one reply line.
    /// @param timeoutMs Longest wait for more data in milliseconds.
    /// @return The line without newline; empty on timeout or end of stream.
    std::string readLine(int timeoutMs = 2000) {
        for (;;) {
            auto pos = buffer_.find('\n');
            if (pos != std::string::npos) {
                std::string line = buffer_.substr(0, pos);
                buffer_.erase(0, pos + 1);
                return line;
            }
            if (!sock_.waitReadable(timeoutMs)) {
                return "";
            }
            char chunk[1024];
            ssize_t n = sock_.recv(chunk, sizeof(chunk));
            if (n <= 0) {
                return "";
            }
            buffer_.append(chunk, static_cast<std::size_t>(n));
        }
    }

    /// @brief Sends a line and reads the reply.
    /// @param line Line without newline.
    /// @return The reply line.
    std::string command(const std::string& line) {
        send(line + "\n");
        return readLine();
    }

    /// @brief Waits for the server to close the connection.
    /// @param timeoutMs Longest wait in milliseconds.
    /// @return True if the server closed it.
    bool closedByServer(int timeoutMs = 2000) {
        char c;
        return sock_.waitReadable(timeoutMs) && sock_.recv(&c, 1) == 0;
    }

private:
    /// Connection to the server.
    miniredis::Socket sock_;

    /// Received data that has not been returned yet.
    std::string buffer_;
};
