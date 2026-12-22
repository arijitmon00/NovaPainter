#include "main_window.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Nova Painter");
    QApplication::setOrganizationName("Nova Painter");
    QApplication::setApplicationVersion("0.1.0");

    MainWindow window;
    window.show();
    return app.exec();
}
