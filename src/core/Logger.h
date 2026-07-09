#pragma once
#include "ProcessInfo.h"
#include <string>
#include <mutex>
#include <vector>

// Thread-safe append-only CSV logger for performance samples and alerts.
// Also supports reading back rows for the Logs/Reports tab.
class Logger {
public:
    explicit Logger(const std::string& performanceLogPath, const std::string& alertLogPath);

    void logSample(const PerformanceSample& sample);
    void logAlert(const AlertEvent& alert);

    // Reads all performance rows, optionally filtered to a date "yyyy-MM-dd".
    std::vector<PerformanceSample> readPerformanceLog(const std::string& dateFilter = "") const;
    std::vector<AlertEvent> readAlertLog() const;

    // Deletes log entries older than `days` days (bonus: automatic log cleanup).
    void cleanupOlderThan(int days);

    void setPerformanceLogPath(const std::string& path);
    void setAlertLogPath(const std::string& path);
    std::string performanceLogPath() const { return performanceLogPath_; }
    std::string alertLogPath() const { return alertLogPath_; }

private:
    std::string performanceLogPath_;
    std::string alertLogPath_;
    mutable std::mutex mutex_;

    void ensureHeader(const std::string& path, const std::string& header) const;
};
