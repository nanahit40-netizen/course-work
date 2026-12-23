#ifndef QUOTES_H
#define QUOTES_H

#include <QDialog>

class QLabel;
class QWidget;
class QShowEvent;
class QResizeEvent;

class QuoteWindow : public QDialog {
    Q_OBJECT

public:
    explicit QuoteWindow(QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    QWidget* m_field;
    QWidget* m_content;
    QLabel* m_quote;
    bool m_played;
};

#endif
