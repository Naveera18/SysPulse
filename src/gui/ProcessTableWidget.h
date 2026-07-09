#pragma once
#include <QWidget>
#include <vector>
#include "ProcessInfo.h"

class QTableWidget;
class QLineEdit;
class QComboBox;
class QPushButton;
class QLabel;

// "Process Manager" tab: view/search/sort/kill processes.
class ProcessTableWidget : public QWidget {
    Q_OBJECT
public:
    explicit ProcessTableWidget(QWidget* parent = nullptr);

public slots:
    void updateProcesses(const std::vector<ProcessInfo>& processes);

signals:
    void terminateRequested(uint32_t pid);

private slots:
    void onFilterChanged();
    void onKillClicked();
    void onRowSelected();

private:
    QLineEdit* searchBox_;
    QComboBox* sortCombo_;
    QTableWidget* table_;
    QPushButton* killButton_;
    QLabel* detailLabel_;

    std::vector<ProcessInfo> lastProcesses_;

    void repopulateTable(const std::vector<ProcessInfo>& processes);
    QString formatBytes(uint64_t bytes) const;
};
