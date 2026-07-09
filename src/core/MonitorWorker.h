#pragma once
#include <QObject>
#include <QThread>
#include <QTimer>
#include <vector>
#include <deque>
#include "ProcessInfo.h"
#include "CpuMonitor.h"
#include "ProcessManager.h"
#include "Logger.h"
#include "AlertManager.h"

// Runs on a dedicated QThread so that polling /proc, WinAPI counters, and
// the process list never blocks the GUI event loop, per the task's
// multithreading requirement.
class MonitorWorker : public QObject {
    Q_OBJECT
public:
    explicit MonitorWorker(Logger* logger, AlertManager* alertManager, QObject* parent = nullptr);

    void setIntervalMs(int ms);
    void setDiskPath(const std::string& path) { diskPath_ = path; }
    void setCpuHistoryLength(size_t len) { cpuMonitor_.setHistoryLength(len); }

public slots:
    void start();
    void stop();
    void requestProcessRefresh(); // GUI can force an immediate re-scan

signals:
    void sampleReady(PerformanceSample sample, std::deque<double> cpuHistory);
    void processListReady(std::vector<ProcessInfo> processes);
    void alertsTriggered(std::vector<AlertEvent> alerts);

private slots:
    void tick();

private:
    QTimer* timer_ = nullptr;
    CpuMonitor cpuMonitor_;
    ProcessManager processManager_;
    Logger* logger_;
    AlertManager* alertManager_;
    std::string diskPath_;
    int intervalMs_ = 1500;

    std::string currentTimestamp() const;
};
