#pragma once
#include "ProcessInfo.h"
#include <vector>
#include <unordered_map>
#include <string>
#include <cstdint>

enum class ProcessSortKey {
    Cpu,
    Memory,
    Name,
    Pid
};

// Enumerates running processes and estimates per-process CPU usage by
// diffing process CPU-time counters between successive calls to refresh().
class ProcessManager {
public:
    // Re-scans the process list. Must be called once per monitoring tick
    // before list()/find() reflect current data.
    void refresh();

    std::vector<ProcessInfo> list(ProcessSortKey sortKey = ProcessSortKey::Cpu,
                                   bool descending = true) const;

    std::vector<ProcessInfo> search(const std::string& query) const;

    int count() const { return static_cast<int>(processes_.size()); }

    // Returns true on success. Optional feature per task spec.
    bool terminate(uint32_t pid, std::string& errorOut);

private:
    std::vector<ProcessInfo> processes_;

    struct PrevCpuTime {
        uint64_t kernelUser = 0; // combined kernel+user ticks/time
        uint64_t sampledAtMs = 0;
    };
    std::unordered_map<uint32_t, PrevCpuTime> prevTimes_;
    uint64_t lastRefreshMs_ = 0;
};
