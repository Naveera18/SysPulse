#pragma once
#include <string>
#include <cstdint>

// Collects one-time / rarely-changing system facts. All getters are cheap
// to call but do a fresh OS query each time (values like uptime change).
class SystemInfo {
public:
    static std::string osName();
    static std::string cpuModel();
    static int logicalCoreCount();
    static uint64_t totalRamBytes();
    static uint64_t totalDiskBytes(const std::string& rootPath = defaultRoot());
    static std::string hostName();
    static std::string uptimeString();      // e.g. "2d 4h 17m"
    static uint64_t uptimeSeconds();

private:
    static std::string defaultRoot();
};
