#include "config_file.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>

static constexpr int k_schema_version = 1;

bool config_read(const QString& path, QJsonObject* out, QString* error) {
    QFile file(path);
    if (!file.exists()) {
        *out = {
            {"schemaVersion", k_schema_version},
            {"settings", QJsonObject{{"keepLogsPerGame", 10}}},
            {"profiles",
             QJsonArray{
                 QJsonObject{{"id", "p-default"}, {"name", "Default"}},
                 QJsonObject{
                     {"id", "p-debug"},
                     {"name", "Debug / Logging"},
                     {"options",
                      QJsonObject{{"--log-level", "debug"}, {"--frame-stats", true}, {"--gpu-dred", true}}}},
             }},
        };
        return true;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        *error = file.errorString();
        return false;
    }
    QJsonParseError parse;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parse);
    if (!doc.isObject()) {
        *error = parse.error ? QString("%1 at byte %2").arg(parse.errorString()).arg(parse.offset)
                             : QString("not a JSON object");
        return false;
    }
    if (doc["schemaVersion"].toInt() != k_schema_version) {
        *error = "it was written by another version of the launcher";
        return false;
    }
    *out = doc.object();
    return true;
}

bool config_write(const QString& path, const QJsonObject& config, QString* error) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(config).toJson()) < 0) {
        *error = file.errorString();
        return false;
    }
    QFile::remove(path + ".bak");
    QFile::copy(path, path + ".bak");
    if (!file.commit()) {
        *error = file.errorString();
        return false;
    }
    return true;
}
