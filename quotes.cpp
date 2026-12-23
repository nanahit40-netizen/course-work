#include "quotes.h"

#include <QEasingCurve>
#include <QGraphicsOpacityEffect>
#include <QGuiApplication>
#include <QLabel>
#include <QPainter>
#include <QPauseAnimation>
#include <QPropertyAnimation>
#include <QProcess>
#include <QPushButton>
#include <QSettings>
#include <QRandomGenerator>
#include <QResizeEvent>
#include <QScreen>
#include <QSequentialAnimationGroup>
#include <QShowEvent>
#include <QTimer>
#include <QVBoxLayout>
#include <QVector>

namespace {

QString randomQuote() {
    static const char* lines[] = {
        "Start small. A finished task beats a perfect plan.",
        "You do not need more time. You need the next step.",
        "One clear task is enough to begin.",
        "Show up. The mood often follows the work.",
        "Done today is kinder than perfect someday.",
        "Pick one thing and give it your full attention.",
        "Progress is quiet. Keep going anyway.",
        "Your future self is hoping you start now.",
        "A short focused hour can change the day.",
        "Courage is doing the next small thing.",
        "Leave it better than you found it.",
        "You are allowed to begin again this morning.",
        "Steady work beats a sudden burst.",
        "Make it easy to start, then keep going.",
        "The list gets shorter only when you begin.",
        "Be proud of the task you finish, not only the one you plan.",
        "Today is a good day to keep a promise to yourself.",
        "Small wins stack up faster than you think.",
        "Choose the important thing and let the rest wait.",
        "You have done hard things before. This one fits too.",
        "Finish one line on the list. Then choose the next.",
        "Begin before you feel ready.",
        "A task written down is a task you can finish.",
        "Five quiet minutes can open the whole day.",
        "Put the hard thing where you can see it.",
        "You only need to do the first minute.",
        "Rest is part of the work. Then return.",
        "Clear the small task and the big one looks closer.",
        "Stay with this one until it is done.",
        "Tomorrow's list starts with what you finish now.",
        "Open the list. Touch one task. Continue.",
        "Attention is the tool. Use it on one thing.",
        "Good work is often ordinary work repeated.",
        "Write it down so your mind can let it go.",
        "The next step is enough. Take that one.",
        "Keep the promise that fits inside today.",
        "Move one task forward and the day changes.",
        "You can start messy and still finish clean.",
        "What you complete today stays completed.",
        "Give this hour a single job."
    };
    int count = int(sizeof(lines) / sizeof(lines[0]));
    int index = QRandomGenerator::global()->bounded(count);
    return QString::fromUtf8(lines[index]);
}

class SoftField : public QWidget {
public:
    explicit SoftField(QWidget* parent) : QWidget(parent) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        for (int i = 0; i < 16; i++) {
            Bubble b;
            b.x = QRandomGenerator::global()->generateDouble();
            b.y = QRandomGenerator::global()->generateDouble();
            b.r = 36 + QRandomGenerator::global()->bounded(110);
            b.speed = 0.0015 + QRandomGenerator::global()->generateDouble() * 0.004;
            int hue = 330 + QRandomGenerator::global()->bounded(36);
            b.color = QColor::fromHsv(hue, 70 + QRandomGenerator::global()->bounded(40), 255, 55);
            m_bubbles.append(b);
        }
        connect(&m_timer, &QTimer::timeout, this, [this]() {
            for (Bubble& b : m_bubbles) {
                b.y -= b.speed;
                b.x += b.speed * 0.15;
                if (b.y < -0.25)
                    b.y = 1.15;
                if (b.x > 1.2)
                    b.x = -0.2;
            }
            update();
        });
        m_timer.start(30);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(), QColor("#fff5f8"));
        painter.setPen(Qt::NoPen);
        for (const Bubble& b : m_bubbles) {
            painter.setBrush(b.color);
            painter.drawEllipse(QPointF(b.x * width(), b.y * height()), b.r, b.r);
        }
    }

private:
    struct Bubble {
        double x;
        double y;
        double r;
        double speed;
        QColor color;
    };
    QVector<Bubble> m_bubbles;
    QTimer m_timer;
};

void fadeIn(QWidget* widget, int pauseMs) {
    auto* effect = new QGraphicsOpacityEffect(widget);
    effect->setOpacity(0);
    widget->setGraphicsEffect(effect);

    auto* pause = new QPauseAnimation(pauseMs, widget);
    auto* fade = new QPropertyAnimation(effect, "opacity", widget);
    fade->setDuration(900);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->setEasingCurve(QEasingCurve::OutCubic);

    auto* group = new QSequentialAnimationGroup(widget);
    group->addAnimation(pause);
    group->addAnimation(fade);
    group->start(QAbstractAnimation::DeleteWhenStopped);
}

}

QuoteWindow::QuoteWindow(QWidget* parent) : QDialog(parent) {
    m_played = false;
    setWindowTitle("To do");
    setModal(true);

    m_field = new SoftField(this);
    m_content = new QWidget(this);
    m_content->setAttribute(Qt::WA_TranslucentBackground);

    auto* title = new QLabel("A note before you start", m_content);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 22px; color: #9d174d; font-weight: bold; background: transparent;");

    m_quote = new QLabel(randomQuote(), m_content);
    m_quote->setWordWrap(true);
    m_quote->setAlignment(Qt::AlignCenter);
    m_quote->setStyleSheet("font-size: 44px; color: #3f1d2e; background: transparent;");

    auto* start = new QPushButton("Open my list", m_content);
    start->setStyleSheet(
        "QPushButton { background: #db2777; color: white; border: none; "
        "border-radius: 8px; padding: 14px 28px; font-size: 18px; font-weight: bold; }"
        "QPushButton:hover { background: #be185d; }");
    start->setDefault(true);
    start->setCursor(Qt::PointingHandCursor);

    auto* layout = new QVBoxLayout(m_content);
    layout->setContentsMargins(80, 40, 80, 40);
    layout->addStretch();
    layout->addWidget(title);
    layout->addSpacing(24);
    layout->addWidget(m_quote);
    layout->addSpacing(36);
    layout->addWidget(start, 0, Qt::AlignHCenter);
    layout->addStretch();

    connect(start, &QPushButton::clicked, this, &QDialog::accept);
    m_field->lower();
}

void QuoteWindow::resizeEvent(QResizeEvent* event) {
    QDialog::resizeEvent(event);
    m_field->setGeometry(rect());
    m_content->setGeometry(rect());
    m_content->raise();
}

void QuoteWindow::showEvent(QShowEvent* event) {
    QDialog::showEvent(event);
    QScreen* screen = this->screen();
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    QRect area = screen->availableGeometry();
    int w = int(area.width() * 0.9);
    int h = int(area.height() * 0.86);
    setGeometry(area.x() + (area.width() - w) / 2, area.y() + (area.height() - h) / 2, w, h);

    if (m_played)
        return;
    m_played = true;

    setWindowOpacity(0);
    auto* windowFade = new QPropertyAnimation(this, "windowOpacity", this);
    windowFade->setDuration(700);
    windowFade->setStartValue(0.0);
    windowFade->setEndValue(1.0);
    windowFade->setEasingCurve(QEasingCurve::OutCubic);
    windowFade->start(QAbstractAnimation::DeleteWhenStopped);

    fadeIn(m_content, 180);

    auto* slide = new QVariantAnimation(this);
    slide->setStartValue(70);
    slide->setEndValue(0);
    slide->setDuration(1100);
    slide->setEasingCurve(QEasingCurve::OutCubic);
    connect(slide, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        m_quote->setContentsMargins(0, value.toInt(), 0, 0);
    });
    slide->start(QAbstractAnimation::DeleteWhenStopped);

    if (QSettings().value("sound", true).toBool())
        QProcess::startDetached("say", {m_quote->text()});
}
