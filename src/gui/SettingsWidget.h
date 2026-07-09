#pragma once
#include <QWidget>
#include "ConfigManager.h"

class QSpinBox;
class QDoubleSpinBox;
class QLineEdit;
class QPushButton;
class QLabel;

// "Configuration Management" tab: interval, thresholds, log/report paths.
class SettingsWidget : public QWidget {
    Q_OBJECT
public:
    explicit SettingsWidget(ConfigManager* configManager, QWidget* parent = nullptr);

signals:
    void configApplied(const AppConfig& config);

private slots:
    void onSave();
    void browseLogPath();
    void browseReportDir();

private:
    ConfigManager* configManager_;

    QSpinBox* intervalSpin_;
    QDoubleSpinBox* cpuThresholdSpin_;
    QDoubleSpinBox* memThresholdSpin_;
    QDoubleSpinBox* diskThresholdSpin_;
    QLineEdit* logPathEdit_;
    QLineEdit* reportDirEdit_;
    QSpinBox* cleanupDaysSpin_;
    QLabel* statusLabel_;

    void loadFromConfig();
};
