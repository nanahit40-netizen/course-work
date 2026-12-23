#include "todolist.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QUuid>

#include <algorithm>

namespace {

QString priorityName(Priority p) {
    if (p == Priority::High) return "high";
    if (p == Priority::Low) return "low";
    return "normal";
}

Priority priorityFrom(const QString& s) {
    if (s == "high") return Priority::High;
    if (s == "low") return Priority::Low;
    return Priority::Normal;
}

QString columnName(Column c) {
    if (c == Column::Doing) return "doing";
    if (c == Column::Done) return "done";
    return "todo";
}

Column columnFrom(const QString& s) {
    if (s == "doing") return Column::Doing;
    if (s == "done") return Column::Done;
    return Column::Todo;
}

QString repeatName(Repeat r) {
    if (r == Repeat::Daily) return "daily";
    if (r == Repeat::Weekly) return "weekly";
    if (r == Repeat::Weekdays) return "weekdays";
    return "none";
}

Repeat repeatFrom(const QString& s) {
    if (s == "daily") return Repeat::Daily;
    if (s == "weekly") return Repeat::Weekly;
    if (s == "weekdays") return Repeat::Weekdays;
    return Repeat::None;
}

QString categoryFromOld(const QString& s) {
    if (s == "work" || s == "Work") return "Work";
    if (s == "home" || s == "Home") return "Home";
    if (s == "study" || s == "Study" || s.isEmpty()) return "Study";
    return s;
}

QJsonObject toJson(const Task& t) {
    QJsonObject o;
    o["id"] = t.id();
    o["title"] = t.title();
    o["notes"] = t.notes();
    o["priority"] = priorityName(t.priority());
    o["category"] = t.categoryName();
    o["due"] = t.due().isValid() ? t.due().toString(Qt::ISODate) : "";
    o["column"] = columnName(t.column());
    o["order"] = t.order();
    o["repeat"] = repeatName(t.repeat());
    QJsonArray steps;
    for (const Subtask& step : t.subtasks()) {
        QJsonObject one;
        one["title"] = step.title;
        one["done"] = step.done;
        steps.append(one);
    }
    o["subtasks"] = steps;
    return o;
}

QDate nextDue(Repeat repeat, const QDate& due) {
    QDate base = due.isValid() ? due : QDate::currentDate();
    QDate next = base;
    if (repeat == Repeat::Daily)
        next = base.addDays(1);
    else if (repeat == Repeat::Weekly)
        next = base.addDays(7);
    else if (repeat == Repeat::Weekdays) {
        next = base.addDays(1);
        while (next.dayOfWeek() >= 6)
            next = next.addDays(1);
    }
    while (next <= QDate::currentDate() && repeat != Repeat::None) {
        if (repeat == Repeat::Weekly)
            next = next.addDays(7);
        else if (repeat == Repeat::Weekdays) {
            next = next.addDays(1);
            while (next.dayOfWeek() >= 6)
                next = next.addDays(1);
        } else
            next = next.addDays(1);
        if (next > QDate::currentDate().addYears(2))
            break;
    }
    return next;
}

}

TodoList::TodoList(QObject* parent) : QObject(parent) {
    load();
    ensureDefaultCategories();
}

void TodoList::ensureDefaultCategories() {
    auto has = [this](const QString& name) {
        for (const TaskCategory& c : m_categories)
            if (c.name == name)
                return true;
        return false;
    };
    if (!has("Study")) m_categories.prepend(TaskCategory{"Study", "#3b82f6"});
    if (!has("Work")) m_categories.append(TaskCategory{"Work", "#22c55e"});
    if (!has("Home")) m_categories.append(TaskCategory{"Home", "#f59e0b"});
}

void TodoList::addTask(const QString& title, Priority priority, const QString& category) {
    QString text = title.trimmed();
    if (text.isEmpty())
        return;

    Task t;
    t.setId(QUuid::createUuid().toString(QUuid::WithoutBraces));
    t.setTitle(text);
    t.setPriority(priority);
    t.setCategoryName(category.isEmpty() ? "Study" : category);
    t.setColumn(Column::Todo);
    t.setOrder(100000);
    m_tasks.append(t);
    sortColumns();
    save();
    emit changed();
}

void TodoList::removeTask(const QString& id) {
    for (int i = 0; i < m_tasks.size(); i++) {
        if (m_tasks[i].id() != id)
            continue;
        m_undo.append(m_tasks[i]);
        if (m_undo.size() > 30)
            m_undo.removeFirst();
        m_tasks.removeAt(i);
        save();
        emit changed();
        return;
    }
}

bool TodoList::undo() {
    if (m_undo.isEmpty())
        return false;
    m_tasks.append(m_undo.takeLast());
    sortColumns();
    save();
    emit changed();
    return true;
}

bool TodoList::canUndo() const {
    return !m_undo.isEmpty();
}

void TodoList::updateTask(const QString& id, const QString& title, const QString& notes,
                          Priority priority, const QString& category, const QDate& due,
                          Column column, Repeat repeat) {
    Task* t = find(id);
    if (!t)
        return;

    QString text = title.trimmed();
    if (text.isEmpty())
        text = t->title();

    bool becameDone = t->column() != Column::Done && column == Column::Done;
    t->setTitle(text);
    t->setNotes(notes);
    t->setPriority(priority);
    if (!category.isEmpty() && category != "Add category...")
        t->setCategoryName(category);
    t->setDue(due);
    t->setColumn(column);
    t->setRepeat(repeat);
    if (becameDone)
        afterCompleted(t);
    sortColumns();
    save();
    emit changed();
}

void TodoList::setSubtasks(const QString& id, const QVector<Subtask>& subtasks) {
    Task* t = find(id);
    if (!t)
        return;
    t->setSubtasks(subtasks);
    save();
    emit changed();
}

void TodoList::moveToColumn(const QString& id, Column column) {
    Task* t = find(id);
    if (!t)
        return;
    if (t->column() == column)
        return;

    bool becameDone = column == Column::Done;
    t->setColumn(column);
    t->setOrder(100000);
    if (becameDone)
        afterCompleted(t);
    sortColumns();
    save();
    emit changed();
}

void TodoList::setColumnOrder(Column column, const QStringList& ids) {
    for (int i = 0; i < ids.size(); i++) {
        Task* t = find(ids[i]);
        if (!t)
            continue;
        bool becameDone = t->column() != Column::Done && column == Column::Done;
        t->setColumn(column);
        t->setOrder(i);
        if (becameDone)
            afterCompleted(t);
    }
    sortColumns();
    save();
    emit changed();
}

QString TodoList::pickForDoing() {
    QVector<Task> pool = tasksIn(Column::Todo);
    if (pool.isEmpty())
        return "";
    int index = QRandomGenerator::global()->bounded(pool.size());
    QString id = pool[index].id();
    moveToColumn(id, Column::Doing);
    return id;
}

bool TodoList::contains(const QString& id) const {
    for (const Task& t : m_tasks) {
        if (t.id() == id)
            return true;
    }
    return false;
}

Task TodoList::taskById(const QString& id) const {
    for (const Task& t : m_tasks) {
        if (t.id() == id)
            return t;
    }
    return Task();
}

QVector<Task> TodoList::tasksIn(Column column) const {
    QVector<Task> out;
    for (const Task& t : m_tasks) {
        if (t.column() == column)
            out.append(t);
    }
    std::stable_sort(out.begin(), out.end(), [](const Task& a, const Task& b) {
        if (a.priority() != b.priority())
            return (int)a.priority() > (int)b.priority();
        return a.order() < b.order();
    });
    return out;
}

QVector<TaskCategory> TodoList::categories() const { return m_categories; }

void TodoList::addCategory(const QString& name, const QString& color) {
    QString clean = name.trimmed();
    if (clean.isEmpty() || clean == "Add category...")
        return;
    for (TaskCategory& c : m_categories) {
        if (c.name == clean) {
            c.color = color;
            save();
            emit changed();
            return;
        }
    }
    m_categories.append(TaskCategory{clean, color});
    save();
    emit changed();
}

QString TodoList::categoryColor(const QString& name) const {
    for (const TaskCategory& c : m_categories) {
        if (c.name == name)
            return c.color;
    }
    return "#3b82f6";
}

int TodoList::count() const { return m_tasks.size(); }

int TodoList::doneCount() const {
    int n = 0;
    for (const Task& t : m_tasks) {
        if (t.column() == Column::Done)
            n++;
    }
    return n;
}

int TodoList::openCount() const { return count() - doneCount(); }

int TodoList::streak() const {
    QDate day = QDate::currentDate();
    if (!m_doneDays.contains(day.toString(Qt::ISODate)))
        day = day.addDays(-1);
    int n = 0;
    while (m_doneDays.contains(day.toString(Qt::ISODate))) {
        n++;
        day = day.addDays(-1);
    }
    return n;
}

QVector<int> TodoList::lastWeekCounts() const {
    QVector<int> counts;
    for (int i = 6; i >= 0; --i) {
        QString key = QDate::currentDate().addDays(-i).toString(Qt::ISODate);
        counts.append(m_doneCounts.value(key, 0));
    }
    return counts;
}

Task* TodoList::find(const QString& id) {
    for (Task& t : m_tasks) {
        if (t.id() == id)
            return &t;
    }
    return nullptr;
}

void TodoList::sortColumns() {
    for (int c = 0; c < 3; c++) {
        QVector<int> idx;
        for (int i = 0; i < m_tasks.size(); i++) {
            if ((int)m_tasks[i].column() == c)
                idx.append(i);
        }
        std::stable_sort(idx.begin(), idx.end(), [&](int a, int b) {
            if (m_tasks[a].priority() != m_tasks[b].priority())
                return (int)m_tasks[a].priority() > (int)m_tasks[b].priority();
            return m_tasks[a].order() < m_tasks[b].order();
        });
        for (int n = 0; n < idx.size(); n++)
            m_tasks[idx[n]].setOrder(n);
    }
}

void TodoList::noteToday() {
    QString day = QDate::currentDate().toString(Qt::ISODate);
    if (!m_doneDays.contains(day))
        m_doneDays.append(day);
    m_doneCounts[day] = m_doneCounts.value(day, 0) + 1;
}

void TodoList::afterCompleted(Task* task) {
    noteToday();
    if (!task || task->repeat() == Repeat::None)
        return;
    task->setDue(nextDue(task->repeat(), task->due()));
    task->setColumn(Column::Todo);
    task->setOrder(0);
    QVector<Subtask> steps = task->subtasks();
    for (Subtask& step : steps)
        step.done = false;
    task->setSubtasks(steps);
}

QString TodoList::filePath() const {
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + "/tasks.json";
}

void TodoList::save() const {
    QJsonArray tasks;
    for (const Task& t : m_tasks)
        tasks.append(toJson(t));

    QJsonArray days;
    for (const QString& day : m_doneDays)
        days.append(day);

    QJsonObject counts;
    for (auto it = m_doneCounts.cbegin(); it != m_doneCounts.cend(); ++it)
        counts[it.key()] = it.value();

    QJsonArray cats;
    for (const TaskCategory& c : m_categories) {
        QJsonObject one;
        one["name"] = c.name;
        one["color"] = c.color;
        cats.append(one);
    }

    QJsonObject root;
    root["tasks"] = tasks;
    root["doneDays"] = days;
    root["doneCounts"] = counts;
    root["categories"] = cats;

    QFile f(filePath());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return;
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

void TodoList::load() {
    QFile f(filePath());
    if (!f.open(QIODevice::ReadOnly))
        return;

    QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
    for (const QJsonValue& v : root["tasks"].toArray()) {
        QJsonObject o = v.toObject();
        Task t;
        t.setId(o["id"].toString());
        t.setTitle(o["title"].toString());
        t.setNotes(o["notes"].toString());
        t.setPriority(priorityFrom(o["priority"].toString()));
        t.setCategoryName(categoryFromOld(o["category"].toString()));
        QString due = o["due"].toString();
        if (!due.isEmpty())
            t.setDue(QDate::fromString(due, Qt::ISODate));
        t.setColumn(columnFrom(o["column"].toString()));
        t.setOrder(o["order"].toInt());
        t.setRepeat(repeatFrom(o["repeat"].toString()));
        QVector<Subtask> steps;
        for (const QJsonValue& stepValue : o["subtasks"].toArray()) {
            QJsonObject stepObject = stepValue.toObject();
            Subtask step;
            step.title = stepObject["title"].toString();
            step.done = stepObject["done"].toBool();
            if (!step.title.isEmpty())
                steps.append(step);
        }
        t.setSubtasks(steps);
        if (t.id().isEmpty() || t.title().isEmpty())
            continue;
        m_tasks.append(t);
    }
    for (const QJsonValue& v : root["doneDays"].toArray()) {
        QString day = v.toString();
        m_doneDays.append(day);
        if (!m_doneCounts.contains(day))
            m_doneCounts.insert(day, 1);
    }
    QJsonObject counts = root["doneCounts"].toObject();
    for (auto it = counts.begin(); it != counts.end(); ++it)
        m_doneCounts.insert(it.key(), it.value().toInt());
    for (const QJsonValue& v : root["categories"].toArray()) {
        QJsonObject o = v.toObject();
        if (o["name"].toString().isEmpty())
            continue;
        m_categories.append(TaskCategory{o["name"].toString(), o["color"].toString()});
    }
    sortColumns();
}
