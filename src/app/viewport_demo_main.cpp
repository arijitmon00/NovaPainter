#include "../ui/main_window.h"

#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Nova Painter"));
    app.setOrganizationName(QStringLiteral("Nova Painter"));
    nova::ui::MainWindow window;
    window.show();
    return app.exec();
}
