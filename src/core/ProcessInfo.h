#pragma once
#include <string>
#include <cstdint>
#include <vector>
#include <deque>
#include <QMetaType>

// A snapshot of a single running process at one point in time.
struct ProcessInfo {
    uint32_t pid = 0;
    uint32_t parentPid = 0;
    std::string name;
    double cpuPercent = 0.0;      // percentage across all cores, 0-100*coreCount
    uint64_t memoryBytes = 0;     // working set / RSS
    std::string user;
};

// A single point-in-time snapshot of overall system load, used both for
// live GUI updates and for writing rows into the performance log.
struct PerformanceSample {
    std::string timestamp;        // "yyyy-MM-dd HH:mm:ss"
    double cpuPercent = 0.0;
    double memoryPercent = 0.0;
    uint64_t memoryUsedBytes = 0;
    double diskPercent = 0.0;
    uint64_t diskUsedBytes = 0;
    int activeProcesses = 0;
};

enum class AlertType {
    Cpu,
    Memory,
    Disk
};

struct AlertEvent {
    std::string timestamp;
    AlertType type;
    double value = 0.0;
    double threshold = 0.0;
    std::string message;
};

// Registered so these plain structs can travel across Qt's queued
// (cross-thread) signal/slot connections between MonitorWorker and the GUI.
Q_DECLARE_METATYPE(ProcessInfo)
Q_DECLARE_METATYPE(PerformanceSample)
Q_DECLARE_METATYPE(AlertEvent)
Q_DECLARE_METATYPE(std::vector<ProcessInfo>)
Q_DECLARE_METATYPE(std::vector<AlertEvent>)
Q_DECLARE_METATYPE(std::deque<double>)
