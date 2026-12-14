#include "title_data.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QThreadPool>

#include <filesystem>

QString title_data_dir(const QString& data_root, const QString& title_id) {
    static const QRegularExpression id("^[0-9A-Za-z]+$");
    if (data_root.isEmpty() || QDir::isRelativePath(data_root))
        return {};
    if (title_id.isEmpty())
        return QDir(data_root).filePath("unknown");
    return id.match(title_id).hasMatch() ? QDir(data_root).filePath(title_id) : QString();
}

bool shader_cache_purge(const QString& title_dir, QString* error) {
    const QString cache = title_dir + "/shader_cache";
    const QFileInfo info(cache);
    if (title_dir.isEmpty() || !info.isDir()) {
        *error = "There is no shader cache to purge.";
        return false;
    }
    if (info.isSymLink() || info.isJunction()) {
        *error = "The shader cache is a link to another folder, so it is left alone: " +
                 QDir::toNativeSeparators(cache);
        return false;
    }
    const QString aside = cache + ".purge-" + QString::number(QDateTime::currentMSecsSinceEpoch());
    if (!QDir().rename(cache, aside)) {
        *error = "The shader cache is in use: " + QDir::toNativeSeparators(cache);
        return false;
    }
    shader_cache_sweep(title_dir);
    return true;
}

void shader_cache_sweep(const QString& title_dir) {
    if (title_dir.isEmpty())
        return;
    const QDir dir(title_dir);
    for (const QString& name : dir.entryList({"shader_cache.purge-*"}, QDir::Dirs)) {
        const std::filesystem::path path = dir.filePath(name).toStdWString();
        QThreadPool::globalInstance()->start([path] {
            std::error_code ignored;                    // what is left goes the next time
            std::filesystem::remove_all(path, ignored); // unlike QDir's, never follows a junction
        });
    }
}
