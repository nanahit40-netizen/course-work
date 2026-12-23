#ifndef TASK_H
#define TASK_H

#include <QDate>
#include <QString>
#include <QVector>

enum class Priority { Low = 0, Normal = 1, High = 2 };
enum class Column { Todo = 0, Doing = 1, Done = 2 };
enum class Repeat { None = 0, Daily = 1, Weekly = 2, Weekdays = 3 };

struct Subtask {
    QString title;
    bool done = false;
};

class Task {
public:
    Task();

    QString id() const;
    void setId(const QString& id);

    QString title() const;
    void setTitle(const QString& title);

    QString notes() const;
    void setNotes(const QString& notes);

    Priority priority() const;
    void setPriority(Priority priority);

    QString categoryName() const;
    void setCategoryName(const QString& name);

    QDate due() const;
    void setDue(const QDate& due);

    Column column() const;
    void setColumn(Column column);

    int order() const;
    void setOrder(int order);

    Repeat repeat() const;
    void setRepeat(Repeat repeat);

    QVector<Subtask> subtasks() const;
    void setSubtasks(const QVector<Subtask>& subtasks);

private:
    QString m_id;
    QString m_title;
    QString m_notes;
    Priority m_priority;
    QString m_category;
    QDate m_due;
    Column m_column;
    int m_order;
    Repeat m_repeat;
    QVector<Subtask> m_subtasks;
};

#endif
