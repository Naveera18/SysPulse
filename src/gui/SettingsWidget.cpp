#include "SettingsWidget.h"
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFileDialog>

SettingsWidget::SettingsWidget(ConfigManager* configManager, QWidget* parent)
    : QWidget(parent), configManager_(configManager) {

    auto* mainLayout = new QVBoxLayout(this);

    auto* group = new QGroupBox("Monitoring Configuration");
    auto* form = new QFormLayout(group);

    intervalSpin_ = new QSpinBox();
    intervalSpin_->setRange(250, 60000);
    intervalSpin_->setSuffix(" ms");
    intervalSpin_->setSingleStep(250);

    cpuThresholdSpin_ = new QDoubleSpinBox();
    cpuThresholdSpin_->setRange(1.0, 100.0);
    cpuThresholdSpin_->setSuffix(" %");

    memThresholdSpin_ = new QDoubleSpinBox();
    memThresholdSpin_->setRange(1.0, 100.0);
    memThresholdSpin_->setSuffix(" %");

    diskThresholdSpin_ = new QDoubleSpinBox();
    diskThresholdSpin_->setRange(1.0, 100.0);
    diskThresholdSpin_->setSuffix(" %");

    cleanupDaysSpin_ = new QSpinBox();
    cleanupDaysSpin_->setRange(1, 365);
    cleanupDaysSpin_->setSuffix(" days");

    logPathEdit_ = new QLineEdit();
    auto* logBrowseBtn = new QPushButton("Browse...");
    auto* logRow = new QHBoxLayout();
    logRow->addWidget(logPathEdit_);
    logRow->addWidget(logBrowseBtn);
    auto* logRowWidget = new QWidget(); logRowWidget->setLayout(logRow);

    reportDirEdit_ = new QLineEdit();
    auto* reportBrowseBtn = new QPushButton("Browse...");
    auto* reportRow = new QHBoxLayout();
    reportRow->addWidget(reportDirEdit_);
    reportRow->addWidget(reportBrowseBtn);
    auto* reportRowWidget = new QWidget(); reportRowWidget->setLayout(reportRow);

    form->addRow("Monitoring Interval:", intervalSpin_);
    form->addRow("CPU Alert Threshold:", cpuThresholdSpin_);
    form->addRow("Memory Alert Threshold:", memThresholdSpin_);
    form->addRow("Disk Alert Threshold:", diskThresholdSpin_);
    form->addRow("Log Cleanup Age:", cleanupDaysSpin_);
    form->addRow("Performance Log File:", logRowWidget);
    form->addRow("Report Export Directory:", reportRowWidget);

    auto* saveBtn = new QPushButton("Save & Apply Settings");
    saveBtn->setStyleSheet("QPushButton { background-color: #2ecc71; color: white; padding: 6px 14px; }");
    statusLabel_ = new QLabel("");

    mainLayout->addWidget(group);
    mainLayout->addWidget(saveBtn);
    mainLayout->addWidget(statusLabel_);
    mainLayout->addStretch();

    connect(saveBtn, &QPushButton::clicked, this, &SettingsWidget::onSave);
    connect(logBrowseBtn, &QPushButton::clicked, this, &SettingsWidget::browseLogPath);
    connect(reportBrowseBtn, &QPushButton::clicked, this, &SettingsWidget::browseReportDir);

    loadFromConfig();
}

void SettingsWidget::loadFromConfig() {
    const auto& c = configManager_->config();
    intervalSpin_->setValue(c.monitoringIntervalMs);
    cpuThresholdSpin_->setValue(c.cpuThreshold);
    memThresholdSpin_->setValue(c.memoryThreshold);
    diskThresholdSpin_->setValue(c.diskThreshold);
    cleanupDaysSpin_->setValue(c.logCleanupDays);
    logPathEdit_->setText(QString::fromStdString(c.logFilePath));
    reportDirEdit_->setText(QString::fromStdString(c.reportExportDir));
}

void SettingsWidget::browseLogPath() {
    QString path = QFileDialog::getSaveFileName(this, "Select Performance Log File",
                                                 logPathEdit_->text(), "CSV Files (*.csv)");
    if (!path.isEmpty()) logPathEdit_->setText(path);
}

void SettingsWidget::browseReportDir() {
    QString dir = QFileDialog::getExistingDirectory(this, "Select Report Export Directory", reportDirEdit_->text());
    if (!dir.isEmpty()) reportDirEdit_->setText(dir);
}

void SettingsWidget::onSave() {
    AppConfig& c = configManager_->config();
    c.monitoringIntervalMs = intervalSpin_->value();
    c.cpuThreshold = cpuThresholdSpin_->value();
    c.memoryThreshold = memThresholdSpin_->value();
    c.diskThreshold = diskThresholdSpin_->value();
    c.logCleanupDays = cleanupDaysSpin_->value();
    c.logFilePath = logPathEdit_->text().toStdString();
    c.reportExportDir = reportDirEdit_->text().toStdString();

    configManager_->save();
    emit configApplied(c);
    statusLabel_->setText("Settings saved and applied.");
}
