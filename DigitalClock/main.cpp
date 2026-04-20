#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);   // Manages the event loop
    MainWindow   w;
    w.show();
    return app.exec();              // Blocks here, processing events
}
