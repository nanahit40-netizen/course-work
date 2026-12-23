#include "mainwindow.h"

#include "doneburst.h"
#include "streakplant.h"
#include "tasklist.h"
#include "weekchart.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QColorDialog>
#include <QGroupBox>
#include <QInputDialog>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPixmap>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QSplitter>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <QVector>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    m_list = new TodoList(this);
    if (QSettings().contains("theme"))
        m_theme = QSettings().value("theme").toInt();
    else
        m_theme = QSettings().value("dark", false).toBool() ? 3 : 0;
    m_sound = QSettings().value("sound", true).toBool();
    m_loadingPanel = false;
    m_refreshing = false;
    m_flashTicks = 0;
    m_secondsLeft = 25 * 60;
    m_onBreak = false;
    m_burst = nullptr;
    m_flashTimer = new QTimer(this);
    m_flashTimer->setInterval(140);
    connect(m_flashTimer, &QTimer::timeout, this, &MainWindow::flashTick);

    buildInterface();
    applyTheme();
    connect(m_list, &TodoList::changed, this, &MainWindow::refresh);
    refresh();
}

void MainWindow::buildInterface() {
    setWindowTitle("To do");
    resize(980, 640);

    QWidget* page = new QWidget(this);
    setCentralWidget(page);

    m_input = new QLineEdit(page);
    m_input->setPlaceholderText("What do you need to do?");

    m_addPriority = new QComboBox(page);
    m_addPriority->addItems({"Low", "Normal", "High"});
    m_addPriority->setCurrentIndex(1);
    m_addPriority->setMinimumWidth(130);
    m_addPriority->view()->setMinimumWidth(130);

    m_addCategory = new QComboBox(page);
    m_addCategory->setMinimumWidth(150);
    m_addCategory->view()->setMinimumWidth(150);

    QPushButton* addButton = new QPushButton("Add", page);
    addButton->setObjectName("addButton");

    m_search = new QLineEdit(page);
    m_search->setPlaceholderText("Search");
    m_search->setClearButtonEnabled(true);

    m_filter = new QComboBox(page);
    m_filter->addItems({"All", "Open", "Done", "Due today"});
    m_filter->setMinimumWidth(150);
    m_filter->view()->setMinimumWidth(150);

    m_focus = new QPushButton("Focus", page);
    m_focus->setCheckable(true);
    m_focus->setToolTip("Show only the next task");

    m_themeBox = new QComboBox(page);
    m_themeBox->addItems({"Pink", "Mint", "Sunset", "Night"});
    m_themeBox->setCurrentIndex(qBound(0, m_theme, 3));
    m_themeBox->setMinimumWidth(110);

    m_soundBox = new QCheckBox("Sound", page);
    m_soundBox->setChecked(m_sound);

    m_pickButton = new QPushButton("Pick for me", page);
    m_pickButton->setToolTip("Move a random open task into Doing");

    m_undoButton = new QPushButton("Undo", page);
    m_undoButton->setObjectName("undoButton");
    m_undoButton->setToolTip("Put back the last deleted task");

    m_progress = new QProgressBar(page);
    m_progress->setTextVisible(true);
    m_streak = new QLabel(page);
    m_streak->setObjectName("streak");
    m_plant = new StreakPlant(page);
    m_chart = new WeekChart(page);
    m_clockLabel = new QLabel("25:00", page);
    m_clockLabel->setStyleSheet("font-size: 22px; font-weight: bold;");
    m_clockButton = new QPushButton("Start focus", page);
    m_doingLabel = new QLabel("No task in Doing", page);
    m_clock = new QTimer(this);
    m_clock->setInterval(1000);

    m_todo = new TaskList(0, page);
    m_doing = new TaskList(1, page);
    m_done = new TaskList(2, page);

    m_todoBox = new QGroupBox("To do", page);
    m_doingBox = new QGroupBox("Doing", page);
    m_doneBox = new QGroupBox("Done", page);
    m_todoBox->setObjectName("todoBox");
    m_doingBox->setObjectName("doingBox");
    m_doneBox->setObjectName("doneBox");
    auto* todoLay = new QVBoxLayout(m_todoBox);
    auto* doingLay = new QVBoxLayout(m_doingBox);
    auto* doneLay = new QVBoxLayout(m_doneBox);
    todoLay->addWidget(m_todo);
    doingLay->addWidget(m_doing);
    doneLay->addWidget(m_done);

    m_titleEdit = new QLineEdit(page);
    m_priorityEdit = new QComboBox(page);
    m_priorityEdit->addItems({"Low", "Normal", "High"});
    m_categoryEdit = new QComboBox(page);
    m_columnEdit = new QComboBox(page);
    m_columnEdit->addItems({"To do", "Doing", "Done"});
    m_repeatBox = new QComboBox(page);
    m_repeatBox->addItems({"Does not repeat", "Daily", "Weekly", "Weekdays"});
    m_subList = new QListWidget(page);
    m_subList->setMaximumHeight(110);
    m_subInput = new QLineEdit(page);
    m_subInput->setPlaceholderText("Add a step");
    m_useDue = new QCheckBox("Due date", page);
    m_dueEdit = new QDateEdit(QDate::currentDate(), page);
    m_dueEdit->setCalendarPopup(true);
    m_dueEdit->setDisplayFormat("yyyy-MM-dd");
    m_notes = new QTextEdit(page);
    m_notes->setPlaceholderText("Notes");
    m_status = new QLabel(page);

    QGroupBox* details = new QGroupBox("Task", page);
    details->setObjectName("detailsBox");
    auto* detailLay = new QVBoxLayout(details);
    detailLay->addWidget(new QLabel("Title", details));
    detailLay->addWidget(m_titleEdit);
    detailLay->addWidget(new QLabel("Priority", details));
    detailLay->addWidget(m_priorityEdit);
    detailLay->addWidget(new QLabel("Category", details));
    detailLay->addWidget(m_categoryEdit);
    detailLay->addWidget(new QLabel("Column", details));
    detailLay->addWidget(m_columnEdit);
    detailLay->addWidget(new QLabel("Repeat", details));
    detailLay->addWidget(m_repeatBox);
    detailLay->addWidget(m_useDue);
    detailLay->addWidget(m_dueEdit);
    detailLay->addWidget(new QLabel("Steps", details));
    detailLay->addWidget(m_subList);
    auto* stepRow = new QHBoxLayout();
    stepRow->addWidget(m_subInput, 1);
    QPushButton* stepButton = new QPushButton("Add step", details);
    stepRow->addWidget(stepButton);
    detailLay->addLayout(stepRow);
    detailLay->addWidget(new QLabel("Notes", details));
    detailLay->addWidget(m_notes, 1);

    auto* addRow = new QHBoxLayout();
    addRow->addWidget(m_input, 1);
    addRow->addWidget(m_addPriority);
    addRow->addWidget(m_addCategory);
    addRow->addWidget(addButton);

    auto* toolRow = new QHBoxLayout();
    toolRow->addWidget(m_search, 1);
    toolRow->addWidget(m_filter);
    toolRow->addWidget(m_focus);
    toolRow->addWidget(m_pickButton);
    toolRow->addWidget(m_themeBox);
    toolRow->addWidget(m_soundBox);
    toolRow->addWidget(m_undoButton);

    auto* scoreRow = new QHBoxLayout();
    scoreRow->addWidget(m_plant);
    scoreRow->addWidget(m_streak);
    scoreRow->addWidget(m_chart, 1);

    auto* clockRow = new QHBoxLayout();
    clockRow->addWidget(m_clockLabel);
    clockRow->addWidget(m_clockButton);
    clockRow->addWidget(m_doingLabel, 1);

    auto* columns = new QHBoxLayout();
    columns->addWidget(m_todoBox);
    columns->addWidget(m_doingBox);
    columns->addWidget(m_doneBox);
    QWidget* board = new QWidget(page);
    board->setLayout(columns);

    auto* split = new QSplitter(Qt::Horizontal, page);
    split->addWidget(board);
    split->addWidget(details);
    split->setStretchFactor(0, 3);
    split->setStretchFactor(1, 2);

    auto* root = new QVBoxLayout(page);
    root->addLayout(addRow);
    root->addLayout(toolRow);
    root->addWidget(m_progress);
    root->addLayout(scoreRow);
    root->addLayout(clockRow);
    root->addWidget(split, 1);
    root->addWidget(m_status);

    connect(addButton, &QPushButton::clicked, this, &MainWindow::addCurrentTask);
    connect(m_input, &QLineEdit::returnPressed, this, &MainWindow::addCurrentTask);
    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::refresh);
    connect(m_filter, &QComboBox::currentIndexChanged, this, &MainWindow::refresh);
    connect(m_focus, &QPushButton::toggled, this, &MainWindow::refresh);
    connect(m_themeBox, &QComboBox::currentIndexChanged, this, [this](int index) {
        m_theme = index;
        QSettings().setValue("theme", m_theme);
        applyTheme();
        refresh();
    });
    connect(m_soundBox, &QCheckBox::toggled, this, [this](bool on) {
        m_sound = on;
        QSettings().setValue("sound", m_sound);
    });
    connect(m_pickButton, &QPushButton::clicked, this, &MainWindow::pickTask);
    connect(m_clockButton, &QPushButton::clicked, this, &MainWindow::toggleClock);
    connect(m_clock, &QTimer::timeout, this, &MainWindow::tickClock);
    connect(stepButton, &QPushButton::clicked, this, &MainWindow::addSubtask);
    connect(m_subInput, &QLineEdit::returnPressed, this, &MainWindow::addSubtask);
    connect(m_subList, &QListWidget::itemChanged, this, &MainWindow::saveSubtasks);
    connect(m_repeatBox, &QComboBox::currentIndexChanged, this, &MainWindow::applyPanel);
    connect(m_undoButton, &QPushButton::clicked, this, &MainWindow::onUndo);

    for (TaskList* list : {m_todo, m_doing, m_done}) {
        connect(list, &QListWidget::itemChanged, this, &MainWindow::onItemChanged);
        connect(list, &QListWidget::currentItemChanged, this, &MainWindow::onCurrentChanged);
        connect(list, &TaskList::taskDropped, this, &MainWindow::onDropped);
        connect(list, &TaskList::toggleRequested, this, &MainWindow::toggleTask);
        connect(list, &TaskList::deleteRequested, this, &MainWindow::removeTask);
        connect(list, &TaskList::undoRequested, this, &MainWindow::onUndo);
    }

    connect(m_titleEdit, &QLineEdit::editingFinished, this, &MainWindow::applyPanel);
    connect(m_priorityEdit, &QComboBox::currentIndexChanged, this, &MainWindow::applyPanel);
    connect(m_addCategory, &QComboBox::currentTextChanged, this, [this](const QString& text) {
        if (text == "Add category...")
            askNewCategory(m_addCategory);
    });
    connect(m_categoryEdit, &QComboBox::currentTextChanged, this, [this](const QString& text) {
        if (m_loadingPanel)
            return;
        if (text == "Add category...")
            askNewCategory(m_categoryEdit);
        else
            applyPanel();
    });
    connect(m_columnEdit, &QComboBox::currentIndexChanged, this, &MainWindow::applyPanel);
    connect(m_useDue, &QCheckBox::toggled, this, [this](bool on) {
        m_dueEdit->setEnabled(on);
        applyPanel();
    });
    connect(m_dueEdit, &QDateEdit::dateChanged, this, &MainWindow::applyPanel);
    connect(m_notes, &QTextEdit::textChanged, this, &MainWindow::applyPanel);

    m_burst = new DoneBurst(page);
    m_toast = new QLabel(page);
    m_toast->setStyleSheet(
        "background: #db2777; color: white; padding: 10px 16px; "
        "border-radius: 8px; font-weight: bold;");
    m_toast->hide();
    fillCategories();
    loadPanel();
}

bool MainWindow::night() const {
    return m_theme == 3;
}

void MainWindow::applyTheme() {
    QString sheet;
    QString pageColor = "#fff5f8";
    if (m_theme == 1)
        pageColor = "#f3fff8";
    else if (m_theme == 2)
        pageColor = "#fff3ea";
    if (night()) {
        sheet =
            "QMainWindow, QWidget { background: #1e1e1e; color: #eeeeee; }"
            "QLineEdit, QTextEdit, QComboBox, QDateEdit, QListWidget {"
            "  background: #2b2b2b; color: #eeeeee; border: 1px solid #555555; }"
            "QPushButton { background: #3a3a3a; color: #eeeeee; padding: 4px 10px; border-radius: 4px; }"
            "QPushButton:checked { background: #0f766e; color: white; }"
            "QGroupBox { margin-top: 12px; padding-top: 8px; font-weight: bold; }"
            "QGroupBox::title { subcontrol-origin: margin; left: 8px; padding: 0 4px; }"
            "QGroupBox#todoBox { background: #18283d; border: 2px solid #3b82f6; }"
            "QGroupBox#todoBox::title { color: #93c5fd; }"
            "QGroupBox#doingBox { background: #332818; border: 2px solid #f59e0b; }"
            "QGroupBox#doingBox::title { color: #fbbf24; }"
            "QGroupBox#doneBox { background: #163024; border: 2px solid #22c55e; }"
            "QGroupBox#doneBox::title { color: #86efac; }"
            "QGroupBox#detailsBox { background: #261b33; border: 2px solid #a855f7; }"
            "QGroupBox#detailsBox::title { color: #d8b4fe; }"
            "QProgressBar { border: 1px solid #444444; border-radius: 4px; text-align: center; color: white; background: #2b2b2b; }"
            "QProgressBar::chunk { background: #22c55e; }"
            "QLabel#streak { color: #fb923c; font-weight: bold; }";
    } else {
        sheet =
            "QMainWindow, QWidget { background: " + pageColor + "; color: #1f2937; }"
            "QLineEdit, QTextEdit, QComboBox, QDateEdit, QListWidget {"
            "  background: white; color: #1f2937; border: 1px solid #d0d7e2; border-radius: 4px; }"
            "QPushButton { background: #e8eef7; color: #1f2937; padding: 4px 10px; border: 1px solid #c5d0e0; border-radius: 4px; }"
            "QPushButton:checked { background: #0f766e; color: white; }"
            "QGroupBox { margin-top: 12px; padding-top: 8px; font-weight: bold; }"
            "QGroupBox::title { subcontrol-origin: margin; left: 8px; padding: 0 4px; }"
            "QGroupBox#todoBox { background: #e7f1ff; border: 2px solid #3b82f6; }"
            "QGroupBox#todoBox::title { color: #1d4ed8; }"
            "QGroupBox#doingBox { background: #fff4e0; border: 2px solid #f59e0b; }"
            "QGroupBox#doingBox::title { color: #b45309; }"
            "QGroupBox#doneBox { background: #e8f8ee; border: 2px solid #22c55e; }"
            "QGroupBox#doneBox::title { color: #15803d; }"
            "QGroupBox#detailsBox { background: #f6efff; border: 2px solid #a855f7; }"
            "QGroupBox#detailsBox::title { color: #7e22ce; }"
            "QProgressBar { border: 1px solid #c5d0e0; border-radius: 4px; text-align: center; color: #1f2937; background: white; }"
            "QProgressBar::chunk { background: #22c55e; }"
            "QLabel#streak { color: #c2410c; font-weight: bold; }";
    }
    sheet +=
        "QPushButton#addButton { background: #2563eb; color: white; border: none; font-weight: bold; }"
        "QPushButton#undoButton { background: #7c3aed; color: white; border: none; }";
    setStyleSheet(sheet);
}

void MainWindow::addCurrentTask() {
    QString category = m_addCategory->currentText();
    if (category == "Add category...")
        category = "Study";
    m_list->addTask(m_input->text(), (Priority)m_addPriority->currentIndex(), category);
    m_input->clear();
    m_input->setFocus();
}

bool MainWindow::taskVisible(const Task& task) const {
    QString q = m_search->text().trimmed();
    if (!q.isEmpty()) {
        bool inTitle = task.title().contains(q, Qt::CaseInsensitive);
        bool inNotes = task.notes().contains(q, Qt::CaseInsensitive);
        if (!inTitle && !inNotes)
            return false;
    }
    int filter = m_filter->currentIndex();
    if (filter == 1 && task.column() == Column::Done)
        return false;
    if (filter == 2 && task.column() != Column::Done)
        return false;
    if (filter == 3 && task.due() != QDate::currentDate())
        return false;
    return true;
}

TaskList* MainWindow::listFor(int column) const {
    if (column == 1) return m_doing;
    if (column == 2) return m_done;
    return m_todo;
}

QIcon MainWindow::categoryDot(const QString& category) const {
    QPixmap px(12, 12);
    px.fill(Qt::transparent);
    QPainter painter(&px);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(m_list->categoryColor(category)));
    painter.drawEllipse(1, 1, 10, 10);
    return QIcon(px);
}

QString MainWindow::duePhrase(const Task& task) const {
    if (!task.due().isValid() || task.column() == Column::Done)
        return "";
    int days = int(QDate::currentDate().daysTo(task.due()));
    if (days == 0) return "  (due today)";
    if (days == 1) return "  (due tomorrow)";
    if (days > 1) return QString("  (due in %1 days)").arg(days);
    if (days == -1) return "  (1 day overdue)";
    return QString("  (%1 days overdue)").arg(-days);
}

void MainWindow::fillList(TaskList* list, Column column, bool firstOnly) {
    int shown = 0;
    for (const Task& task : m_list->tasksIn(column)) {
        if (!taskVisible(task))
            continue;
        if (firstOnly && shown == 1)
            break;

        auto* item = new QListWidgetItem(task.title(), list);
        item->setData(Qt::UserRole, task.id());
        item->setIcon(categoryDot(task.categoryName()));
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled | Qt::ItemIsUserCheckable);

        QString label = task.title();
        int stepsDone = 0;
        for (const Subtask& step : task.subtasks()) {
            if (step.done)
                stepsDone++;
        }
        if (!task.subtasks().isEmpty())
            label += QString("  [%1/%2]").arg(stepsDone).arg(task.subtasks().size());
        label += duePhrase(task);
        if (task.repeat() != Repeat::None)
            label += "  ~";
        item->setText(label);

        QString tip = task.categoryName();
        if (task.due().isValid())
            tip += "\nDue " + task.due().toString("yyyy-MM-dd");
        if (!task.notes().isEmpty())
            tip += "\n" + task.notes();
        item->setToolTip(tip);

        QFont font = item->font();
        bool done = task.column() == Column::Done;
        font.setStrikeOut(done);
        font.setBold(task.priority() == Priority::High && !done);
        item->setFont(font);

        bool overdue = task.due().isValid() && task.due() < QDate::currentDate();
        bool dueToday = task.due() == QDate::currentDate();
        QColor background(m_list->categoryColor(task.categoryName()));
        if (done)
            background = night() ? QColor("#243028") : QColor("#e8f6ee");
        else if (overdue)
            background = night() ? QColor("#3a2424") : QColor("#fde8e8");
        else if (dueToday)
            background = night() ? QColor("#3d3420") : QColor("#fff3cd");
        else if (night())
            background.setAlpha(90);
        else
            background.setAlpha(55);
        item->setBackground(background);

        if (done) {
            item->setCheckState(Qt::Checked);
            item->setForeground(night() ? QColor("#9ca3af") : QColor("#6b7280"));
        } else {
            item->setCheckState(Qt::Unchecked);
            if (task.priority() == Priority::High || overdue)
                item->setForeground(QColor("#dc2626"));
            else if (task.priority() == Priority::Low)
                item->setForeground(night() ? QColor("#4ade80") : QColor("#15803d"));
            else
                item->setForeground(night() ? QColor("#e5e7eb") : QColor("#1f2937"));
        }

        if (task.id() == m_selectedId)
            list->setCurrentItem(item);
        shown++;
    }
}

void MainWindow::refresh() {
    if (m_refreshing)
        return;
    m_refreshing = true;
    QWidget* focused = QApplication::focusWidget();

    int total = m_list->count();
    int done = m_list->doneCount();
    m_progress->setRange(0, total == 0 ? 1 : total);
    m_progress->setValue(done);
    m_progress->setFormat(total == 0 ? "No tasks yet" : QString("%1 of %2 done").arg(done).arg(total));

    int streak = m_list->streak();
    m_streak->setText(QString("Streak: %1 day%2").arg(streak).arg(streak == 1 ? "" : "s"));
    m_plant->setStreak(streak);
    m_chart->setCounts(m_list->lastWeekCounts());
    QVector<Task> doing = m_list->tasksIn(Column::Doing);
    m_doingLabel->setText(doing.isEmpty() ? "No task in Doing" : doing.first().title());
    m_undoButton->setEnabled(m_list->canUndo());
    m_focus->setText(m_focus->isChecked() ? "Show all" : "Focus");

    bool focus = m_focus->isChecked();
    m_doingBox->setVisible(!focus);
    m_doneBox->setVisible(!focus);

    for (TaskList* list : {m_todo, m_doing, m_done}) {
        list->blockSignals(true);
        list->clear();
    }
    fillList(m_todo, Column::Todo, focus);
    if (!focus) {
        fillList(m_doing, Column::Doing, false);
        fillList(m_done, Column::Done, false);
    } else if (m_todo->count() == 0) {
        fillList(m_todo, Column::Doing, true);
    }
    for (TaskList* list : {m_todo, m_doing, m_done})
        list->blockSignals(false);

    if (m_flashTicks <= 0)
        updateStatus();
    if (focused)
        focused->setFocus();
    m_refreshing = false;
}

void MainWindow::updateStatus() {
    QString text = QString("%1 tasks, %2 open, %3 done    Enter adds, Space checks, Delete removes")
                       .arg(m_list->count())
                       .arg(m_list->openCount())
                       .arg(m_list->doneCount());
    if (!m_search->text().trimmed().isEmpty() || m_filter->currentIndex() != 0)
        text += "    Filter is on";
    m_status->setText(text);
}

void MainWindow::onItemChanged(QListWidgetItem* item) {
    if (m_refreshing || !item)
        return;
    QString id = item->data(Qt::UserRole).toString();
    if (!m_list->contains(id))
        return;
    Task task = m_list->taskById(id);
    bool checked = item->checkState() == Qt::Checked;
    bool done = task.column() == Column::Done;
    if (checked == done)
        return;
    int openBefore = m_list->openCount();
    Column dest = checked ? Column::Done : Column::Todo;
    m_list->moveToColumn(id, dest);
    noteCompleted(task.column(), dest, openBefore, task.title());
}

void MainWindow::onCurrentChanged(QListWidgetItem* current, QListWidgetItem*) {
    if (m_refreshing)
        return;
    if (!current) {
        if (m_todo->currentItem() || m_doing->currentItem() || m_done->currentItem())
            return;
        m_selectedId.clear();
        loadPanel();
        return;
    }
    m_selectedId = current->data(Qt::UserRole).toString();
    for (TaskList* list : {m_todo, m_doing, m_done}) {
        if (list->currentItem() && list->currentItem() != current) {
            list->blockSignals(true);
            list->setCurrentItem(nullptr);
            list->blockSignals(false);
        }
    }
    loadPanel();
}

void MainWindow::onDropped(const QString& id, int column, int row) {
    if (!m_list->contains(id))
        return;
    int openBefore = m_list->openCount();
    Column before = m_list->taskById(id).column();
    Column dest = (Column)column;
    bool filtering = !m_search->text().trimmed().isEmpty() || m_filter->currentIndex() != 0 || m_focus->isChecked();
    if (filtering) {
        m_list->moveToColumn(id, dest);
    } else {
        TaskList* list = listFor(column);
        QStringList ids;
        for (int i = 0; i < list->count(); i++) {
            QString itemId = list->item(i)->data(Qt::UserRole).toString();
            if (itemId != id)
                ids.append(itemId);
        }
        int insertAt = row;
        if (insertAt < 0 || insertAt > ids.size())
            insertAt = ids.size();
        ids.insert(insertAt, id);
        m_list->setColumnOrder(dest, ids);
    }
    noteCompleted(before, dest, openBefore, m_list->contains(id) ? m_list->taskById(id).title() : "");
}

void MainWindow::toggleTask(const QString& id) {
    if (!m_list->contains(id))
        return;
    Task task = m_list->taskById(id);
    int openBefore = m_list->openCount();
    Column dest = task.column() == Column::Done ? Column::Todo : Column::Done;
    m_list->moveToColumn(id, dest);
    noteCompleted(task.column(), dest, openBefore, task.title());
}

void MainWindow::removeTask(const QString& id) {
    m_list->removeTask(id);
    if (m_selectedId == id) {
        m_selectedId.clear();
        loadPanel();
    }
}

void MainWindow::onUndo() {
    QWidget* focused = QApplication::focusWidget();
    if (qobject_cast<QLineEdit*>(focused) || qobject_cast<QTextEdit*>(focused))
        return;
    m_list->undo();
}

void MainWindow::loadPanel() {
    m_loadingPanel = true;
    bool ok = m_list->contains(m_selectedId);
    m_titleEdit->setEnabled(ok);
    m_priorityEdit->setEnabled(ok);
    m_categoryEdit->setEnabled(ok);
    m_columnEdit->setEnabled(ok);
    m_repeatBox->setEnabled(ok);
    m_subList->setEnabled(ok);
    m_subInput->setEnabled(ok);
    m_useDue->setEnabled(ok);
    m_notes->setEnabled(ok);
    if (!ok) {
        m_titleEdit->clear();
        m_notes->clear();
        m_subList->clear();
        m_useDue->setChecked(false);
        m_dueEdit->setEnabled(false);
        m_loadingPanel = false;
        return;
    }
    Task task = m_list->taskById(m_selectedId);
    m_titleEdit->setText(task.title());
    m_priorityEdit->setCurrentIndex((int)task.priority());
    int categoryIndex = m_categoryEdit->findText(task.categoryName());
    if (categoryIndex >= 0)
        m_categoryEdit->setCurrentIndex(categoryIndex);
    m_columnEdit->setCurrentIndex((int)task.column());
    m_repeatBox->setCurrentIndex((int)task.repeat());
    m_useDue->setChecked(task.due().isValid());
    m_dueEdit->setEnabled(task.due().isValid());
    m_dueEdit->setDate(task.due().isValid() ? task.due() : QDate::currentDate());
    m_notes->setPlainText(task.notes());
    m_subList->clear();
    for (const Subtask& step : task.subtasks()) {
        auto* item = new QListWidgetItem(step.title, m_subList);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(step.done ? Qt::Checked : Qt::Unchecked);
    }
    m_loadingPanel = false;
}

void MainWindow::applyPanel() {
    if (m_loadingPanel || !m_list->contains(m_selectedId))
        return;
    QDate due;
    if (m_useDue->isChecked())
        due = m_dueEdit->date();
    int openBefore = m_list->openCount();
    Column before = m_list->taskById(m_selectedId).column();
    QString title = m_titleEdit->text().trimmed();
    if (title.isEmpty())
        title = m_list->taskById(m_selectedId).title();
    Column column = (Column)m_columnEdit->currentIndex();
    QString category = m_categoryEdit->currentText();
    m_list->updateTask(m_selectedId, m_titleEdit->text(), m_notes->toPlainText(),
                       (Priority)m_priorityEdit->currentIndex(), category, due, column,
                       (Repeat)m_repeatBox->currentIndex());
    noteCompleted(before, column, openBefore, title);
}

void MainWindow::noteCompleted(Column before, Column after, int openBefore, const QString& title) {
    if (before == Column::Done || after != Column::Done)
        return;
    if (m_burst)
        m_burst->play();
    showFinished(title);
    if (openBefore > 0 && m_list->openCount() == 0)
        celebrate();
}

void MainWindow::celebrate() {
    if (m_sound)
        QApplication::beep();
    m_flashTicks = 6;
    m_status->setText("All caught up");
    flashTick();
    m_flashTimer->start();
}

void MainWindow::flashTick() {
    bool on = (m_flashTicks % 2) == 0;
    if (on)
        m_status->setStyleSheet("background: #f5c542; color: #1a1a1a; padding: 4px;");
    else if (night())
        m_status->setStyleSheet("background: #1e1e1e; color: #eeeeee; padding: 4px;");
    else
        m_status->setStyleSheet("");
    m_status->setText("All caught up");
    m_flashTicks--;
    if (m_flashTicks <= 0) {
        m_flashTimer->stop();
        m_status->setStyleSheet("");
        updateStatus();
    }
}

void MainWindow::fillCategories() {
    QString addText = m_addCategory->currentText();
    QString editText = m_categoryEdit->currentText();
    m_addCategory->blockSignals(true);
    m_categoryEdit->blockSignals(true);
    m_addCategory->clear();
    m_categoryEdit->clear();
    for (const TaskCategory& category : m_list->categories()) {
        m_addCategory->addItem(category.name);
        m_categoryEdit->addItem(category.name);
    }
    m_addCategory->addItem("Add category...");
    m_categoryEdit->addItem("Add category...");
    int addIndex = m_addCategory->findText(addText);
    int editIndex = m_categoryEdit->findText(editText);
    m_addCategory->setCurrentIndex(addIndex >= 0 ? addIndex : 0);
    m_categoryEdit->setCurrentIndex(editIndex >= 0 ? editIndex : 0);
    m_addCategory->blockSignals(false);
    m_categoryEdit->blockSignals(false);
}

void MainWindow::askNewCategory(QComboBox* box) {
    bool ok = false;
    QString name = QInputDialog::getText(this, "New category", "Name", QLineEdit::Normal, "", &ok);
    name = name.trimmed();
    if (!ok || name.isEmpty()) {
        box->setCurrentIndex(0);
        return;
    }
    QColor color = QColorDialog::getColor(QColor("#8b5cf6"), this, "Category color");
    if (!color.isValid())
        color = QColor("#8b5cf6");
    m_list->addCategory(name, color.name());
    fillCategories();
    int index = box->findText(name);
    if (index >= 0)
        box->setCurrentIndex(index);
    if (box == m_categoryEdit)
        applyPanel();
}

void MainWindow::pickTask() {
    QString id = m_list->pickForDoing();
    if (id.isEmpty()) {
        m_status->setText("Nothing left in To do");
        return;
    }
    m_selectedId = id;
    loadPanel();
}

void MainWindow::showFinished(const QString& title) {
    if (title.isEmpty())
        return;
    m_toast->setText("You finished " + title);
    m_toast->adjustSize();
    QWidget* page = centralWidget();
    if (page)
        m_toast->move((page->width() - m_toast->width()) / 2, 12);
    m_toast->show();
    m_toast->raise();
    QTimer::singleShot(1700, m_toast, &QWidget::hide);
}

void MainWindow::toggleClock() {
    if (m_clock->isActive()) {
        m_clock->stop();
        m_clockButton->setText(m_onBreak ? "Resume break" : "Resume focus");
        return;
    }
    m_clock->start();
    m_clockButton->setText("Pause");
}

void MainWindow::tickClock() {
    m_secondsLeft--;
    if (m_secondsLeft <= 0) {
        m_onBreak = !m_onBreak;
        m_secondsLeft = m_onBreak ? 5 * 60 : 25 * 60;
        if (m_sound)
            QApplication::beep();
    }
    int minutes = m_secondsLeft / 60;
    int seconds = m_secondsLeft % 60;
    m_clockLabel->setText(QString("%1:%2  %3")
                              .arg(minutes, 2, 10, QChar('0'))
                              .arg(seconds, 2, 10, QChar('0'))
                              .arg(m_onBreak ? "Break" : "Focus"));
}

void MainWindow::addSubtask() {
    if (!m_list->contains(m_selectedId))
        return;
    QString text = m_subInput->text().trimmed();
    if (text.isEmpty())
        return;
    Task task = m_list->taskById(m_selectedId);
    QVector<Subtask> steps = task.subtasks();
    Subtask step;
    step.title = text;
    step.done = false;
    steps.append(step);
    m_subInput->clear();
    m_list->setSubtasks(m_selectedId, steps);
    loadPanel();
}

void MainWindow::saveSubtasks() {
    if (m_loadingPanel || !m_list->contains(m_selectedId))
        return;
    QVector<Subtask> steps;
    for (int i = 0; i < m_subList->count(); i++) {
        QListWidgetItem* item = m_subList->item(i);
        Subtask step;
        step.title = item->text();
        step.done = item->checkState() == Qt::Checked;
        steps.append(step);
    }
    m_list->setSubtasks(m_selectedId, steps);
}
