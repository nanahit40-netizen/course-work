#ifndef TASKLIST_H
#define TASKLIST_H

#include <QListWidget>

class QDragEnterEvent;
class QDragMoveEvent;
class QDropEvent;
class QKeyEvent;

class TaskList : public QListWidget {
    Q_OBJECT

public:
    explicit TaskList(int column, QWidget* parent = nullptr);
    QString draggedId() const;

signals:
    void taskDropped(const QString& id, int column, int row);
    void toggleRequested(const QString& id);
    void deleteRequested(const QString& id);
    void undoRequested();

protected:
    void startDrag(Qt::DropActions supportedActions) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragMoveEvent(QDragMoveEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    int m_column;
    QString m_dragId;
};

#endif
