#include "weekchart.h"

#include <QDate>
#include <QPainter>

WeekChart::WeekChart(QWidget* parent) : QWidget(parent) {
    setMinimumSize(220, 96);
}

void WeekChart::setCounts(const QVector<int>& counts) {
    m_counts = counts;
    update();
}

void WeekChart::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if (m_counts.isEmpty())
        return;
    int maxValue = 1;
    for (int value : m_counts)
        maxValue = qMax(maxValue, value);
    int count = m_counts.size();
    int gap = 8;
    int barWidth = qMax(10, (width() - gap * (count + 1)) / count);
    for (int i = 0; i < count; i++) {
        int barHeight = int((height() - 22) * (m_counts[i] / double(maxValue)));
        if (m_counts[i] > 0 && barHeight < 4)
            barHeight = 4;
        int x = gap + i * (barWidth + gap);
        int y = height() - 18 - barHeight;
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#db2777"));
        painter.drawRoundedRect(x, y, barWidth, barHeight, 3, 3);
        painter.setPen(QColor("#6b7280"));
        QDate day = QDate::currentDate().addDays(i - (count - 1));
        painter.drawText(QRect(x - 2, height() - 16, barWidth + 4, 14), Qt::AlignCenter,
                         day.toString("ddd").left(1));
    }
}
