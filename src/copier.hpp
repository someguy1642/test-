#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace bdc {

struct OperationResult {
    bool success{false};
    std::uintmax_t files{0};
    std::uintmax_t bytes{0};
    std::string message;
};

// Copies regular files and directory structure. Symlinks and special files are skipped.
OperationResult copy_tree(const std::filesystem::path& source,
                          const std::filesystem::path& destination);

// Compares relative file paths, sizes, and SHA-256 digests in two directory trees.
OperationResult verify_tree(const std::filesystem::path& source,
                            const std::filesystem::path& destination);

std::string sha256_file(const std::filesystem::path& path);

} // namespace bdc
