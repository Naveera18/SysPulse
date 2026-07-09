#include "MonitorWorker.h"
#include "MemoryMonitor.h"
#include "DiskMonitor.h"
#include <QDateTime>

MonitorWorker::MonitorWorker(Logger* logger, AlertManager* alertManager, QObject* parent)
    : QObject(parent), logger_(logger), alertManager_(alertManager) {
#if defined(_WIN32)
    diskPath_ = "C:\\";
#else
    diskPath_ = "/";
#endif
}

void MonitorWorker::setIntervalMs(int ms) {
    intervalMs_ = ms;
    if (timer_) timer_->setInterval(ms);
}

std::string MonitorWorker::currentTimestamp() const {
    return QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss").toStdString();
}

void MonitorWorker::start() {
    if (!timer_) {
        timer_ = new QTimer(this);
        connect(timer_, &QTimer::timeout, this, &MonitorWorker::tick);
    }
    timer_->start(intervalMs_);
    tick(); // fire an immediate first sample instead of waiting a full interval
}

void MonitorWorker::stop() {
    if (timer_) timer_->stop();
}

void MonitorWorker::requestProcessRefresh() {
    processManager_.refresh();
    emit processListReady(processManager_.list());
}

void MonitorWorker::tick() {
    PerformanceSample sample;
    sample.timestamp = currentTimestamp();
    sample.cpuPercent = cpuMonitor_.sample();

    MemorySnapshot mem = MemoryMonitor::sample();
    sample.memoryPercent = mem.usedPercent;
    sample.memoryUsedBytes = mem.usedBytes;

    DiskSnapshot disk = DiskMonitor::sample(diskPath_);
    sample.diskPercent = disk.usedPercent;
    sample.diskUsedBytes = disk.usedBytes;

    processManager_.refresh();
    sample.activeProcesses = processManager_.count();

    logger_->logSample(sample);

    auto alerts = alertManager_->evaluate(sample);
    for (const auto& a : alerts) {
        logger_->logAlert(a);
    }

    emit sampleReady(sample, cpuMonitor_.history());
    emit processListReady(processManager_.list());
    if (!alerts.empty()) {
        emit alertsTriggered(alerts);
    }
}
