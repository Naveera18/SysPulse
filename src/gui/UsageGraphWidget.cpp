#include "UsageGraphWidget.h"
#include <QPainter>
#include <QPainterPath>
#include <algorithm>

UsageGraphWidget::UsageGraphWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(140);
}

void UsageGraphWidget::setData(const std::deque<double>& values) {
    values_ = values;
    update();
}

void UsageGraphWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const int margin = 8;
    QRectF plotRect(margin, margin + 16, width() - 2 * margin, height() - 2 * margin - 16);

    // Background
    p.fillRect(rect(), QColor("#1e1e1e"));

    // Grid lines at 25/50/75/100%
    p.setPen(QPen(QColor("#333333"), 1));
    for (int pct = 0; pct <= 100; pct += 25) {
        double y = plotRect.bottom() - (pct / 100.0) * plotRect.height();
        p.drawLine(QPointF(plotRect.left(), y), QPointF(plotRect.right(), y));
    }

    // Label + current value
    p.setPen(QColor("#cccccc"));
    QString current = values_.empty() ? "--" : QString::number(values_.back(), 'f', 1) + "%";
    p.drawText(QRectF(margin, 0, width() - 2 * margin, 16), Qt::AlignLeft, label_ + "  " + current);

    if (values_.size() < 2) return;

    QPainterPath path;
    QPainterPath fillPath;
    int n = static_cast<int>(values_.size());
    for (int i = 0; i < n; ++i) {
        double x = plotRect.left() + (static_cast<double>(i) / (n - 1)) * plotRect.width();
        double v = std::clamp(values_[i], 0.0, 100.0);
        double y = plotRect.bottom() - (v / 100.0) * plotRect.height();
        if (i == 0) {
            path.moveTo(x, y);
            fillPath.moveTo(x, plotRect.bottom());
            fillPath.lineTo(x, y);
        } else {
            path.lineTo(x, y);
            fillPath.lineTo(x, y);
        }
    }
    fillPath.lineTo(plotRect.right(), plotRect.bottom());
    fillPath.closeSubpath();

    QColor fillColor = lineColor_;
    fillColor.setAlpha(40);
    p.fillPath(fillPath, fillColor);

    p.setPen(QPen(lineColor_, 2));
    p.drawPath(path);
}
