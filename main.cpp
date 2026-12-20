#include <QApplication>
#include "mainwindow.h"

// The golden rule of Qt logic : never block this main thread with heavy computation.
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    MainWindow w;
    w.show();
    w.resize(380, 260);
    w.setMinimumSize(380, 260); 
    return app.exec();
}
