#include <QApplication>
#include <QIcon>

#include "mainwindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName("SubMaker");
    QApplication::setApplicationName("SubMaker");
    QApplication::setDesktopFileName("submaker");   // matches submaker.desktop (taskbar icon on Linux)

    QIcon icon;
    for (int s : {16, 32, 48, 64, 128, 256, 512}) icon.addFile(QString(":/icons/submaker-%1.png").arg(s), QSize(s, s));
    QApplication::setWindowIcon(icon);

    MainWindow w;
    QStringList files;
    for (int i = 1; i < argc; ++i) files << QString::fromLocal8Bit(argv[i]);
    w.addFiles(files);  // e.g. ./submaker ../videos/*.avi
    w.show();
    return app.exec();
}
