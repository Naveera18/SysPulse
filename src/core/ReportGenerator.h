#pragma once
#include "ProcessInfo.h"
#include <string>
#include <vector>

enum class ReportFormat { Csv, Txt };
enum class ReportKind { Daily, SystemHealth, CpuSummary, MemorySummary, ResourceConsumption };

// Builds human-readable / machine-readable reports from a set of logged
// performance samples and writes them into the configured export directory.
class ReportGenerator {
public:
    explicit ReportGenerator(const std::string& exportDir);

    // Returns the full path of the written report, or empty string on failure.
    std::string generate(ReportKind kind,
                          const std::vector<PerformanceSample>& samples,
                          ReportFormat format) const;

    void setExportDir(const std::string& dir) { exportDir_ = dir; }
    std::string exportDir() const { return exportDir_; }

private:
    std::string exportDir_;

    std::string buildDailyReport(const std::vector<PerformanceSample>& s) const;
    std::string buildSystemHealthReport(const std::vector<PerformanceSample>& s) const;
    std::string buildCpuSummary(const std::vector<PerformanceSample>& s) const;
    std::string buildMemorySummary(const std::vector<PerformanceSample>& s) const;
    std::string buildResourceConsumption(const std::vector<PerformanceSample>& s) const;

    std::string writeFile(const std::string& baseName, ReportFormat fmt, const std::string& content) const;
};
