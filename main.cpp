#include "mainwindow.h"
#include "quotes.h"

#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName("Todo");
    QApplication::setApplicationName("TodoList");

    MainWindow window;
    QuoteWindow quote;
    quote.exec();
    window.show();

    return app.exec();
}
