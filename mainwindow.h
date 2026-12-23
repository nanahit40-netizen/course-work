#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "todolist.h"

#include <QListWidget>
#include <QMainWindow>

class TaskList;
class QListWidgetItem;

class QLineEdit;
class QLabel;
class QComboBox;
class QPushButton;
class QProgressBar;
class QCheckBox;
class QDateEdit;
class QTextEdit;
class QGroupBox;
class QTimer;
class DoneBurst;
class StreakPlant;
class WeekChart;
class QDragEnterEvent;
class QDragMoveEvent;
class QDropEvent;
class QKeyEvent;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void addCurrentTask();
    void refresh();
    void onItemChanged(QListWidgetItem* item);
    void onCurrentChanged(QListWidgetItem* current, QListWidgetItem* previous);
    void onDropped(const QString& id, int column, int row);
    void toggleTask(const QString& id);
    void removeTask(const QString& id);
    void onUndo();
    void applyPanel();
    void celebrate();
    void flashTick();
    void noteCompleted(Column before, Column after, int openBefore, const QString& title);
    void pickTask();
    void askNewCategory(QComboBox* box);
    void toggleClock();
    void tickClock();
    void addSubtask();
    void saveSubtasks();

private:
    void buildInterface();
    void applyTheme();
    void loadPanel();
    void updateStatus();
    void fillCategories();
    void showFinished(const QString& title);
    bool night() const;
    bool taskVisible(const Task& task) const;
    TaskList* listFor(int column) const;
    void fillList(TaskList* list, Column column, bool firstOnly);
    QIcon categoryDot(const QString& category) const;
    QString duePhrase(const Task& task) const;

    TodoList* m_list;
    QLineEdit* m_input;
    QComboBox* m_addPriority;
    QComboBox* m_addCategory;
    QLineEdit* m_search;
    QComboBox* m_filter;
    QPushButton* m_focus;
    QComboBox* m_themeBox;
    QCheckBox* m_soundBox;
    QPushButton* m_pickButton;
    QPushButton* m_undoButton;
    QProgressBar* m_progress;
    QLabel* m_streak;
    StreakPlant* m_plant;
    WeekChart* m_chart;
    QLabel* m_clockLabel;
    QPushButton* m_clockButton;
    QLabel* m_doingLabel;
    QGroupBox* m_todoBox;
    QGroupBox* m_doingBox;
    QGroupBox* m_doneBox;
    TaskList* m_todo;
    TaskList* m_doing;
    TaskList* m_done;
    QLineEdit* m_titleEdit;
    QComboBox* m_priorityEdit;
    QComboBox* m_categoryEdit;
    QComboBox* m_columnEdit;
    QComboBox* m_repeatBox;
    QCheckBox* m_useDue;
    QDateEdit* m_dueEdit;
    QListWidget* m_subList;
    QLineEdit* m_subInput;
    QTextEdit* m_notes;
    QLabel* m_status;
    QLabel* m_toast;
    QTimer* m_flashTimer;
    QTimer* m_clock;
    DoneBurst* m_burst;

    QString m_selectedId;
    int m_theme;
    bool m_sound;
    bool m_loadingPanel;
    bool m_refreshing;
    int m_flashTicks;
    int m_secondsLeft;
    bool m_onBreak;
};

#endif
