#include "task.h"

Task::Task() {
    m_priority = Priority::Normal;
    m_category = "Study";
    m_column = Column::Todo;
    m_order = 0;
    m_repeat = Repeat::None;
}

QString Task::id() const { return m_id; }
void Task::setId(const QString& id) { m_id = id; }

QString Task::title() const { return m_title; }
void Task::setTitle(const QString& title) { m_title = title; }

QString Task::notes() const { return m_notes; }
void Task::setNotes(const QString& notes) { m_notes = notes; }

Priority Task::priority() const { return m_priority; }
void Task::setPriority(Priority priority) { m_priority = priority; }

QString Task::categoryName() const { return m_category; }
void Task::setCategoryName(const QString& name) { m_category = name; }

QDate Task::due() const { return m_due; }
void Task::setDue(const QDate& due) { m_due = due; }

Column Task::column() const { return m_column; }
void Task::setColumn(Column column) { m_column = column; }

int Task::order() const { return m_order; }
void Task::setOrder(int order) { m_order = order; }

Repeat Task::repeat() const { return m_repeat; }
void Task::setRepeat(Repeat repeat) { m_repeat = repeat; }

QVector<Subtask> Task::subtasks() const { return m_subtasks; }
void Task::setSubtasks(const QVector<Subtask>& subtasks) { m_subtasks = subtasks; }
