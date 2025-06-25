#include "mainwindow.h"
//#include "utils.h"
#include <QApplication>
#include <QFile>
#include <QTextStream>
#include <QString>
#include <QSettings>
#include <qmainwindow.h>

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);

//    QSettings::setDefaultFormat(QSettings::IniFormat);

//    QCoreApplication::setOrganizationName("AldoMusic");
//    QCoreApplication::setApplicationName("QPlayerV008");

 // Forces INI on all platforms

/*    QFile file(resolveAssetPath("assets/styles/QPV8-style.qss"));
    if (file.open(QFile::ReadOnly | QFile::Text)) {
        QTextStream stream(&file);
        QString styleSheet = stream.readAll();
        a.setStyleSheet(styleSheet);
    } else {
        qDebug() << "Failed to open QPV8-style.qss";
    }  */

    MainWindow w;
    w.show();
    return a.exec();
}
