#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    MainWindow w;
    if (argc > 1)                    // 支援 ImageEditorV1.exe <影像檔>
        w.loadImage(QString::fromLocal8Bit(argv[1]));
    w.show();
    return app.exec();
}
