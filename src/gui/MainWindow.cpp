#include "MainWindow.h"
#include "DashboardWidget.h"
#include "ProcessTableWidget.h"
#include "LogsReportsWidget.h"
#include "SettingsWidget.h"
#include "SystemInfo.h"

#include <QTabWidget>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QMessageBox>
#include <QCloseEvent>
#include <QStyle>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("SysPulse - System Resource Monitor & Performance Analyzer");
    resize(1100, 750);

    loadConfiguration();
    setupUi();
    startMonitoring();

    // Uptime doesn't need the worker thread; a light GUI-thread timer is enough.
    auto* uptimeTimer = new QTimer(this);
    connect(uptimeTimer, &QTimer::timeout, this, &MainWindow::onUptimeTick);
    uptimeTimer->start(30000);
    onUptimeTick();
}

MainWindow::~MainWindow() {
    if (worker_) {
        QMetaObject::invokeMethod(worker_, "stop", Qt::BlockingQueuedConnection);
    }
    workerThread_.quit();
    workerThread_.wait();
}

void MainWindow::loadConfiguration() {
    configManager_ = std::make_unique<ConfigManager>("config.json");
    if (!configManager_->load()) {
        // No config file yet (first run) - persist the built-in defaults.
        configManager_->save();
    }

    const auto& cfg = configManager_->config();
    logger_ = std::make_unique<Logger>(cfg.logFilePath, cfg.alertLogPath);
    alertManager_ = std::make_unique<AlertManager>();
    alertManager_->setThresholds(cfg.cpuThreshold, cfg.memoryThreshold, cfg.diskThreshold);
    reportGenerator_ = std::make_unique<ReportGenerator>(cfg.reportExportDir);
}

void MainWindow::setupUi() {
    auto* tabs = new QTabWidget(this);
    setCentralWidget(tabs);

    dashboard_ = new DashboardWidget();
    processTab_ = new ProcessTableWidget();
    logsTab_ = new LogsReportsWidget(logger_.get(), reportGenerator_.get());
    settingsTab_ = new SettingsWidget(configManager_.get());

    tabs->addTab(dashboard_, "Dashboard");
    tabs->addTab(processTab_, "Processes");
    tabs->addTab(logsTab_, "Logs && Reports");
    tabs->addTab(settingsTab_, "Settings");

    dashboard_->setStaticSystemInfo(
        QString::fromStdString(SystemInfo::osName()),
        QString::fromStdString(SystemInfo::cpuModel()),
        SystemInfo::logicalCoreCount(),
        QString::number(SystemInfo::totalRamBytes() / (1024.0 * 1024 * 1024), 'f', 2) + " GB",
        QString::number(SystemInfo::totalDiskBytes() / (1024.0 * 1024 * 1024), 'f', 2) + " GB",
        QString::fromStdString(SystemInfo::hostName())
    );

    connect(processTab_, &ProcessTableWidget::terminateRequested, this, &MainWindow::onTerminateRequested);
    connect(settingsTab_, &SettingsWidget::configApplied, this, &MainWindow::onConfigApplied);

    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        trayIcon_ = new QSystemTrayIcon(style()->standardIcon(QStyle::SP_ComputerIcon), this);
        trayIcon_->setToolTip("SysPulse Monitor");
        trayIcon_->show();
    }
}

void MainWindow::startMonitoring() {
    worker_ = new MonitorWorker(logger_.get(), alertManager_.get());
    worker_->moveToThread(&workerThread_);

    const auto& cfg = configManager_->config();
    worker_->setIntervalMs(cfg.monitoringIntervalMs);
    worker_->setCpuHistoryLength(static_cast<size_t>(cfg.cpuHistoryLength));

    connect(&workerThread_, &QThread::started, worker_, &MonitorWorker::start);
    connect(&workerThread_, &QThread::finished, worker_, &QObject::deleteLater);

    connect(worker_, &MonitorWorker::sampleReady, this, &MainWindow::onSampleReady);
    connect(worker_, &MonitorWorker::processListReady, this, &MainWindow::onProcessListReady);
    connect(worker_, &MonitorWorker::alertsTriggered, this, &MainWindow::onAlertsTriggered);

    workerThread_.start();
}

void MainWindow::onSampleReady(PerformanceSample sample, std::deque<double> cpuHistory) {
    dashboard_->updateSample(sample, cpuHistory);
}

void MainWindow::onProcessListReady(std::vector<ProcessInfo> processes) {
    processTab_->updateProcesses(processes);
}

void MainWindow::onAlertsTriggered(std::vector<AlertEvent> alerts) {
    for (const auto& a : alerts) {
        if (trayIcon_) {
            trayIcon_->showMessage("SysPulse Alert", QString::fromStdString(a.message),
                                    QSystemTrayIcon::Warning, 5000);
        }
        logsTab_->onNewAlert(a);
    }
}

void MainWindow::onTerminateRequested(uint32_t pid) {
    std::string error;
    if (!terminationHelper_.terminate(pid, error)) {
        QMessageBox::warning(this, "Termination Failed", QString::fromStdString(error));
    }
}

void MainWindow::onConfigApplied(const AppConfig& config) {
    alertManager_->setThresholds(config.cpuThreshold, config.memoryThreshold, config.diskThreshold);
    logger_->setPerformanceLogPath(config.logFilePath);
    logger_->setAlertLogPath(config.alertLogPath);
    reportGenerator_->setExportDir(config.reportExportDir);

    QMetaObject::invokeMethod(worker_, [this, config]() {
        worker_->setIntervalMs(config.monitoringIntervalMs);
        worker_->setCpuHistoryLength(static_cast<size_t>(config.cpuHistoryLength));
    }, Qt::QueuedConnection);
}

void MainWindow::onUptimeTick() {
    dashboard_->updateUptime(QString::fromStdString(SystemInfo::uptimeString()));
}
