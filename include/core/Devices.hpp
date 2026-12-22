#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace mediateca::core {

// A removable device (USB stick, external drive, etc.).
struct Device {
    std::string name;                  // human-readable name
    std::filesystem::path mountPoint;  // mount point / drive root
    std::uintmax_t freeBytes = 0;      // free space in bytes
    std::uintmax_t totalBytes = 0;     // total capacity in bytes
};

// Lists removable devices currently mounted and their free space.
// On Linux uses Gio::VolumeMonitor; on Windows enumerates drive letters.
std::vector<Device> listRemovableDevices();

// Returns the free space in bytes at the given mount point, or 0 on error.
std::uintmax_t freeSpaceAt(const std::filesystem::path& mountPoint);

// Returns the total capacity in bytes at the given mount point, or 0 on error.
std::uintmax_t totalSpaceAt(const std::filesystem::path& mountPoint);

} // namespace mediateca::core
