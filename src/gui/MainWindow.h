#pragma once
#include <QMainWindow>
#include <QThread>
#include <memory>
#include "ConfigManager.h"
#include "Logger.h"
#include "AlertManager.h"
#include "ReportGenerator.h"
#include "MonitorWorker.h"
#include "ProcessManager.h"

class DashboardWidget;
class ProcessTableWidget;
class LogsReportsWidget;
class SettingsWidget;
class QSystemTrayIcon;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onSampleReady(PerformanceSample sample, std::deque<double> cpuHistory);
    void onProcessListReady(std::vector<ProcessInfo> processes);
    void onAlertsTriggered(std::vector<AlertEvent> alerts);
    void onTerminateRequested(uint32_t pid);
    void onConfigApplied(const AppConfig& config);
    void onUptimeTick();

private:
    std::unique_ptr<ConfigManager> configManager_;
    std::unique_ptr<Logger> logger_;
    std::unique_ptr<AlertManager> alertManager_;
    std::unique_ptr<ReportGenerator> reportGenerator_;
    ProcessManager terminationHelper_; // separate instance used only for terminate() calls from the GUI thread

    QThread workerThread_;
    MonitorWorker* worker_ = nullptr;

    DashboardWidget* dashboard_ = nullptr;
    ProcessTableWidget* processTab_ = nullptr;
    LogsReportsWidget* logsTab_ = nullptr;
    SettingsWidget* settingsTab_ = nullptr;
    QSystemTrayIcon* trayIcon_ = nullptr;

    void setupUi();
    void loadConfiguration();
    void startMonitoring();
};
