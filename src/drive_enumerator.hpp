#pragma once
#include <string>
#include <vector>

namespace bdc {
struct OpticalDrive { std::string path; std::string description; };
std::vector<OpticalDrive> enumerate_optical_drives();
}
