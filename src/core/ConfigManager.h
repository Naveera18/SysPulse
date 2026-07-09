#pragma once
#include <string>

struct AppConfig {
    int monitoringIntervalMs = 1500;
    double cpuThreshold = 85.0;
    double memoryThreshold = 85.0;
    double diskThreshold = 90.0;
    std::string logFilePath = "logs/performance_log.csv";
    std::string alertLogPath = "logs/alerts_log.csv";
    std::string reportExportDir = "reports";
    int cpuHistoryLength = 60;
    int logCleanupDays = 14;
};

// Loads/saves configuration from a JSON file using Qt's JSON classes.
class ConfigManager {
public:
    explicit ConfigManager(const std::string& path);

    bool load();
    bool save() const;

    AppConfig& config() { return config_; }
    const AppConfig& config() const { return config_; }

private:
    std::string path_;
    AppConfig config_;
};
