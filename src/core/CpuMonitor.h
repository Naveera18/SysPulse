#pragma once
#include <deque>
#include <cstdint>

// Tracks overall CPU usage percentage by comparing successive snapshots of
// CPU time counters. Call sample() once per monitoring tick.
class CpuMonitor {
public:
    explicit CpuMonitor(size_t historyLength = 60);

    // Returns overall CPU usage percentage (0-100) since the previous call.
    double sample();

    const std::deque<double>& history() const { return history_; }
    void setHistoryLength(size_t len) { maxHistory_ = len; }

private:
    size_t maxHistory_;
    std::deque<double> history_;

    // Previous raw counter values, platform-specific meaning.
    uint64_t prevIdle_ = 0;
    uint64_t prevTotal_ = 0;
    bool hasPrev_ = false;

    void pushHistory(double value);
};
