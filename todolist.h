#ifndef TODOLIST_H
#define TODOLIST_H

#include "task.h"

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

struct TaskCategory {
    QString name;
    QString color;
};

class TodoList : public QObject {
    Q_OBJECT

public:
    explicit TodoList(QObject* parent = nullptr);

    void addTask(const QString& title, Priority priority, const QString& category);
    void removeTask(const QString& id);
    bool undo();
    bool canUndo() const;

    void updateTask(const QString& id, const QString& title, const QString& notes,
                    Priority priority, const QString& category, const QDate& due,
                    Column column, Repeat repeat);
    void setSubtasks(const QString& id, const QVector<Subtask>& subtasks);
    void moveToColumn(const QString& id, Column column);
    void setColumnOrder(Column column, const QStringList& ids);
    QString pickForDoing();

    bool contains(const QString& id) const;
    Task taskById(const QString& id) const;
    QVector<Task> tasksIn(Column column) const;

    QVector<TaskCategory> categories() const;
    void addCategory(const QString& name, const QString& color);
    QString categoryColor(const QString& name) const;

    int count() const;
    int doneCount() const;
    int openCount() const;
    int streak() const;
    QVector<int> lastWeekCounts() const;

signals:
    void changed();

private:
    Task* find(const QString& id);
    void sortColumns();
    void noteToday();
    void afterCompleted(Task* task);
    void save() const;
    void load();
    QString filePath() const;
    void ensureDefaultCategories();

    QVector<Task> m_tasks;
    QVector<Task> m_undo;
    QStringList m_doneDays;
    QHash<QString, int> m_doneCounts;
    QVector<TaskCategory> m_categories;
};

#endif
