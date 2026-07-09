#include "LogsReportsWidget.h"
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QDateEdit>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QTabWidget>

LogsReportsWidget::LogsReportsWidget(Logger* logger, ReportGenerator* reportGen, QWidget* parent)
    : QWidget(parent), logger_(logger), reportGen_(reportGen) {

    auto* mainLayout = new QVBoxLayout(this);
    auto* inner = new QTabWidget();

    // --- Performance log view ---
    auto* logPage = new QWidget();
    auto* logLayout = new QVBoxLayout(logPage);
    auto* filterRow = new QHBoxLayout();
    dateFilter_ = new QDateEdit(QDate::currentDate());
    dateFilter_->setCalendarPopup(true);
    auto* filterBtn = new QPushButton("Filter by Date");
    auto* clearBtn = new QPushButton("Show All");
    auto* cleanupBtn = new QPushButton("Clean Up Old Logs");
    filterRow->addWidget(new QLabel("Date:"));
    filterRow->addWidget(dateFilter_);
    filterRow->addWidget(filterBtn);
    filterRow->addWidget(clearBtn);
    filterRow->addStretch();
    filterRow->addWidget(cleanupBtn);

    logTable_ = new QTableWidget(0, 6);
    logTable_->setHorizontalHeaderLabels({"Timestamp", "CPU %", "Memory %", "Memory Used", "Disk %", "Processes"});
    logTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    logTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    logTable_->setAlternatingRowColors(true);

    logLayout->addLayout(filterRow);
    logLayout->addWidget(logTable_);
    inner->addTab(logPage, "Performance Log");

    // --- Alerts view ---
    auto* alertPage = new QWidget();
    auto* alertLayout = new QVBoxLayout(alertPage);
    alertTable_ = new QTableWidget(0, 4);
    alertTable_->setHorizontalHeaderLabels({"Timestamp", "Type", "Value", "Message"});
    alertTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    alertTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    alertTable_->setAlternatingRowColors(true);
    alertLayout->addWidget(alertTable_);
    inner->addTab(alertPage, "Alert History");

    mainLayout->addWidget(inner, 1);

    // --- Report generation group ---
    auto* reportGroup = new QGroupBox("Generate Report");
    auto* reportLayout = new QHBoxLayout(reportGroup);
    reportKindCombo_ = new QComboBox();
    reportKindCombo_->addItems({"Daily Performance Report", "System Health Report",
                                 "CPU Usage Summary", "Memory Usage Summary", "Resource Consumption Report"});
    reportFormatCombo_ = new QComboBox();
    reportFormatCombo_->addItems({"CSV", "TXT"});
    generateButton_ = new QPushButton("Generate Report");
    statusLabel_ = new QLabel("");

    reportLayout->addWidget(new QLabel("Report:"));
    reportLayout->addWidget(reportKindCombo_, 1);
    reportLayout->addWidget(new QLabel("Format:"));
    reportLayout->addWidget(reportFormatCombo_);
    reportLayout->addWidget(generateButton_);

    mainLayout->addWidget(reportGroup);
    mainLayout->addWidget(statusLabel_);

    connect(filterBtn, &QPushButton::clicked, this, &LogsReportsWidget::onFilterByDate);
    connect(clearBtn, &QPushButton::clicked, this, &LogsReportsWidget::refreshLogView);
    connect(cleanupBtn, &QPushButton::clicked, this, &LogsReportsWidget::onCleanupLogs);
    connect(generateButton_, &QPushButton::clicked, this, &LogsReportsWidget::onGenerateReport);

    refreshLogView();
}

void LogsReportsWidget::populateLogTable(const std::vector<PerformanceSample>& rows) {
    logTable_->setRowCount(static_cast<int>(rows.size()));
    for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
        const auto& s = rows[i];
        logTable_->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(s.timestamp)));
        logTable_->setItem(i, 1, new QTableWidgetItem(QString::number(s.cpuPercent, 'f', 1)));
        logTable_->setItem(i, 2, new QTableWidgetItem(QString::number(s.memoryPercent, 'f', 1)));
        logTable_->setItem(i, 3, new QTableWidgetItem(QString::number(s.memoryUsedBytes)));
        logTable_->setItem(i, 4, new QTableWidgetItem(QString::number(s.diskPercent, 'f', 1)));
        logTable_->setItem(i, 5, new QTableWidgetItem(QString::number(s.activeProcesses)));
    }
    // Show most recent rows first for readability.
    logTable_->scrollToBottom();
}

void LogsReportsWidget::refreshLogView() {
    populateLogTable(logger_->readPerformanceLog());

    auto alerts = logger_->readAlertLog();
    alertTable_->setRowCount(static_cast<int>(alerts.size()));
    for (int i = 0; i < static_cast<int>(alerts.size()); ++i) {
        const auto& a = alerts[i];
        QString typeStr = a.type == AlertType::Cpu ? "CPU" : (a.type == AlertType::Memory ? "MEMORY" : "DISK");
        alertTable_->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(a.timestamp)));
        alertTable_->setItem(i, 1, new QTableWidgetItem(typeStr));
        alertTable_->setItem(i, 2, new QTableWidgetItem(QString::number(a.value, 'f', 1)));
        alertTable_->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(a.message)));
    }
    alertTable_->scrollToBottom();
}

void LogsReportsWidget::onFilterByDate() {
    QString date = dateFilter_->date().toString("yyyy-MM-dd");
    populateLogTable(logger_->readPerformanceLog(date.toStdString()));
}

void LogsReportsWidget::onCleanupLogs() {
    logger_->cleanupOlderThan(14);
    refreshLogView();
    statusLabel_->setText("Old log entries (14+ days) removed.");
}

void LogsReportsWidget::onGenerateReport() {
    auto samples = logger_->readPerformanceLog();
    if (samples.empty()) {
        QMessageBox::information(this, "No Data", "No performance samples logged yet.");
        return;
    }

    ReportKind kind;
    switch (reportKindCombo_->currentIndex()) {
        case 0: kind = ReportKind::Daily; break;
        case 1: kind = ReportKind::SystemHealth; break;
        case 2: kind = ReportKind::CpuSummary; break;
        case 3: kind = ReportKind::MemorySummary; break;
        default: kind = ReportKind::ResourceConsumption; break;
    }
    ReportFormat fmt = reportFormatCombo_->currentIndex() == 0 ? ReportFormat::Csv : ReportFormat::Txt;

    std::string path = reportGen_->generate(kind, samples, fmt);
    if (path.empty()) {
        statusLabel_->setText("Report generation failed.");
    } else {
        statusLabel_->setText("Report saved to: " + QString::fromStdString(path));
    }
}

void LogsReportsWidget::onNewAlert(const AlertEvent&) {
    // Keep the alert table live without forcing a full re-read of the CSV every tick.
    refreshLogView();
}
