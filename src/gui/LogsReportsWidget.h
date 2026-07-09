#pragma once
#include <QWidget>
#include "Logger.h"
#include "ReportGenerator.h"

class QTableWidget;
class QDateEdit;
class QComboBox;
class QPushButton;
class QLabel;

// "Performance Logging" + "Report Generation" + "Search & Statistics" tab.
class LogsReportsWidget : public QWidget {
    Q_OBJECT
public:
    explicit LogsReportsWidget(Logger* logger, ReportGenerator* reportGen, QWidget* parent = nullptr);

public slots:
    void refreshLogView();
    void onNewAlert(const AlertEvent& alert);

private slots:
    void onFilterByDate();
    void onGenerateReport();
    void onCleanupLogs();

private:
    Logger* logger_;
    ReportGenerator* reportGen_;

    QTableWidget* logTable_;
    QTableWidget* alertTable_;
    QDateEdit* dateFilter_;
    QComboBox* reportKindCombo_;
    QComboBox* reportFormatCombo_;
    QPushButton* generateButton_;
    QLabel* statusLabel_;

    void populateLogTable(const std::vector<PerformanceSample>& rows);
};
