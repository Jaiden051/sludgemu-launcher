#include <QDir>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>
#include <QThreadPool>

#include "title_data.h"

static void write(const QString& path) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write("x");
}

static bool make_junction(const QString& link, const QString& target) {
    return QProcess::execute("cmd", {"/c", "mklink", "/J", QDir::toNativeSeparators(link),
                                     QDir::toNativeSeparators(target)}) == 0;
}

class TitleDataTest : public QObject {
    Q_OBJECT
    QScopedPointer<QTemporaryDir> dir_;
    QString title_;

  private slots:
    void init() {
        dir_.reset(new QTemporaryDir);
        title_ = title_data_dir(dir_->path(), "1234ABCD");
        write(title_ + "/saves/save.bin");
        write(title_ + "/shader_cache/code/a.code");
        write(dir_->filePath("outside/keep.txt"));
    }

    void folder() {
        QCOMPARE(title_, dir_->path() + "/1234ABCD");
        QCOMPARE(title_data_dir("C:/data", ""), "C:/data/unknown");
        for (const char* bad : {"..", "a/b", "a\\b", "C:", " ", "*"})
            QCOMPARE(title_data_dir("C:/data", bad), QString());
        QCOMPARE(title_data_dir("", "1234ABCD"), QString());
        QCOMPARE(title_data_dir("data", "1234ABCD"), QString());
    }

    void purge_takes_only_the_cache() {
        QString error;
        QVERIFY(shader_cache_purge(title_, &error));
        QVERIFY(QThreadPool::globalInstance()->waitForDone(10000));
        QCOMPARE(QDir(title_).entryList(QDir::AllEntries | QDir::NoDotAndDotDot), QStringList{"saves"});
        QVERIFY(QFile::exists(title_ + "/saves/save.bin"));
        QVERIFY(!shader_cache_purge(title_, &error)); // nothing left
        QVERIFY(!shader_cache_purge("", &error));
    }

    void links_are_not_followed() {
        QString error;
        QVERIFY(make_junction(title_ + "/shader_cache/link", dir_->filePath("outside")));
        QVERIFY(shader_cache_purge(title_, &error));
        QVERIFY(QThreadPool::globalInstance()->waitForDone(10000));
        QVERIFY(QFile::exists(dir_->filePath("outside/keep.txt")));

        QVERIFY(make_junction(title_ + "/shader_cache", dir_->filePath("outside")));
        QVERIFY(!shader_cache_purge(title_, &error));
        QVERIFY(error.contains("link"));
        QVERIFY(QFile::exists(dir_->filePath("outside/keep.txt")));
    }

    void cache_in_use_is_left_alone() {
        QFile open(title_ + "/shader_cache/code/a.code");
        QVERIFY(open.open(QIODevice::ReadOnly));
        QString error;
        QVERIFY(!shader_cache_purge(title_, &error));
        QVERIFY(open.exists());
    }

    void unfinished_purge_is_swept() {
        write(title_ + "/shader_cache.purge-1/code/a.code");
        shader_cache_sweep(title_);
        QVERIFY(QThreadPool::globalInstance()->waitForDone(10000));
        QVERIFY(!QDir(title_ + "/shader_cache.purge-1").exists());
        QVERIFY(QFile::exists(title_ + "/shader_cache/code/a.code"));
    }
};

QTEST_GUILESS_MAIN(TitleDataTest)
#include "title_data_test.moc"
