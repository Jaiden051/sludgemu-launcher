#include <QTemporaryDir>
#include <QTest>

#include "log_model.h"

class LogModelTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;

    static QStringList texts(const LogModel& log) {
        QStringList list;
        for (int i = 0; i < log.count(); i++)
            list += log.data(log.index(i), Qt::UserRole).toString();
        return list;
    }

  private slots:
    void filter_and_follow() {
        QFile file(dir_.filePath("a.log"));
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Unbuffered));
        const QByteArray info = "[  0.000361] [17548] I main     starting [x] [ 1] E";
        const QByteArray error = "[  1.000000] [  548] E main     Path does not exist:";
        file.write(info + "\r\n" + error + "\n  C:\\missing\n[ 2.0] [1] W gp");

        LogModel log;
        log.set_path(file.fileName());
        QCOMPARE(texts(log), (QStringList{info, error, "  C:\\missing"})); // not the line still being written
        log.set_min_level(4);
        QCOMPARE(texts(log), (QStringList{error, "  C:\\missing"})); // which goes on from the error

        log.set_min_level(3);
        file.write("u      slow\n[  3.0] [1] D gpu      detail\n");
        QTRY_COMPARE(log.count(), 3);
        QCOMPARE(texts(log).last(), "[ 2.0] [1] W gpu      slow");
        log.set_search("SLOW");
        QCOMPARE(log.count(), 1);
        log.set_search("");
        log.set_min_level(0);
        QCOMPARE(log.count(), 5);

        log.set_path("");
        QCOMPARE(log.count(), 0);
        log.set_path(dir_.filePath("missing.log"));
        QCOMPARE(log.count(), 0);
    }

    void long_logs_keep_the_newest() {
        QFile file(dir_.filePath("b.log"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        const int lines = LogModel::k_max_lines * 2;
        for (int i = 1; i <= lines; i++)
            file.write("[  0.1] [1] I main     line " + QByteArray::number(i) + "\n");
        file.close();
        LogModel log;
        log.set_path(file.fileName());
        QVERIFY(log.count() <= LogModel::k_max_lines);
        QVERIFY(texts(log).last().endsWith(" " + QString::number(lines)));
    }
};

QTEST_GUILESS_MAIN(LogModelTest)
#include "log_model_test.moc"
