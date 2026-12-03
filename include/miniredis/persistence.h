#pragma once

/// @file
/// @brief Connects commands to the append-only log.

#include "miniredis/append_only_log.h"
#include "miniredis/command.h"
#include "miniredis/command_factory.h"
#include "miniredis/store.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace miniredis {

/// @brief Decorator: logs the command line before running the wrapped command.
class LoggedCommand : public Command {
public:
    /// @param inner Command to wrap.
    /// @param line Protocol line that is written to the log.
    /// @param log Log to write to; must outlive the command.
    LoggedCommand(std::unique_ptr<Command> inner, std::string line, AppendOnlyLog& log);
    std::string execute(Store& store) const override;

private:
    /// Wrapped command.
    std::unique_ptr<Command> inner_;

    /// Line written to the log.
    std::string line_;

    /// Log that is written.
    AppendOnlyLog& log_;
};

/// @brief Makes SET, DEL and EXPIRE go through the log and adds the COMPACT command.
/// @param factory Factory to extend.
/// @param log Log to write to; must outlive the factory's use.
void registerPersistence(CommandFactory& factory, AppendOnlyLog& log);

/// @brief Outcome of replaying a log.
struct ReplayResult {
    /// Number of executed commands.
    std::size_t applied = 0;

    /// Number of lines that are not valid commands.
    std::size_t skipped = 0;
};

/// @brief Re-executes logged commands without writing to any log.
/// @param lines Log entries in order.
/// @param store Store the commands are applied to.
/// @return How many lines were applied and skipped.
ReplayResult replayLog(const std::vector<std::string>& lines, Store& store);

}  // namespace miniredis
