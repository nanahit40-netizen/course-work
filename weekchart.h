#ifndef WEEKCHART_H
#define WEEKCHART_H

#include <QVector>
#include <QWidget>

class WeekChart : public QWidget {
public:
    explicit WeekChart(QWidget* parent = nullptr);
    void setCounts(const QVector<int>& counts);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QVector<int> m_counts;
};

#endif
