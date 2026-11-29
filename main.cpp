#include <QApplication>
#include <QCoreApplication>
#include <QDebug>

#include "mainwindow.h"
#include "platformsupport.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    applyApplicationTheme(app);

    // Организация и имя приложения определяют стандартные каталоги
    // QStandardPaths (Windows: %APPDATA%\SKFU\CrossPlatform, Linux:
    // ~/.local/share/SKFU/CrossPlatform).
    QCoreApplication::setOrganizationName(QStringLiteral("SKFU"));
    QCoreApplication::setApplicationName(QStringLiteral("CrossPlatform"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0.0"));

    MainWindow window;
    window.show();

    qDebug().noquote() << "[MAIN] приложение запущено, работает цикл событий QApplication::exec()";
    return app.exec();
}
