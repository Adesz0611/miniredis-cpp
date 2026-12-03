#pragma once

/// @file
/// @brief Append-only persistence file.

#include "miniredis/command.h"
#include "miniredis/store.h"

#include <mutex>
#include <string>
#include <vector>

namespace miniredis {

/// @brief Append-only file with one command per line.
///
/// Commands are written before they are executed (write-ahead), so a command that could not
/// be logged is never applied.
class AppendOnlyLog {
public:
    /// When the written data is forced to disk.
    enum class Sync {
        /// Never call fsync: survives a process crash, not necessarily a power loss.
        Never,
        /// Call fsync after every entry.
        Always,
    };

    /// @brief Opens the log for appending and creates it if needed.
    /// @param path Path of the log file.
    /// @param sync When to call fsync.
    /// @throws std::system_error if the file cannot be opened.
    /// @throws std::invalid_argument if @p path is a FIFO.
    explicit AppendOnlyLog(std::string path, Sync sync = Sync::Never);

    /// Closes the file.
    ~AppendOnlyLog();

    AppendOnlyLog(const AppendOnlyLog&) = delete;
    AppendOnlyLog& operator=(const AppendOnlyLog&) = delete;

    /// @brief Reads all complete entries of a log file.
    ///
    /// A last line without newline is a write that a crash cut short; it is removed from the file
    /// so that later entries do not get glued to it.
    ///
    /// @param path Path of the log file.
    /// @return The entries in file order; empty if the file does not exist or is not a regular
    ///         file.
    /// @throws std::system_error if an existing file cannot be read.
    static std::vector<std::string> load(const std::string& path);

    /// @brief Appends a line, then runs a command.
    ///
    /// Both happen under one lock, so the order of the entries in the file is the order in which
    /// the commands were applied.
    ///
    /// @param line Protocol line to log, without newline.
    /// @param command Command that the line stands for.
    /// @param store Store the command is run on.
    /// @return The reply of the command.
    /// @throws std::system_error if the line cannot be written; the command is then not run.
    std::string execute(const std::string& line, const Command& command, Store& store);

    /// @brief Replaces the file with the minimal list of commands that rebuilds the store.
    ///
    /// The new file is written aside and renamed over the old one, so a failure keeps the old log
    /// intact.
    ///
    /// @param store Store whose current content is written.
    /// @throws std::system_error if the new file cannot be written or renamed.
    void rewrite(const Store& store);

private:
    /// @brief Opens path_ for appending and stores the descriptor in fd_.
    /// @throws std::system_error if the file cannot be opened.
    /// @throws std::invalid_argument if the path is a FIFO.
    void openFile();

    /// @brief Writes one entry; on failure the file is cut back to its earlier size.
    /// @param line Entry without newline.
    /// @throws std::system_error if writing or fsync fails.
    void append(const std::string& line);

    /// Path of the log file.
    std::string path_;

    /// When to call fsync.
    Sync sync_;

    /// Descriptor of the open log file.
    int fd_ = -1;

    /// Serializes appends, command execution and rewrites.
    std::mutex mutex_;
};

}  // namespace miniredis
