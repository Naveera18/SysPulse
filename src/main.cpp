#include <QApplication>
#include <QStyleFactory>
#include "MainWindow.h"
#include "ProcessInfo.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("SysPulse");
    QApplication::setOrganizationName("Teyzix Core Internship");

    // Required so these plain structs can be carried across the queued
    // (cross-thread) signal/slot connections between MonitorWorker and the GUI.
    qRegisterMetaType<ProcessInfo>("ProcessInfo");
    qRegisterMetaType<PerformanceSample>("PerformanceSample");
    qRegisterMetaType<AlertEvent>("AlertEvent");
    qRegisterMetaType<std::vector<ProcessInfo>>("std::vector<ProcessInfo>");
    qRegisterMetaType<std::vector<AlertEvent>>("std::vector<AlertEvent>");
    qRegisterMetaType<std::deque<double>>("std::deque<double>");

    // A dark, professional look suited to a system-monitoring tool.
    qApp->setStyle(QStyleFactory::create("Fusion"));
    QPalette palette;
    palette.setColor(QPalette::Window, QColor(37, 37, 38));
    palette.setColor(QPalette::WindowText, Qt::white);
    palette.setColor(QPalette::Base, QColor(30, 30, 30));
    palette.setColor(QPalette::AlternateBase, QColor(45, 45, 48));
    palette.setColor(QPalette::ToolTipBase, Qt::white);
    palette.setColor(QPalette::ToolTipText, Qt::white);
    palette.setColor(QPalette::Text, Qt::white);
    palette.setColor(QPalette::Button, QColor(53, 53, 53));
    palette.setColor(QPalette::ButtonText, Qt::white);
    palette.setColor(QPalette::Highlight, QColor(52, 152, 219));
    palette.setColor(QPalette::HighlightedText, Qt::black);
    qApp->setPalette(palette);

    MainWindow window;
    window.show();

    return app.exec();
}
