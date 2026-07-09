#include "ProcessTableWidget.h"
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <algorithm>
#include <cctype>

ProcessTableWidget::ProcessTableWidget(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);

    auto* toolbar = new QHBoxLayout();
    searchBox_ = new QLineEdit();
    searchBox_->setPlaceholderText("Search by name or PID...");
    sortCombo_ = new QComboBox();
    sortCombo_->addItems({"Sort: CPU Usage", "Sort: Memory Usage", "Sort: Name", "Sort: PID"});
    killButton_ = new QPushButton("Terminate Process");
    killButton_->setEnabled(false);
    killButton_->setStyleSheet("QPushButton { background-color: #e74c3c; color: white; padding: 4px 10px; }");

    toolbar->addWidget(searchBox_, 1);
    toolbar->addWidget(sortCombo_);
    toolbar->addWidget(killButton_);

    table_ = new QTableWidget(0, 5);
    table_->setHorizontalHeaderLabels({"PID", "Name", "CPU %", "Memory", "Parent PID"});
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setAlternatingRowColors(true);

    detailLabel_ = new QLabel("Select a process to see details.");

    layout->addLayout(toolbar);
    layout->addWidget(table_, 1);
    layout->addWidget(detailLabel_);

    connect(searchBox_, &QLineEdit::textChanged, this, &ProcessTableWidget::onFilterChanged);
    connect(sortCombo_, &QComboBox::currentIndexChanged, this, &ProcessTableWidget::onFilterChanged);
    connect(killButton_, &QPushButton::clicked, this, &ProcessTableWidget::onKillClicked);
    connect(table_, &QTableWidget::itemSelectionChanged, this, &ProcessTableWidget::onRowSelected);
}

QString ProcessTableWidget::formatBytes(uint64_t bytes) const {
    static const char* units[] = {"B", "KB", "MB", "GB"};
    double val = static_cast<double>(bytes);
    int unit = 0;
    while (val >= 1024.0 && unit < 3) { val /= 1024.0; unit++; }
    return QString::number(val, 'f', 1) + " " + units[unit];
}

void ProcessTableWidget::updateProcesses(const std::vector<ProcessInfo>& processes) {
    lastProcesses_ = processes;
    onFilterChanged();
}

void ProcessTableWidget::onFilterChanged() {
    std::vector<ProcessInfo> filtered = lastProcesses_;

    QString query = searchBox_->text().trimmed();
    if (!query.isEmpty()) {
        std::string q = query.toLower().toStdString();
        std::vector<ProcessInfo> matched;
        for (const auto& p : filtered) {
            std::string name = p.name;
            std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c){ return std::tolower(c); });
            if (name.find(q) != std::string::npos || std::to_string(p.pid) == query.toStdString()) {
                matched.push_back(p);
            }
        }
        filtered = matched;
    }

    int idx = sortCombo_->currentIndex();
    std::sort(filtered.begin(), filtered.end(), [idx](const ProcessInfo& a, const ProcessInfo& b) {
        switch (idx) {
            case 0: return a.cpuPercent > b.cpuPercent;
            case 1: return a.memoryBytes > b.memoryBytes;
            case 2: return a.name < b.name;
            case 3: return a.pid < b.pid;
        }
        return false;
    });

    repopulateTable(filtered);
}

void ProcessTableWidget::repopulateTable(const std::vector<ProcessInfo>& processes) {
    // Remember selected PID so re-population (every tick) doesn't lose selection.
    uint32_t selectedPid = 0;
    if (table_->currentRow() >= 0) {
        selectedPid = table_->item(table_->currentRow(), 0)->text().toUInt();
    }

    table_->setRowCount(static_cast<int>(processes.size()));
    int rowToReselect = -1;
    for (int i = 0; i < static_cast<int>(processes.size()); ++i) {
        const auto& p = processes[i];
        table_->setItem(i, 0, new QTableWidgetItem(QString::number(p.pid)));
        table_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(p.name)));
        table_->setItem(i, 2, new QTableWidgetItem(QString::number(p.cpuPercent, 'f', 1)));
        table_->setItem(i, 3, new QTableWidgetItem(formatBytes(p.memoryBytes)));
        table_->setItem(i, 4, new QTableWidgetItem(QString::number(p.parentPid)));
        if (p.pid == selectedPid) rowToReselect = i;
    }
    if (rowToReselect >= 0) {
        table_->selectRow(rowToReselect);
    }
}

void ProcessTableWidget::onRowSelected() {
    int row = table_->currentRow();
    if (row < 0) {
        killButton_->setEnabled(false);
        detailLabel_->setText("Select a process to see details.");
        return;
    }
    killButton_->setEnabled(true);
    QString pid = table_->item(row, 0)->text();
    QString name = table_->item(row, 1)->text();
    QString cpu = table_->item(row, 2)->text();
    QString mem = table_->item(row, 3)->text();
    detailLabel_->setText(QString("PID %1 | %2 | CPU: %3%% | Memory: %4").arg(pid, name, cpu, mem));
}

void ProcessTableWidget::onKillClicked() {
    int row = table_->currentRow();
    if (row < 0) return;
    uint32_t pid = table_->item(row, 0)->text().toUInt();
    QString name = table_->item(row, 1)->text();

    auto reply = QMessageBox::question(this, "Confirm Termination",
        QString("Terminate process \"%1\" (PID %2)?").arg(name).arg(pid),
        QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        emit terminateRequested(pid);
    }
}
