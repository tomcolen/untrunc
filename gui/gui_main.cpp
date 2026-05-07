#include <QApplication>
#include <QIcon>
#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("Untrunc");
    app.setApplicationDisplayName("Untrunc — MP4 Repair Tool");
    app.setApplicationVersion("1.0");
    app.setOrganizationName("Untrunc");

    MainWindow w;
    w.show();

    return app.exec();
}
