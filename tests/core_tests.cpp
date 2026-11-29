#include "copier.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

int main() {
    const auto root = fs::temp_directory_path() / "bdc-core-test";
    const auto source = root / "source";
    const auto destination = root / "destination";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(source / "nested");
    {
        std::ofstream file(source / "nested" / "sample.txt", std::ios::binary);
        file << "Blu-ray Copier test payload\n";
    }
    const auto copied = bdc::copy_tree(source, destination);
    if (!copied.success || copied.files != 1) return 1;
    const auto verified = bdc::verify_tree(source, destination);
    if (!verified.success || verified.files != 1) return 2;
    {
        std::ofstream file(destination / "nested" / "sample.txt", std::ios::binary | std::ios::trunc);
        file << "corrupted";
    }
    const auto rejected = bdc::verify_tree(source, destination);
    if (rejected.success) return 3;
    fs::remove_all(root, ec);
    std::cout << "PASS: copy, SHA-256 verification, and corruption detection\n";
    return 0;
}
