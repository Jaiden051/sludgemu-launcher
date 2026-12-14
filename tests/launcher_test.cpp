#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <windows.h>

#include "launcher.h"
#include "title_config.h"

static void write(const QString& path, const QByteArray& text) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(text);
}

static QByteArray read(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

// The test program stands in for sludgemu: with LAUNCHER_TEST_CHILD set it logs its argument and exits
// as a crash would.
class LauncherTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    const QString data_ = [] {
        QStandardPaths::setTestModeEnabled(true); // a folder of its own for the settings
        return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    }();
    const QString game_ = dir_.filePath("My Game");
    const QUrl exe_ = QUrl::fromLocalFile(QCoreApplication::applicationFilePath());

  private slots:
    void init() {
        QDir(data_).removeRecursively();
        write(game_ + "/MicrosoftGame.Config",
              "\xEF\xBB\xBF<?xml version=\"1.0\" encoding=\"utf-8\"?><Game><Identity Version=\"1.2.3.4\"/>"
              "<TitleId>1234ABCD</TitleId><StoreId>9ABC</StoreId><ShellVisuals "
              "DefaultDisplayName=\"ms-resource:Name\" "
              "PublisherDisplayName=\"A Studio\" "
              "SplashScreenImage=\"splash.png\"/><ExecutableList>"
              "<Executable Name=\"title.exe\"/><Executable Name=\"other.exe\"/></ExecutableList></Game>");
        write(game_ + "/title.exe", "");
        write(game_ + "/splash.png", "");
    }
    void cleanupTestCase() { QDir(data_).removeRecursively(); }

    void title_config() {
        TitleConfig t = title_config_read(game_);
        QCOMPARE(t.problem, QString());
        QCOMPARE(t.path, game_);
        QCOMPARE(t.name, "My Game"); // the resource reference isn't a name
        QCOMPARE(t.title_id, "1234ABCD");
        QCOMPARE(t.version, "1.2.3.4");
        QCOMPARE(t.publisher, "A Studio");
        QCOMPARE(t.store_id, "9ABC");
        QCOMPARE(t.executable, game_ + "/title.exe");
        QCOMPARE(t.splash, game_ + "/splash.png");
        QCOMPARE(title_config_read(game_ + "/MicrosoftGame.Config").path, game_);
        QCOMPARE(title_config_read(game_ + "/other.exe").problem.isEmpty(), false);
        QCOMPARE(title_config_read(game_ + "/title.exe").path, game_ + "/title.exe");
        QFile::remove(game_ + "/title.exe");
        QVERIFY(title_config_read(game_).problem.contains("title.exe"));
        QVERIFY(!title_config_read(dir_.path()).problem.isEmpty()); // no config
    }

    void lists_are_saved() {
        const QString other = dir_.filePath("Other");
        write(other + "/other.exe", "");
        QString id, build;
        {
            Launcher l;
            l.addGame(QUrl::fromLocalFile(game_));
            id = l.game_id();
            l.addGame(QUrl::fromLocalFile(other + "/other.exe"));
            QVERIFY(l.game_id() != id);
            l.addGame(QUrl::fromLocalFile(game_ + "/MicrosoftGame.Config")); // the first one again
            QCOMPARE(l.games()->count(), 2);
            QCOMPARE(l.game_id(), id);
            l.addBuild(exe_);
            build = l.build_id();
            QVERIFY(!build.isEmpty());
        }
        QVERIFY(!read(data_ + "/config.json").contains("problem"));
        Launcher l;
        QCOMPARE(l.game_id(), id);
        QCOMPARE(l.build_id(), build);
        QCOMPARE(l.games()->get(0)["version"].toString(), "1.2.3.4");
        l.removeGame(id);
        QCOMPARE(l.game_id(), l.games()->get(0)["id"].toString()); // the one left
        l.removeGame(l.game_id());
        l.removeBuild(build);
        QCOMPARE(l.game_id(), QString());
        QCOMPARE(l.build_id(), QString());
    }

    void profiles() {
        QString copy;
        {
            Launcher l;
            QCOMPARE(l.profiles()->count(), 2); // the starters
            const QString first = l.profile_id();
            l.editProfile(first, "extraArgs", "--one");
            l.editProfile(first, "name", " ");
            QCOMPARE(l.profiles()->get(0)["name"].toString(), "Default");
            l.addProfile(first);
            copy = l.profile_id();
            QVERIFY(copy != first);
            l.editProfile(copy, "extraArgs", "--two");
            QCOMPARE(l.profiles()->get(0)["extraArgs"].toString(), "--one");
            QVERIFY(l.command_line().contains("--two"));
        }
        Launcher l;
        QCOMPARE(l.profile_id(), copy);
        QCOMPARE(l.profiles()->get(2)["extraArgs"].toString(), "--two");
        while (l.profiles()->count() > 1)
            l.removeProfile(l.profile_id());
        l.removeProfile(l.profile_id());
        QCOMPARE(l.profiles()->count(), 1);
        QVERIFY(l.profiles()->find(l.profile_id()) >= 0);
    }

    void unreadable_config_is_kept() {
        const QByteArray texts[] = {"{ \"games\": [", "[]", "{ \"schemaVersion\": 99 }"};
        for (const QByteArray& text : texts) {
            write(data_ + "/config.json", text);
            Launcher l;
            QVERIFY(!l.load_error().isEmpty());
            l.addGame(QUrl::fromLocalFile(game_));
            QCOMPARE(read(data_ + "/config.json"), text);
        }
    }

    void unknown_keys_are_kept() {
        write(data_ + "/config.json",
              "{\"schemaVersion\":1,\"later\":5,\"settings\":{\"a\":1},\"games\":[],"
              "\"builds\":[{\"id\":\"b\",\"name\":\"B\",\"exe\":\"C:/b.exe\",\"c\":2}]}");
        Launcher().renameBuild("b", "New");
        const auto config = QJsonDocument::fromJson(read(data_ + "/config.json")).object();
        QCOMPARE(config["later"].toInt(), 5);
        QCOMPARE(config["settings"]["a"].toInt(), 1);
        QCOMPARE(config["builds"][0]["c"].toInt(), 2);
        QCOMPARE(config["builds"][0]["name"].toString(), "New");
    }

    void play() {
        qputenv("LAUNCHER_TEST_CHILD", "1");
        Launcher l;
        QSignalSpy changed(&l, &Launcher::running_changed);
        l.addGame(QUrl::fromLocalFile(game_));
        l.play();
        QVERIFY(!l.running()); // no build yet
        l.addBuild(exe_);

        const QString id = l.game_id();
        const QDir logs(data_ + "/logs/" + id);
        for (int i = 10; i < 22; i++)
            write(logs.filePath(QString("200001%1-000000-000.log").arg(i)), "");
        l.editProfile(l.profile_id(), "extraArgs", "stray");
        l.play();
        QVERIFY(!l.running()); // the profile has a problem
        l.editProfile(l.profile_id(), "extraArgs", "");
        l.play();
        QVERIFY(l.running());
        l.removeGame(id);
        l.addGame(QUrl::fromLocalFile(game_ + "/title.exe"));
        QCOMPARE(l.games()->count(), 2);
        QCOMPARE(l.game_id(), id); // neither removed nor switched away from while it runs
        QTRY_COMPARE(changed.size(), 2);
        QVERIFY(!l.running());
        QCOMPARE(l.games()->get(0)["lastRun"].toMap()["exitCode"].toLongLong(), 0xC0000005ll);

        const QStringList files = logs.entryList(QDir::Files, QDir::Name);
        QCOMPARE(files.size(), 10);
        QCOMPARE(files[0], "20000113-000000-000.log");
        QCOMPARE(read(logs.filePath(files.last())), QDir::toNativeSeparators(game_).toUtf8());
    }
};

int main(int argc, char** argv) {
    if (qEnvironmentVariableIsSet("LAUNCHER_TEST_CHILD")) {
        fputs(argc > 1 ? argv[1] : "", stderr);
        fflush(stderr);
        Sleep(300); // long enough for the parent to open it
        TerminateProcess(GetCurrentProcess(), 0xC0000005);
    }
    QCoreApplication app(argc, argv);
    LauncherTest t;
    return QTest::qExec(&t, argc, argv);
}

#include "launcher_test.moc"
