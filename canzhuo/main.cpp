#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    a.setApplicationName(QObject::tr("Qt演示程序"));
    a.setApplicationVersion("1.0");
    a.setOrganizationName(QObject::tr("演示组织"));

    MainWindow w;

#ifdef Q_OS_ANDROID
    w.showMaximized();
#else
    w.show();
#endif

    return a.exec();
}
