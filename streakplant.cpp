#include "streakplant.h"

#include <QPainter>

StreakPlant::StreakPlant(QWidget* parent) : QWidget(parent), m_streak(0) {
    setFixedSize(78, 96);
}

void StreakPlant::setStreak(int streak) {
    m_streak = streak;
    update();
}

void StreakPlant::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#c08457"));
    painter.drawRoundedRect(18, 70, 42, 22, 4, 4);
    int leaves = qBound(0, m_streak, 8);
    int stem = 10 + leaves * 6;
    painter.setBrush(QColor("#15803d"));
    painter.drawRoundedRect(36, 70 - stem, 6, stem, 2, 2);
    for (int i = 0; i < leaves; i++)
        painter.drawEllipse(i % 2 == 0 ? 20 : 42, 64 - i * 6, 16, 10);
    if (m_streak >= 5) {
        painter.setBrush(QColor("#ec4899"));
        painter.drawEllipse(30, 68 - stem - 16, 18, 18);
    }
}
