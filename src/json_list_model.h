#pragma once

#include <QAbstractListModel>
#include <QJsonArray>
#include <QJsonObject>
#include <QQmlEngine>

// A list of JSON objects, each with an "id", shown to QML with one role per key. The objects are the ones
// in the settings file, so keys this version doesn't know survive a save.
class JsonListModel : public QAbstractListModel {
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(int count READ count NOTIFY changed)
  public:
    JsonListModel(const QStringList& keys, QObject* parent);

    int count() const { return int(rows_.size()); }
    int rowCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : count(); }
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE int find(const QString& id) const;
    Q_INVOKABLE QVariantMap get(int row) const { return at(row).toVariantMap(); } // empty when out of range

    QJsonObject at(int row) const { return rows_.value(row); }
    const QList<QJsonObject>& rows() const { return rows_; }
    void append(const QJsonObject& object);
    void replace(int row, const QJsonObject& object);
    void remove(int row);

  signals:
    void changed();

  private:
    QStringList keys_;
    QList<QJsonObject> rows_;
};
