#pragma once
#include <QWidget>
#include <QColor>
#include <deque>

// A small self-contained line chart for showing a rolling history of
// percentage values (0-100). Implemented with QPainter so the project has
// no dependency on the optional QtCharts module.
class UsageGraphWidget : public QWidget {
    Q_OBJECT
public:
    explicit UsageGraphWidget(QWidget* parent = nullptr);

    void setData(const std::deque<double>& values);
    void setLineColor(const QColor& color) { lineColor_ = color; update(); }
    void setLabel(const QString& label) { label_ = label; update(); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::deque<double> values_;
    QColor lineColor_ = QColor("#2ecc71");
    QString label_;
};
