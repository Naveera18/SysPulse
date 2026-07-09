#pragma once
#include <string>
#include <cstdint>

struct DiskSnapshot {
    uint64_t totalBytes = 0;
    uint64_t usedBytes = 0;
    uint64_t freeBytes = 0;
    double usedPercent = 0.0;
};

class DiskMonitor {
public:
    // path: drive root on Windows (e.g. "C:\\"), mount point on Linux (e.g. "/")
    static DiskSnapshot sample(const std::string& path);
};
