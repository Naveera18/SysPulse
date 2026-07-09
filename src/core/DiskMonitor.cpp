#include "DiskMonitor.h"

#if defined(_WIN32)
    #include <windows.h>
#else
    #include <sys/statvfs.h>
#endif

DiskSnapshot DiskMonitor::sample(const std::string& path) {
    DiskSnapshot snap;
#if defined(_WIN32)
    ULARGE_INTEGER freeAvail{}, totalBytes{}, totalFree{};
    if (GetDiskFreeSpaceExA(path.c_str(), &freeAvail, &totalBytes, &totalFree)) {
        snap.totalBytes = totalBytes.QuadPart;
        snap.freeBytes = totalFree.QuadPart;
        snap.usedBytes = snap.totalBytes - snap.freeBytes;
        snap.usedPercent = snap.totalBytes > 0
            ? (static_cast<double>(snap.usedBytes) / static_cast<double>(snap.totalBytes)) * 100.0
            : 0.0;
    }
#else
    struct statvfs vfs{};
    if (statvfs(path.c_str(), &vfs) == 0) {
        snap.totalBytes = static_cast<uint64_t>(vfs.f_blocks) * vfs.f_frsize;
        snap.freeBytes = static_cast<uint64_t>(vfs.f_bfree) * vfs.f_frsize;
        snap.usedBytes = snap.totalBytes > snap.freeBytes ? snap.totalBytes - snap.freeBytes : 0;
        snap.usedPercent = snap.totalBytes > 0
            ? (static_cast<double>(snap.usedBytes) / static_cast<double>(snap.totalBytes)) * 100.0
            : 0.0;
    }
#endif
    return snap;
}
