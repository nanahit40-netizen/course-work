#ifndef DONEBURST_H
#define DONEBURST_H

#include <QColor>
#include <QTimer>
#include <QVector>
#include <QWidget>

class DoneBurst : public QWidget {
public:
    explicit DoneBurst(QWidget* parent = nullptr);
    void play();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    struct Piece {
        qreal x;
        qreal y;
        qreal vx;
        qreal vy;
        qreal size;
        QColor color;
    };

    QVector<Piece> m_pieces;
    QTimer m_timer;
    int m_frame;
};

#endif
