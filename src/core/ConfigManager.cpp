#include "ConfigManager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFileInfo>
#include <QDir>

ConfigManager::ConfigManager(const std::string& path) : path_(path) {}

bool ConfigManager::load() {
    QFile file(QString::fromStdString(path_));
    if (!file.open(QIODevice::ReadOnly)) {
        return false; // caller falls back to defaults already in config_
    }
    QByteArray data = file.readAll();
    file.close();

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return false;
    }

    QJsonObject root = doc.object();
    config_.monitoringIntervalMs = root.value("monitoring_interval_ms").toInt(config_.monitoringIntervalMs);
    config_.cpuHistoryLength = root.value("cpu_history_length").toInt(config_.cpuHistoryLength);
    config_.logCleanupDays = root.value("log_cleanup_days").toInt(config_.logCleanupDays);
    config_.logFilePath = root.value("log_file_path").toString(QString::fromStdString(config_.logFilePath)).toStdString();
    config_.alertLogPath = root.value("alert_log_path").toString(QString::fromStdString(config_.alertLogPath)).toStdString();
    config_.reportExportDir = root.value("report_export_dir").toString(QString::fromStdString(config_.reportExportDir)).toStdString();

    QJsonObject thresholds = root.value("thresholds").toObject();
    config_.cpuThreshold = thresholds.value("cpu_percent").toDouble(config_.cpuThreshold);
    config_.memoryThreshold = thresholds.value("memory_percent").toDouble(config_.memoryThreshold);
    config_.diskThreshold = thresholds.value("disk_percent").toDouble(config_.diskThreshold);

    return true;
}

bool ConfigManager::save() const {
    QJsonObject thresholds;
    thresholds["cpu_percent"] = config_.cpuThreshold;
    thresholds["memory_percent"] = config_.memoryThreshold;
    thresholds["disk_percent"] = config_.diskThreshold;

    QJsonObject root;
    root["monitoring_interval_ms"] = config_.monitoringIntervalMs;
    root["thresholds"] = thresholds;
    root["log_file_path"] = QString::fromStdString(config_.logFilePath);
    root["alert_log_path"] = QString::fromStdString(config_.alertLogPath);
    root["report_export_dir"] = QString::fromStdString(config_.reportExportDir);
    root["cpu_history_length"] = config_.cpuHistoryLength;
    root["log_cleanup_days"] = config_.logCleanupDays;

    QFileInfo fi(QString::fromStdString(path_));
    QDir().mkpath(fi.absolutePath());

    QFile file(QString::fromStdString(path_));
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    QJsonDocument doc(root);
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    return true;
}
