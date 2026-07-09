#include "MemoryMonitor.h"

#if defined(_WIN32)
    #include <windows.h>
#else
    #include <sys/sysinfo.h>
    #include <fstream>
    #include <sstream>
    #include <unordered_map>
#endif

#if defined(_WIN32)

MemorySnapshot MemoryMonitor::sample() {
    MemorySnapshot snap;
    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    if (GlobalMemoryStatusEx(&mem)) {
        snap.totalBytes = mem.ullTotalPhys;
        snap.availableBytes = mem.ullAvailPhys;
        snap.usedBytes = snap.totalBytes - snap.availableBytes;
        snap.usedPercent = static_cast<double>(mem.dwMemoryLoad);

        // Page file totals approximate total/committed swap.
        snap.swapTotalBytes = mem.ullTotalPageFile > mem.ullTotalPhys
                                   ? mem.ullTotalPageFile - mem.ullTotalPhys
                                   : 0;
        uint64_t availPage = mem.ullAvailPageFile;
        snap.swapUsedBytes = snap.swapTotalBytes > availPage ? snap.swapTotalBytes - availPage : 0;
        snap.swapSupported = true;
    }
    return snap;
}

#else

MemorySnapshot MemoryMonitor::sample() {
    MemorySnapshot snap;

    // sysinfo() gives quick totals; /proc/meminfo gives a more accurate
    // "available" figure (accounts for reclaimable cache) matching what
    // tools like `free -m` report.
    std::ifstream file("/proc/meminfo");
    std::unordered_map<std::string, uint64_t> values;
    std::string key;
    uint64_t kb;
    std::string unit;
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        iss >> key >> kb >> unit;
        if (!key.empty() && key.back() == ':') key.pop_back();
        values[key] = kb * 1024ULL;
    }

    snap.totalBytes = values.count("MemTotal") ? values["MemTotal"] : 0;
    uint64_t available = values.count("MemAvailable") ? values["MemAvailable"] : 0;
    snap.availableBytes = available;
    snap.usedBytes = snap.totalBytes > available ? snap.totalBytes - available : 0;
    snap.usedPercent = snap.totalBytes > 0
        ? (static_cast<double>(snap.usedBytes) / static_cast<double>(snap.totalBytes)) * 100.0
        : 0.0;

    uint64_t swapTotal = values.count("SwapTotal") ? values["SwapTotal"] : 0;
    uint64_t swapFree = values.count("SwapFree") ? values["SwapFree"] : 0;
    snap.swapTotalBytes = swapTotal;
    snap.swapUsedBytes = swapTotal > swapFree ? swapTotal - swapFree : 0;
    snap.swapSupported = swapTotal > 0;

    return snap;
}

#endif
