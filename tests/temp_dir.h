#pragma once

/// @file
/// @brief Temporary files for tests.

#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdlib.h>
#include <string>
#include <system_error>

/// @brief Directory that is created for one test and removed afterwards.
class TempDir {
public:
    /// @brief Creates the directory.
    /// @throws std::runtime_error if it cannot be created.
    TempDir() {
        std::string pattern =
            (std::filesystem::temp_directory_path() / "miniredis-XXXXXX").string();
        if (mkdtemp(pattern.data()) == nullptr) {
            throw std::runtime_error("mkdtemp failed");
        }
        path_ = pattern;
    }
    /// Removes the directory with its content.
    ~TempDir() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }
    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;

    /// @brief Builds a path inside the directory.
    /// @param name File name.
    /// @return Full path of the file.
    std::string file(const std::string& name) const { return (path_ / name).string(); }

private:
    /// Path of the directory.
    std::filesystem::path path_;
};

/// @brief Reads a whole file.
/// @param path File to read.
/// @return Its content; empty if it cannot be opened.
inline std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

/// @brief Replaces the content of a file.
/// @param path File to write.
/// @param content New content.
inline void writeFile(const std::string& path, const std::string& content) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out << content;
}
