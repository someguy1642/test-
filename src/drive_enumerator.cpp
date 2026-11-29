#include "drive_enumerator.hpp"

#include <filesystem>
#include <fstream>
#include <string>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace bdc {
std::vector<OpticalDrive> enumerate_optical_drives() {
    std::vector<OpticalDrive> drives;
#ifdef _WIN32
    const DWORD mask = GetLogicalDrives();
    for (unsigned int i = 0; i < 26; ++i) {
        if ((mask & (1u << i)) == 0) continue;
        const std::string root = std::string(1, static_cast<char>('A' + i)) + ":\\";
        if (GetDriveTypeA(root.c_str()) == DRIVE_CDROM) drives.push_back({root, "Optical drive"});
    }
#elif defined(__APPLE__)
    namespace fs = std::filesystem;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator("/dev", ec)) {
        const auto name = entry.path().filename().string();
        if (name.rfind("disk", 0) == 0 && name.find('s') == std::string::npos)
            drives.push_back({entry.path().string(), "Disk device (confirm optical media in Disk Utility)"});
    }
#else
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path sys_block{ "/sys/block" };
    if (fs::exists(sys_block, ec)) {
        for (const auto& entry : fs::directory_iterator(sys_block, ec)) {
            const auto name = entry.path().filename().string();
            if (name.rfind("sr", 0) != 0) continue;
            std::string model = "Optical drive";
            std::ifstream model_file(entry.path() / "device" / "model");
            std::string line;
            if (std::getline(model_file, line) && !line.empty()) model = line;
            drives.push_back({"/dev/" + name, model});
        }
    }
#endif
    return drives;
}
} // namespace bdc
