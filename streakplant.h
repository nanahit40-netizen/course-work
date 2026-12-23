#ifndef STREAKPLANT_H
#define STREAKPLANT_H

#include <QWidget>

class StreakPlant : public QWidget {
public:
    explicit StreakPlant(QWidget* parent = nullptr);
    void setStreak(int streak);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    int m_streak;
};

#endif
