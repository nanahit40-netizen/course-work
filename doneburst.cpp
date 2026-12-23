#include "doneburst.h"

#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <QTimer>

DoneBurst::DoneBurst(QWidget* parent) : QWidget(parent), m_frame(0) {
    hide();
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_NoSystemBackground);
    connect(&m_timer, &QTimer::timeout, this, [this]() {
        m_frame++;
        for (Piece& piece : m_pieces) {
            piece.x += piece.vx;
            piece.y += piece.vy;
            piece.vy += 0.18;
        }
        update();
        if (m_frame > 72) {
            m_timer.stop();
            hide();
        }
    });
}

void DoneBurst::play() {
    if (!parentWidget())
        return;
    setGeometry(parentWidget()->rect());
    raise();
    m_pieces.clear();
    QRandomGenerator* random = QRandomGenerator::global();
    qreal cx = width() / 2.0;
    qreal cy = height() / 2.4;
    for (int i = 0; i < 42; i++) {
        Piece piece;
        piece.x = cx;
        piece.y = cy;
        piece.vx = (random->generateDouble() - 0.5) * 16.0;
        piece.vy = -random->generateDouble() * 12.0 - 2.0;
        piece.size = 6 + random->bounded(8);
        int pick = random->bounded(5);
        if (pick == 0)
            piece.color = QColor("#db2777");
        else if (pick == 1)
            piece.color = QColor("#f59e0b");
        else if (pick == 2)
            piece.color = QColor("#22c55e");
        else if (pick == 3)
            piece.color = QColor("#3b82f6");
        else
            piece.color = QColor("#a855f7");
        m_pieces.append(piece);
    }
    m_frame = 0;
    show();
    m_timer.start(16);
}

void DoneBurst::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    int alpha = 255;
    if (m_frame > 40)
        alpha = qMax(0, 255 - (m_frame - 40) * 8);
    painter.setPen(Qt::NoPen);
    for (const Piece& piece : m_pieces) {
        QColor color = piece.color;
        color.setAlpha(alpha);
        painter.setBrush(color);
        painter.drawEllipse(QPointF(piece.x, piece.y), piece.size, piece.size);
    }

    qreal grow = qMin(1.0, m_frame / 14.0);
    int checkAlpha = m_frame < 18 ? int(255 * grow) : alpha;
    QPen pen(QColor(22, 163, 74, checkAlpha), 12, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    qreal s = 54 * (0.65 + 0.35 * grow);
    qreal cx = width() / 2.0;
    qreal cy = height() / 2.4;
    QPainterPath path;
    path.moveTo(cx - s, cy);
    path.lineTo(cx - s * 0.25, cy + s * 0.72);
    path.lineTo(cx + s, cy - s * 0.85);
    painter.drawPath(path);
}
