#include "MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Denoise RF Signal"));
    QApplication::setOrganizationName(QStringLiteral("Denoise RF Signal"));

    MainWindow window;
    window.resize(560, 300);
    window.show();

    return app.exec();
}
