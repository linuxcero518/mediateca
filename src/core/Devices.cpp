#include "core/Devices.hpp"

#include <system_error>
#include <string>

#if defined(_WIN32)
#include <windows.h>
#else
#include <giomm.h>
#include <sys/statvfs.h>
#endif

namespace mediateca::core {

#if defined(_WIN32)

std::uintmax_t freeSpaceAt(const std::filesystem::path& mountPoint)
{
    ULARGE_INTEGER freeBytesAvailable{};
    if (!GetDiskFreeSpaceExW(mountPoint.wstring().c_str(),
                             &freeBytesAvailable, nullptr, nullptr)) {
        return 0;
    }
    return static_cast<std::uintmax_t>(freeBytesAvailable.QuadPart);
}

std::uintmax_t totalSpaceAt(const std::filesystem::path& mountPoint)
{
    ULARGE_INTEGER totalBytes{};
    if (!GetDiskFreeSpaceExW(mountPoint.wstring().c_str(),
                             nullptr, &totalBytes, nullptr)) {
        return 0;
    }
    return static_cast<std::uintmax_t>(totalBytes.QuadPart);
}

std::vector<Device> listRemovableDevices()
{
    std::vector<Device> devices;

    const DWORD mask = GetLogicalDrives();
    for (int i = 0; i < 26; ++i) {
        if ((mask & (1u << i)) == 0) {
            continue;
        }

        const wchar_t letter = static_cast<wchar_t>(L'A' + i);
        const std::wstring root = {letter, L':', L'\\', L'\0'};

        const UINT type = GetDriveTypeW(root.c_str());
        if (type != DRIVE_REMOVABLE) {
            continue;
        }

        Device dev;
        dev.mountPoint = std::filesystem::path(root);
        dev.name = std::string(1, static_cast<char>(letter)) + ":";
        dev.freeBytes = freeSpaceAt(dev.mountPoint);
        dev.totalBytes = totalSpaceAt(dev.mountPoint);
        devices.push_back(std::move(dev));
    }

    return devices;
}

#else // Linux / Unix

namespace {

std::uintmax_t statvfsField(const std::filesystem::path& mountPoint, bool freeSpace)
{
    struct statvfs st{};
    if (statvfs(mountPoint.c_str(), &st) != 0) {
        return 0;
    }
    if (freeSpace) {
        return static_cast<std::uintmax_t>(st.f_bavail) * st.f_frsize;
    }
    return static_cast<std::uintmax_t>(st.f_blocks) * st.f_frsize;
}

// Returns true if the mount point looks like a removable device mount
// (udisks2 mounts them under /media, /run/media or /mnt).
bool isRemovableMountPoint(const std::string& path)
{
    if (path.find("/media/") != std::string::npos) {
        return true;
    }
    if (path.find("/run/media/") != std::string::npos) {
        return true;
    }
    if (path.find("/mnt/") != std::string::npos) {
        return true;
    }
    return false;
}

} // namespace

std::uintmax_t freeSpaceAt(const std::filesystem::path& mountPoint)
{
    return statvfsField(mountPoint, true);
}

std::uintmax_t totalSpaceAt(const std::filesystem::path& mountPoint)
{
    return statvfsField(mountPoint, false);
}

std::vector<Device> listRemovableDevices()
{
    std::vector<Device> devices;

    Glib::init();

    auto monitor = Gio::VolumeMonitor::get();
    const auto mounts = monitor->get_mounts();

    for (const auto& mount : mounts) {
        if (!mount) {
            continue;
        }

        const auto root = mount->get_root();
        if (!root) {
            continue;
        }

        const auto mountPoint = root->get_path();
        if (mountPoint.empty()) {
            continue;
        }

        if (!isRemovableMountPoint(mountPoint)) {
            continue;
        }

        Device dev;
        dev.name = mount->get_name();
        dev.mountPoint = std::filesystem::path(mountPoint);
        dev.freeBytes = freeSpaceAt(dev.mountPoint);
        dev.totalBytes = totalSpaceAt(dev.mountPoint);
        devices.push_back(std::move(dev));
    }

    return devices;
}

#endif

} // namespace mediateca::core