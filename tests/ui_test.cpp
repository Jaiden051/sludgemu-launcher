#include <QDir>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <windows.h>

#include "launcher.h"

// Clicks and types through the real pages. The test program stands in for sludgemu, see main().
class UiTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    QQmlApplicationEngine engine_;
    QQuickWindow* window_ = nullptr;
    Launcher* launcher_ = nullptr;

    // The first visible item under `parent` whose property has this value.
    static QQuickItem* find(QQuickItem* parent, const char* property, const QString& value) {
        for (QQuickItem* item : parent->childItems()) {
            if (!item->isVisible())
                continue;
            if (item->property(property).toString() == value && item->isEnabled() && item->activeFocusOnTab())
                return item;
            if (QQuickItem* found = find(item, property, value))
                return found;
        }
        return nullptr;
    }
    QQuickItem* find(const char* property, const QString& value) {
        return find(window_->contentItem(), property, value);
    }
    // Whether a text with this in it is on the page, be it something to click or not.
    static bool shows(QQuickItem* parent, const QString& text) {
        for (QQuickItem* item : parent->childItems()) {
            if (item->isVisible() && (item->property("text").toString().contains(text) || shows(item, text)))
                return true;
        }
        return false;
    }
    bool click(const char* property, const QString& value) {
        if (!QTest::qWaitFor([&] { return find(property, value) != nullptr; }))
            return false;
        window_->grabWindow(); // lays the page out, so that the item is where it will be
        QQuickItem* item = find(property, value);
        QTest::mouseClick(window_, Qt::LeftButton, {}, item->mapToScene({12, item->height() / 2}).toPoint());
        return true;
    }
    void type(const QString& text) {
        QTest::keyClick(window_, Qt::Key_A, Qt::ControlModifier);
        for (QChar c : text)
            QTest::keyClick(window_, c.toLatin1());
    }
    QVariantMap profile() {
        return launcher_->profiles()->get(launcher_->profiles()->find(launcher_->profile_id()));
    }

  private slots:
    void initTestCase() {
        QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).removeRecursively();
        QQuickStyle::setStyle("Basic");
        engine_.loadFromModule("SludgemuLauncher", "Main");
        QCOMPARE(engine_.rootObjects().size(), 1);
        window_ = qobject_cast<QQuickWindow*>(engine_.rootObjects().first());
        launcher_ = engine_.singletonInstance<Launcher*>("SludgemuLauncher", "Launcher");
        QVERIFY(window_ && launcher_);
        window_->resize(1280, 1000); // everything in view
        QVERIFY(QTest::qWaitForWindowExposed(window_));
    }
    void cleanupTestCase() {
        QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).removeRecursively();
    }

    void first_run() {
        QVERIFY(find("text", "Choose sludgemu.exe"));
        QVERIFY(find("text", "Add game folder"));
        QVERIFY(!find("text", "▶ Play"));
        const auto focused = [this] { return window_->activeFocusItem()->property("text").toString(); };
        QCOMPARE(focused(), "Choose sludgemu.exe");
        QFile title(dir_.filePath("title.exe"));
        QVERIFY(title.open(QIODevice::WriteOnly));
        launcher_->addBuild(QUrl::fromLocalFile(QCoreApplication::applicationFilePath()));
        QTRY_COMPARE(focused(), "Add game folder");
        launcher_->addGame(QUrl::fromLocalFile(title.fileName()));
        QTRY_VERIFY(find("text", "▶ Play"));
        QVERIFY(!find("text", "Choose sludgemu.exe"));
        QCOMPARE(focused(), "▶ Play");
    }

    // Everything can be reached with Tab, in a window too small to show it all at once.
    void tab_through() {
        const QSize size = window_->size();
        window_->resize(window_->minimumSize());
        window_->grabWindow();
        QQuickItem* const first = window_->activeFocusItem();
        QCOMPARE(first->property("text").toString(), "▶ Play");
        QStringList unseen;
        int stops = 0;
        do {
            QTest::keyClick(window_, Qt::Key_Tab);
            window_->grabWindow();
            QQuickItem* const item = window_->activeFocusItem();
            QVERIFY(item && item != window_->contentItem());
            const QRectF at = item->mapRectToScene({0, 0, item->width(), item->height()});
            if (!QRectF(QPointF(), window_->size()).contains(at))
                unseen += item->property("text").toString() + " " + QDebug::toString(at);
        } while (window_->activeFocusItem() != first && ++stops < 100);
        window_->resize(size);
        QVERIFY2(unseen.isEmpty(), qPrintable(unseen.join(", ")));
        QVERIFY(stops > 20 && stops < 100);
    }

    void edit_profile() {
        QVERIFY(click("text", "New"));
        QCOMPARE(profile()["name"].toString(), "New profile");
        QVERIFY(click("text", "New profile")); // its name field
        type("Mine");
        QVERIFY(click("text", "Log the frame rate"));
        QCOMPARE(profile()["name"].toString(), "Mine"); // leaving the field saved it
        QCOMPARE(profile()["options"].toMap(), (QVariantMap{{"--frame-stats", true}}));
        QVERIFY(click("placeholderText", "--dump-threads-after=30"));
        type("--one");
        QTest::keyClick(window_, Qt::Key_Return);
        QCOMPARE(profile()["extraArgs"].toString(), "--one");
        QVERIFY(launcher_->command_line().contains("'--frame-stats' '--one'"));
    }

    void edit_variables() {
        QVERIFY(click("text", "Add variable"));
        QVERIFY(click("text", "Other…"));
        QVERIFY(click("placeholderText", "Name"));
        type("UI_TEST_CHILD");
        QTest::keyClick(window_, Qt::Key_Tab); // the value, not lost to the list being rebuilt
        type("7");
        QTest::keyClick(window_, Qt::Key_Return);
        const QVariantMap variable = profile()["env"].toList().value(0).toMap();
        QCOMPARE(variable["name"].toString(), "UI_TEST_CHILD");
        QCOMPARE(variable["value"].toString(), "7");
        QVERIFY(variable["enabled"].toBool());
    }

    void play() {
        QVERIFY(click("text", "▶ Play"));
        QVERIFY(launcher_->running());
        QTest::keyClick(window_, Qt::Key_Tab); // still somewhere to go on from
        QVERIFY(window_->activeFocusItem() && window_->activeFocusItem()->activeFocusOnTab());
        QTRY_VERIFY(!launcher_->running());
        QCOMPARE(launcher_->games()->get(0)["lastRun"].toMap()["exitCode"].toInt(), 7);
    }

    void logs() {
        QVERIFY(click("text", "Logs"));
        QTRY_COMPARE(launcher_->logs().size(), 1);
        QTRY_VERIFY(shows(window_->contentItem(), "stand-in for sludgemu"));
        QTest::qWait(500); // the page slides in
        QVERIFY(click("displayText", "Everything"));
        QTRY_VERIFY(shows(window_->contentItem(), "Errors"));
        QTest::keyClick(window_, Qt::Key_Escape); // closes the list only
        QTRY_VERIFY(!shows(window_->contentItem(), "Errors"));
        QVERIFY(find("displayText", "Everything"));
        QTest::keyClick(window_, Qt::Key_Escape);
        QTRY_VERIFY(find("text", "▶ Play"));
        QTest::qWait(500); // the page slides back
    }

    void purge_shader_cache() {
        launcher_->set_data_root(dir_.path());
        QDir data(launcher_->title_dir());
        QCOMPARE(data.dirName(), "unknown"); // a bare executable has no title id
        QVERIFY(data.mkpath("shader_cache/code") && data.mkpath("saves"));
        QVERIFY(click("text", "Purge shader cache"));
        QVERIFY(click("text", "Cancel"));
        QVERIFY(data.exists("shader_cache"));
        QTRY_VERIFY(!find("text", "Cancel"));
        QVERIFY(click("text", "Purge shader cache"));
        QVERIFY(click("text", "Yes"));
        QTRY_VERIFY(!data.exists("shader_cache"));
        QVERIFY(data.exists("saves"));
        QVERIFY(click("text", "OK"));
        QTRY_VERIFY(!find("text", "OK"));
    }

    void switch_and_delete_profile() {
        const QString mine = launcher_->profile_id();
        launcher_->set_profile_id("p-debug");
        QTRY_VERIFY(find("text", "Debug / Logging"));
        QVERIFY(!find("text", "UI_TEST_CHILD"));
        launcher_->set_profile_id(mine);
        QVERIFY(click("text", "Delete"));
        QVERIFY(click("text", "Yes"));
        QTRY_COMPARE(launcher_->profiles()->count(), 2);
        QTRY_VERIFY(!find("text", "Yes"));
        QVERIFY(launcher_->profile_id() != mine);
    }

    void settings() {
        QVERIFY(click("text", "Settings"));
        QTRY_VERIFY(find("text", "Add build"));
        QTest::qWait(500); // the page slides in
        const QColor normal = window_->grabWindow().pixelColor(2, 2);
        QVERIFY(click("text", "AMOLED black theme"));
        QVERIFY(normal != Qt::black);
        QCOMPARE(window_->grabWindow().pixelColor(2, 2), QColor(Qt::black));
        QVERIFY(Launcher().amoled()); // saved
        QVERIFY(click("text", "Remove"));
        QCOMPARE(launcher_->builds()->count(), 0);
        QTest::keyClick(window_, Qt::Key_Escape);
        QTRY_VERIFY(find("text", "Choose sludgemu.exe"));
    }
};

int main(int argc, char** argv) {
    if (const int code = qEnvironmentVariableIntValue("UI_TEST_CHILD")) {
        fputs("[  0.1] [1] I main     stand-in for sludgemu\n", stderr);
        fflush(stderr);
        Sleep(300); // long enough for the parent to open it
        return code;
    }
    QStandardPaths::setTestModeEnabled(true); // a folder of its own for the settings
    QGuiApplication app(argc, argv);
    UiTest t;
    return QTest::qExec(&t, argc, argv);
}

#include "ui_test.moc"
