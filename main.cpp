#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    // Resolve ambiguous legacy saves before the cards read their initial crown state.
    if (!MainWindow::migrateLegacyProgress())
        return 0;
    MainWindow w;
    w.show();
    return a.exec();
}
