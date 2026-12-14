#pragma once

#include <QJsonObject>
#include <QString>

// The launcher's settings file. A missing one reads as the defaults; one that can't be understood is an
// error, which must keep the caller from saving over it.
bool config_read(const QString& path, QJsonObject* out, QString* error);
// Replaces the file in one step, keeping the previous one as <path>.bak.
bool config_write(const QString& path, const QJsonObject& config, QString* error);
