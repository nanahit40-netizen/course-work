#include "tasklist.h"

#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QKeyEvent>

namespace {

TaskList* listFromSource(QObject* source) {
    auto* list = qobject_cast<TaskList*>(source);
    if (list)
        return list;
    auto* widget = qobject_cast<QWidget*>(source);
    if (!widget)
        return nullptr;
    return qobject_cast<TaskList*>(widget->parentWidget());
}

}

TaskList::TaskList(int column, QWidget* parent) : QListWidget(parent), m_column(column) {
    setSelectionMode(QAbstractItemView::SingleSelection);
    setDragEnabled(true);
    setAcceptDrops(true);
    setDropIndicatorShown(true);
    setDragDropMode(QAbstractItemView::DragDrop);
    setDefaultDropAction(Qt::CopyAction);
    setSpacing(2);
}

QString TaskList::draggedId() const {
    return m_dragId;
}

void TaskList::startDrag(Qt::DropActions supportedActions) {
    if (currentItem())
        m_dragId = currentItem()->data(Qt::UserRole).toString();
    QListWidget::startDrag(supportedActions);
}

void TaskList::dragEnterEvent(QDragEnterEvent* event) {
    if (listFromSource(event->source())) {
        event->setDropAction(Qt::CopyAction);
        event->accept();
    } else {
        event->ignore();
    }
}

void TaskList::dragMoveEvent(QDragMoveEvent* event) {
    if (listFromSource(event->source())) {
        event->setDropAction(Qt::CopyAction);
        event->accept();
    } else {
        event->ignore();
    }
}

void TaskList::dropEvent(QDropEvent* event) {
    TaskList* src = listFromSource(event->source());
    if (!src || src->draggedId().isEmpty()) {
        event->ignore();
        return;
    }
    int row = indexAt(event->position().toPoint()).row();
    emit taskDropped(src->draggedId(), m_column, row);
    event->setDropAction(Qt::CopyAction);
    event->accept();
}

void TaskList::keyPressEvent(QKeyEvent* event) {
    if ((event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace) && currentItem()) {
        emit deleteRequested(currentItem()->data(Qt::UserRole).toString());
        return;
    }
    if (event->key() == Qt::Key_Space && currentItem()) {
        emit toggleRequested(currentItem()->data(Qt::UserRole).toString());
        return;
    }
    if (event->matches(QKeySequence::Undo)) {
        emit undoRequested();
        return;
    }
    QListWidget::keyPressEvent(event);
}
