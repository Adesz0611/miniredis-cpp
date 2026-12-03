#pragma once

/// @file
/// @brief Command interface.

#include "miniredis/store.h"

#include <string>

namespace miniredis {

/// @brief A single executable protocol command.
class Command {
public:
    /// Virtual destructor for use through the base class.
    virtual ~Command() = default;

    /// @brief Runs the command.
    /// @param store Store the command works on.
    /// @return The reply line to send back, without newline.
    virtual std::string execute(Store& store) const = 0;
};

}  // namespace miniredis
