#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <windows.h>

#include "runner.h"

// The test program is its own child: with RUNNER_TEST_CHILD set it logs its argument and exits with 7.
class RunnerTest : public QObject {
    Q_OBJECT
  private slots:
    void output_environment_and_exit_code() {
        QTemporaryDir dir;
        const QString log = dir.filePath("run.log");
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert("RUNNER_TEST_CHILD", "1");
        Runner r;
        QSignalSpy done(&r, &Runner::finished);
        QVERIFY(r.start(QCoreApplication::applicationFilePath(), {"two words"}, env, {}, log));
        QVERIFY(r.running());
        QVERIFY(!r.start("unused", {}, env, {}, log));
        QVERIFY(done.wait());
        QCOMPARE(done[0][0].toUInt(), 7u);
        QVERIFY(!r.running());
        QFile f(log);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), QByteArray("two words"));
    }

    void missing_program() {
        QTemporaryDir dir;
        Runner r;
        QVERIFY(!r.start(dir.filePath("none.exe"), {}, QProcessEnvironment::systemEnvironment(), {},
                         dir.filePath("run.log")));
        QVERIFY(!r.running());
    }
};

int main(int argc, char** argv) {
    if (qEnvironmentVariableIsSet("RUNNER_TEST_CHILD")) {
        fputs(argc > 1 ? argv[1] : "", stderr);
        Sleep(300); // long enough for the parent to open it
        return 7;
    }
    QCoreApplication app(argc, argv);
    RunnerTest t;
    return QTest::qExec(&t, argc, argv);
}

#include "runner_test.moc"
