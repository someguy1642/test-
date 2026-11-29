#include "copier.hpp"
#include "drive_enumerator.hpp"

#include <iostream>
#include <string>

namespace {
void usage() {
    std::cout << "Blue-ray Copier 0.1.0\n"
              << "Usage:\n"
              << "  blue-ray-copier drives\n"
              << "  blue-ray-copier copy-files <source-directory> <destination-directory>\n"
              << "  blue-ray-copier verify <source-directory> <destination-directory>\n";
}
void print_result(const bdc::OperationResult& result) {
    std::cout << (result.success ? "SUCCESS: " : "ERROR: ") << result.message << '\n'
              << "Files: " << result.files << " | Bytes: " << result.bytes << '\n';
}
}

int main(int argc, char** argv) {
    if (argc < 2) { usage(); return 2; }
    const std::string command = argv[1];
    if (command == "drives") {
        const auto drives = bdc::enumerate_optical_drives();
        if (drives.empty()) std::cout << "No optical drives detected.\n";
        for (const auto& drive : drives) std::cout << drive.path << "  " << drive.description << '\n';
        return 0;
    }
    if ((command == "copy-files" || command == "verify") && argc == 4) {
        const auto result = command == "copy-files"
            ? bdc::copy_tree(argv[2], argv[3])
            : bdc::verify_tree(argv[2], argv[3]);
        print_result(result);
        return result.success ? 0 : 1;
    }
    usage();
    return 2;
}
