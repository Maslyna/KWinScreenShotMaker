#include <QApplication>

#include "KWinScreenShot2Backend.h"

int main(int argc, char *argv[])
{
    QApplication::setApplicationName("ScreenMaker");
    QApplication app(argc, argv);

    KWinScreenShot2Backend backend;
    QObject::connect(&backend, &AScreenShotBackend::captured, [&](const QImage &img) {
        img.save("screenshot.png");
        qDebug() << "saved";
        app.quit();
    });
    QObject::connect(&backend, &AScreenShotBackend::captureFailed, [&](const QString &reason) {
        qWarning() << "capture failed:" << reason;
        app.quit();
    });

    backend.capture();
    return app.exec();
}
