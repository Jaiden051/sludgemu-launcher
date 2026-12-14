#include <QDir>
#include <QGuiApplication>
#include <QLockFile>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>

#include <windows.h>

int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);

    // Two launchers would overwrite each other's settings.
    const QString data_dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(data_dir);
    QLockFile lock(data_dir + "/launcher.lock");
    lock.setStaleLockTime(0); // stale only when its process is gone, however long it has been open
    if (!lock.tryLock() && lock.error() == QLockFile::LockFailedError) {
        MessageBoxW(nullptr, L"The launcher is already open.", L"sludgemu launcher",
                    MB_OK | MB_ICONINFORMATION);
        return 1;
    }

    QQuickStyle::setStyle("Basic");
    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); },
        Qt::QueuedConnection);
    engine.loadFromModule("SludgemuLauncher", "Main");
    return app.exec();
}
