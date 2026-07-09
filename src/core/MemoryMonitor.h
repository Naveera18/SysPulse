#pragma once
#include <cstdint>

struct MemorySnapshot {
    uint64_t totalBytes = 0;
    uint64_t usedBytes = 0;
    uint64_t availableBytes = 0;
    double usedPercent = 0.0;

    uint64_t swapTotalBytes = 0;
    uint64_t swapUsedBytes = 0;
    bool swapSupported = false;
};

class MemoryMonitor {
public:
    static MemorySnapshot sample();
};
