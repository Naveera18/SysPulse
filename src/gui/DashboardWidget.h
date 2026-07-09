#pragma once
#include <QWidget>
#include <deque>
#include "ProcessInfo.h"

class QLabel;
class QProgressBar;
class UsageGraphWidget;

// "System Information" + "CPU/Memory/Disk Monitoring" tab from the spec.
class DashboardWidget : public QWidget {
    Q_OBJECT
public:
    explicit DashboardWidget(QWidget* parent = nullptr);

    void setStaticSystemInfo(const QString& os, const QString& cpu, int cores,
                              const QString& totalRam, const QString& totalDisk,
                              const QString& hostName);

public slots:
    void updateSample(const PerformanceSample& sample, const std::deque<double>& cpuHistory);
    void updateUptime(const QString& uptime);

private:
    QLabel* osLabel_;
    QLabel* cpuModelLabel_;
    QLabel* coresLabel_;
    QLabel* ramLabel_;
    QLabel* diskLabel_;
    QLabel* hostLabel_;
    QLabel* uptimeLabel_;

    QProgressBar* cpuBar_;
    QProgressBar* memBar_;
    QProgressBar* diskBar_;

    QLabel* memDetailLabel_;
    QLabel* diskDetailLabel_;
    QLabel* processCountLabel_;

    UsageGraphWidget* cpuGraph_;

    QString formatBytes(uint64_t bytes) const;
};
