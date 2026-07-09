#include "DashboardWidget.h"
#include "UsageGraphWidget.h"
#include <QLabel>
#include <QProgressBar>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QFont>
#include <cmath>

static QProgressBar* makeBar() {
    auto* bar = new QProgressBar();
    bar->setRange(0, 100);
    bar->setTextVisible(true);
    bar->setFormat("%p%");
    bar->setMinimumHeight(22);
    return bar;
}

DashboardWidget::DashboardWidget(QWidget* parent) : QWidget(parent) {
    auto* mainLayout = new QVBoxLayout(this);

    // --- System information group ---
    auto* infoGroup = new QGroupBox("System Information");
    auto* infoGrid = new QGridLayout(infoGroup);

    osLabel_ = new QLabel("-");
    cpuModelLabel_ = new QLabel("-");
    coresLabel_ = new QLabel("-");
    ramLabel_ = new QLabel("-");
    diskLabel_ = new QLabel("-");
    hostLabel_ = new QLabel("-");
    uptimeLabel_ = new QLabel("-");

    int row = 0;
    infoGrid->addWidget(new QLabel("Operating System:"), row, 0);   infoGrid->addWidget(osLabel_, row++, 1);
    infoGrid->addWidget(new QLabel("CPU:"), row, 0);                infoGrid->addWidget(cpuModelLabel_, row++, 1);
    infoGrid->addWidget(new QLabel("Logical Cores:"), row, 0);      infoGrid->addWidget(coresLabel_, row++, 1);
    infoGrid->addWidget(new QLabel("Total RAM:"), row, 0);          infoGrid->addWidget(ramLabel_, row++, 1);
    infoGrid->addWidget(new QLabel("Total Disk:"), row, 0);         infoGrid->addWidget(diskLabel_, row++, 1);
    infoGrid->addWidget(new QLabel("Host Name:"), row, 0);          infoGrid->addWidget(hostLabel_, row++, 1);
    infoGrid->addWidget(new QLabel("Uptime:"), row, 0);             infoGrid->addWidget(uptimeLabel_, row++, 1);

    // --- Live resource usage group ---
    auto* usageGroup = new QGroupBox("Live Resource Usage");
    auto* usageLayout = new QGridLayout(usageGroup);

    cpuBar_ = makeBar();
    memBar_ = makeBar();
    diskBar_ = makeBar();
    memDetailLabel_ = new QLabel("-");
    diskDetailLabel_ = new QLabel("-");
    processCountLabel_ = new QLabel("-");

    usageLayout->addWidget(new QLabel("CPU Usage:"), 0, 0);
    usageLayout->addWidget(cpuBar_, 0, 1);
    usageLayout->addWidget(new QLabel("Memory Usage:"), 1, 0);
    usageLayout->addWidget(memBar_, 1, 1);
    usageLayout->addWidget(memDetailLabel_, 1, 2);
    usageLayout->addWidget(new QLabel("Disk Usage:"), 2, 0);
    usageLayout->addWidget(diskBar_, 2, 1);
    usageLayout->addWidget(diskDetailLabel_, 2, 2);
    usageLayout->addWidget(new QLabel("Active Processes:"), 3, 0);
    usageLayout->addWidget(processCountLabel_, 3, 1);

    // --- CPU history graph ---
    auto* graphGroup = new QGroupBox("CPU Usage History");
    auto* graphLayout = new QVBoxLayout(graphGroup);
    cpuGraph_ = new UsageGraphWidget();
    cpuGraph_->setLabel("CPU %");
    cpuGraph_->setLineColor(QColor("#3498db"));
    graphLayout->addWidget(cpuGraph_);

    mainLayout->addWidget(infoGroup);
    mainLayout->addWidget(usageGroup);
    mainLayout->addWidget(graphGroup, 1);
}

QString DashboardWidget::formatBytes(uint64_t bytes) const {
    static const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double val = static_cast<double>(bytes);
    int unit = 0;
    while (val >= 1024.0 && unit < 4) {
        val /= 1024.0;
        unit++;
    }
    return QString::number(val, 'f', 2) + " " + units[unit];
}

void DashboardWidget::setStaticSystemInfo(const QString& os, const QString& cpu, int cores,
                                           const QString& totalRam, const QString& totalDisk,
                                           const QString& hostName) {
    osLabel_->setText(os);
    cpuModelLabel_->setText(cpu);
    coresLabel_->setText(QString::number(cores));
    ramLabel_->setText(totalRam);
    diskLabel_->setText(totalDisk);
    hostLabel_->setText(hostName);
}

void DashboardWidget::updateUptime(const QString& uptime) {
    uptimeLabel_->setText(uptime);
}

void DashboardWidget::updateSample(const PerformanceSample& sample, const std::deque<double>& cpuHistory) {
    cpuBar_->setValue(static_cast<int>(std::lround(sample.cpuPercent)));
    memBar_->setValue(static_cast<int>(std::lround(sample.memoryPercent)));
    diskBar_->setValue(static_cast<int>(std::lround(sample.diskPercent)));

    memDetailLabel_->setText(formatBytes(sample.memoryUsedBytes) + " used");
    diskDetailLabel_->setText(formatBytes(sample.diskUsedBytes) + " used");
    processCountLabel_->setText(QString::number(sample.activeProcesses));

    cpuGraph_->setData(cpuHistory);

    // Color-code bars: green -> orange -> red as usage climbs.
    auto colorFor = [](double pct) {
        if (pct < 60) return QString("#2ecc71");
        if (pct < 85) return QString("#f39c12");
        return QString("#e74c3c");
    };
    cpuBar_->setStyleSheet(QString("QProgressBar::chunk { background-color: %1; }").arg(colorFor(sample.cpuPercent)));
    memBar_->setStyleSheet(QString("QProgressBar::chunk { background-color: %1; }").arg(colorFor(sample.memoryPercent)));
    diskBar_->setStyleSheet(QString("QProgressBar::chunk { background-color: %1; }").arg(colorFor(sample.diskPercent)));
}
