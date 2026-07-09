#include "CpuMonitor.h"
#include <fstream>
#include <sstream>
#include <algorithm>

#if defined(_WIN32)
    #include <windows.h>
#endif

CpuMonitor::CpuMonitor(size_t historyLength) : maxHistory_(historyLength) {}

void CpuMonitor::pushHistory(double value) {
    history_.push_back(value);
    while (history_.size() > maxHistory_) {
        history_.pop_front();
    }
}

#if defined(_WIN32)

static uint64_t fileTimeToU64(const FILETIME& ft) {
    ULARGE_INTEGER uli;
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;
    return uli.QuadPart;
}

double CpuMonitor::sample() {
    FILETIME idleTime, kernelTime, userTime;
    if (!GetSystemTimes(&idleTime, &kernelTime, &userTime)) {
        return history_.empty() ? 0.0 : history_.back();
    }

    uint64_t idle = fileTimeToU64(idleTime);
    uint64_t total = fileTimeToU64(kernelTime) + fileTimeToU64(userTime);

    double usage = 0.0;
    if (hasPrev_) {
        uint64_t idleDelta = idle - prevIdle_;
        uint64_t totalDelta = total - prevTotal_;
        if (totalDelta > 0) {
            usage = (1.0 - (static_cast<double>(idleDelta) / static_cast<double>(totalDelta))) * 100.0;
        }
    }
    prevIdle_ = idle;
    prevTotal_ = total;
    hasPrev_ = true;

    usage = std::clamp(usage, 0.0, 100.0);
    pushHistory(usage);
    return usage;
}

#else // Linux fallback used for cross-platform builds / dev testing

double CpuMonitor::sample() {
    std::ifstream file("/proc/stat");
    std::string line;
    std::getline(file, line); // first line: aggregate "cpu  ..." across all cores

    std::istringstream iss(line);
    std::string cpuLabel;
    uint64_t user, nice, system, idle, iowait, irq, softirq, steal;
    iss >> cpuLabel >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal;

    uint64_t idleAll = idle + iowait;
    uint64_t total = user + nice + system + idle + iowait + irq + softirq + steal;

    double usage = 0.0;
    if (hasPrev_) {
        uint64_t idleDelta = idleAll - prevIdle_;
        uint64_t totalDelta = total - prevTotal_;
        if (totalDelta > 0) {
            usage = (1.0 - (static_cast<double>(idleDelta) / static_cast<double>(totalDelta))) * 100.0;
        }
    }
    prevIdle_ = idleAll;
    prevTotal_ = total;
    hasPrev_ = true;

    usage = std::clamp(usage, 0.0, 100.0);
    pushHistory(usage);
    return usage;
}

#endif
