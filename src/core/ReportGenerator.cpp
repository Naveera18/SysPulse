#include "ReportGenerator.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <numeric>
#include <algorithm>
#include <ctime>

namespace fs = std::filesystem;

struct Stats {
    double avg = 0, min = 0, max = 0;
};

static Stats computeStats(const std::vector<PerformanceSample>& s, double PerformanceSample::* field) {
    Stats st;
    if (s.empty()) return st;
    double sum = 0;
    st.min = s.front().*field;
    st.max = s.front().*field;
    for (const auto& sample : s) {
        double v = sample.*field;
        sum += v;
        st.min = std::min(st.min, v);
        st.max = std::max(st.max, v);
    }
    st.avg = sum / static_cast<double>(s.size());
    return st;
}

static std::string timestampSuffix() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y%m%d_%H%M%S");
    return oss.str();
}

ReportGenerator::ReportGenerator(const std::string& exportDir) : exportDir_(exportDir) {}

std::string ReportGenerator::writeFile(const std::string& baseName, ReportFormat fmt, const std::string& content) const {
    std::error_code ec;
    fs::create_directories(exportDir_, ec);

    std::string ext = (fmt == ReportFormat::Csv) ? ".csv" : ".txt";
    std::string fileName = baseName + "_" + timestampSuffix() + ext;
    fs::path fullPath = fs::path(exportDir_) / fileName;

    std::ofstream out(fullPath);
    if (!out) return "";
    out << content;
    return fullPath.string();
}

std::string ReportGenerator::buildDailyReport(const std::vector<PerformanceSample>& s) const {
    std::ostringstream oss;
    oss << "===== SysPulse Daily Performance Report =====\n";
    oss << "Samples analyzed: " << s.size() << "\n\n";
    auto cpu = computeStats(s, &PerformanceSample::cpuPercent);
    auto mem = computeStats(s, &PerformanceSample::memoryPercent);
    auto disk = computeStats(s, &PerformanceSample::diskPercent);

    oss << std::fixed << std::setprecision(2);
    oss << "CPU Usage    -> avg: " << cpu.avg << "%  min: " << cpu.min << "%  max: " << cpu.max << "%\n";
    oss << "Memory Usage -> avg: " << mem.avg << "%  min: " << mem.min << "%  max: " << mem.max << "%\n";
    oss << "Disk Usage   -> avg: " << disk.avg << "%  min: " << disk.min << "%  max: " << disk.max << "%\n\n";

    if (!s.empty()) {
        oss << "Period: " << s.front().timestamp << " to " << s.back().timestamp << "\n";
        oss << "Active processes (last sample): " << s.back().activeProcesses << "\n";
    }
    return oss.str();
}

std::string ReportGenerator::buildSystemHealthReport(const std::vector<PerformanceSample>& s) const {
    std::ostringstream oss;
    oss << "===== SysPulse System Health Report =====\n\n";
    auto cpu = computeStats(s, &PerformanceSample::cpuPercent);
    auto mem = computeStats(s, &PerformanceSample::memoryPercent);
    auto disk = computeStats(s, &PerformanceSample::diskPercent);

    auto healthLabel = [](double avg) {
        if (avg < 50) return "Healthy";
        if (avg < 75) return "Moderate Load";
        if (avg < 90) return "High Load";
        return "Critical";
    };

    oss << std::fixed << std::setprecision(2);
    oss << "CPU Health:    " << healthLabel(cpu.avg) << " (avg " << cpu.avg << "%)\n";
    oss << "Memory Health: " << healthLabel(mem.avg) << " (avg " << mem.avg << "%)\n";
    oss << "Disk Health:   " << healthLabel(disk.avg) << " (avg " << disk.avg << "%)\n\n";
    oss << "Overall Status: "
        << ((cpu.avg < 75 && mem.avg < 75 && disk.avg < 90) ? "System Stable" : "Attention Recommended")
        << "\n";
    return oss.str();
}

std::string ReportGenerator::buildCpuSummary(const std::vector<PerformanceSample>& s) const {
    std::ostringstream oss;
    oss << "timestamp,cpu_percent\n";
    for (const auto& sample : s) {
        oss << sample.timestamp << ',' << sample.cpuPercent << '\n';
    }
    return oss.str();
}

std::string ReportGenerator::buildMemorySummary(const std::vector<PerformanceSample>& s) const {
    std::ostringstream oss;
    oss << "timestamp,memory_percent,memory_used_bytes\n";
    for (const auto& sample : s) {
        oss << sample.timestamp << ',' << sample.memoryPercent << ',' << sample.memoryUsedBytes << '\n';
    }
    return oss.str();
}

std::string ReportGenerator::buildResourceConsumption(const std::vector<PerformanceSample>& s) const {
    std::ostringstream oss;
    oss << "timestamp,cpu_percent,memory_percent,disk_percent,active_processes\n";
    for (const auto& sample : s) {
        oss << sample.timestamp << ',' << sample.cpuPercent << ',' << sample.memoryPercent << ','
            << sample.diskPercent << ',' << sample.activeProcesses << '\n';
    }
    return oss.str();
}

std::string ReportGenerator::generate(ReportKind kind,
                                       const std::vector<PerformanceSample>& samples,
                                       ReportFormat format) const {
    std::string baseName;
    std::string content;

    switch (kind) {
        case ReportKind::Daily:
            baseName = "daily_report";
            content = buildDailyReport(samples);
            break;
        case ReportKind::SystemHealth:
            baseName = "system_health_report";
            content = buildSystemHealthReport(samples);
            break;
        case ReportKind::CpuSummary:
            baseName = "cpu_summary";
            content = buildCpuSummary(samples);
            break;
        case ReportKind::MemorySummary:
            baseName = "memory_summary";
            content = buildMemorySummary(samples);
            break;
        case ReportKind::ResourceConsumption:
            baseName = "resource_consumption";
            content = buildResourceConsumption(samples);
            break;
    }

    return writeFile(baseName, format, content);
}
