#include <QApplication>
#include "MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName("GameList");
    QApplication::setApplicationName("GameList");

    MainWindow window;
    window.show();
    return app.exec();
}
