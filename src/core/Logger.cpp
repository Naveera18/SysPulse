#include "Logger.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <ctime>
#include <algorithm>

namespace fs = std::filesystem;

static std::string alertTypeToString(AlertType t) {
    switch (t) {
        case AlertType::Cpu: return "CPU";
        case AlertType::Memory: return "MEMORY";
        case AlertType::Disk: return "DISK";
    }
    return "UNKNOWN";
}

static AlertType alertTypeFromString(const std::string& s) {
    if (s == "MEMORY") return AlertType::Memory;
    if (s == "DISK") return AlertType::Disk;
    return AlertType::Cpu;
}

Logger::Logger(const std::string& performanceLogPath, const std::string& alertLogPath)
    : performanceLogPath_(performanceLogPath), alertLogPath_(alertLogPath) {
    ensureHeader(performanceLogPath_, "timestamp,cpu_percent,memory_percent,memory_used_bytes,disk_percent,disk_used_bytes,active_processes\n");
    ensureHeader(alertLogPath_, "timestamp,type,value,threshold,message\n");
}

void Logger::ensureHeader(const std::string& path, const std::string& header) const {
    fs::path p(path);
    if (p.has_parent_path()) {
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
    }
    if (!fs::exists(p)) {
        std::ofstream out(path);
        out << header;
    }
}

void Logger::setPerformanceLogPath(const std::string& path) {
    std::lock_guard<std::mutex> lock(mutex_);
    performanceLogPath_ = path;
    ensureHeader(performanceLogPath_, "timestamp,cpu_percent,memory_percent,memory_used_bytes,disk_percent,disk_used_bytes,active_processes\n");
}

void Logger::setAlertLogPath(const std::string& path) {
    std::lock_guard<std::mutex> lock(mutex_);
    alertLogPath_ = path;
    ensureHeader(alertLogPath_, "timestamp,type,value,threshold,message\n");
}

void Logger::logSample(const PerformanceSample& s) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::ofstream out(performanceLogPath_, std::ios::app);
    if (!out) return;
    out << s.timestamp << ',' << s.cpuPercent << ',' << s.memoryPercent << ','
        << s.memoryUsedBytes << ',' << s.diskPercent << ',' << s.diskUsedBytes << ','
        << s.activeProcesses << '\n';
}

void Logger::logAlert(const AlertEvent& a) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::ofstream out(alertLogPath_, std::ios::app);
    if (!out) return;
    // Message may contain commas; wrap in quotes for basic CSV safety.
    out << a.timestamp << ',' << alertTypeToString(a.type) << ',' << a.value << ','
        << a.threshold << ',' << '"' << a.message << '"' << '\n';
}

static std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string cur;
    bool inQuotes = false;
    for (char c : line) {
        if (c == '"') { inQuotes = !inQuotes; continue; }
        if (c == ',' && !inQuotes) { fields.push_back(cur); cur.clear(); continue; }
        cur += c;
    }
    fields.push_back(cur);
    return fields;
}

std::vector<PerformanceSample> Logger::readPerformanceLog(const std::string& dateFilter) const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<PerformanceSample> rows;
    std::ifstream in(performanceLogPath_);
    if (!in) return rows;

    std::string line;
    std::getline(in, line); // skip header
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        auto f = splitCsvLine(line);
        if (f.size() < 7) continue;
        if (!dateFilter.empty() && f[0].rfind(dateFilter, 0) != 0) continue;

        PerformanceSample s;
        try {
            s.timestamp = f[0];
            s.cpuPercent = std::stod(f[1]);
            s.memoryPercent = std::stod(f[2]);
            s.memoryUsedBytes = std::stoull(f[3]);
            s.diskPercent = std::stod(f[4]);
            s.diskUsedBytes = std::stoull(f[5]);
            s.activeProcesses = std::stoi(f[6]);
        } catch (...) {
            continue;
        }
        rows.push_back(s);
    }
    return rows;
}

std::vector<AlertEvent> Logger::readAlertLog() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<AlertEvent> rows;
    std::ifstream in(alertLogPath_);
    if (!in) return rows;

    std::string line;
    std::getline(in, line); // skip header
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        auto f = splitCsvLine(line);
        if (f.size() < 5) continue;

        AlertEvent a;
        try {
            a.timestamp = f[0];
            a.type = alertTypeFromString(f[1]);
            a.value = std::stod(f[2]);
            a.threshold = std::stod(f[3]);
            a.message = f[4];
        } catch (...) {
            continue;
        }
        rows.push_back(a);
    }
    return rows;
}

void Logger::cleanupOlderThan(int days) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto cutoff = std::time(nullptr) - static_cast<time_t>(days) * 86400;

    auto rewriteFiltered = [&](const std::string& path, const std::string& header) {
        std::ifstream in(path);
        if (!in) return;
        std::vector<std::string> keep;
        std::string line;
        std::getline(in, line); // header
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            auto f = splitCsvLine(line);
            if (f.empty()) continue;
            std::tm tm{};
            std::istringstream ss(f[0]);
            ss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
            if (ss.fail()) { keep.push_back(line); continue; }
            time_t t = std::mktime(&tm);
            if (t >= cutoff) keep.push_back(line);
        }
        in.close();
        std::ofstream out(path, std::ios::trunc);
        out << header;
        for (auto& l : keep) out << l << '\n';
    };

    rewriteFiltered(performanceLogPath_, "timestamp,cpu_percent,memory_percent,memory_used_bytes,disk_percent,disk_used_bytes,active_processes\n");
    rewriteFiltered(alertLogPath_, "timestamp,type,value,threshold,message\n");
}
