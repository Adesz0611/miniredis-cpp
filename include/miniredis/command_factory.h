#pragma once

/// @file
/// @brief Creation of commands from protocol lines.

#include "miniredis/command.h"

#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace miniredis {

/// @brief A protocol line that is not a valid command.
class ParseError : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

/// @brief Builds Command objects from protocol lines such as "SET key value".
class CommandFactory {
public:
    /// Words of a protocol line.
    using Args = std::vector<std::string>;

    /// Builds a command from the words after its name; throws ParseError if they are invalid.
    using Creator = std::function<std::unique_ptr<Command>(const Args& args)>;

    /// Receives the words of the line (name first) and the created command, and returns the
    /// command to run, either unchanged or wrapped.
    using Decorator = std::function<std::unique_ptr<Command>(const Args& words,
                                                             std::unique_ptr<Command> command)>;

    /// Registers the built-in commands.
    CommandFactory();

    /// @brief Adds or replaces a command.
    /// @param name Command name, case-insensitive.
    /// @param creator Function that builds the command.
    void registerCommand(const std::string& name, Creator creator);

    /// @brief Sets the wrapper applied to every command created afterwards.
    ///
    /// Set it before serving requests.
    ///
    /// @param decorator Wrapper function.
    void setDecorator(Decorator decorator);

    /// @brief Parses one protocol line.
    /// @param line Line without newline.
    /// @return The command, passed through the decorator if one is set.
    /// @throws ParseError for empty lines, unknown commands and invalid arguments.
    std::unique_ptr<Command> create(const std::string& line) const;

private:
    /// Creator functions by upper-case command name.
    std::unordered_map<std::string, Creator> creators_;

    /// Optional wrapper for created commands.
    Decorator decorator_;
};

}  // namespace miniredis
