#include "json_list_model.h"

JsonListModel::JsonListModel(const QStringList& keys, QObject* parent)
    : QAbstractListModel(parent), keys_(keys) {}

QVariant JsonListModel::data(const QModelIndex& index, int role) const {
    return at(index.row()).value(keys_.value(role - Qt::UserRole)).toVariant();
}

QHash<int, QByteArray> JsonListModel::roleNames() const {
    QHash<int, QByteArray> names;
    for (int i = 0; i < keys_.size(); i++)
        names[Qt::UserRole + i] = keys_[i].toUtf8();
    return names;
}

int JsonListModel::find(const QString& id) const {
    for (int i = 0; i < count(); i++) {
        if (rows_[i]["id"].toString() == id)
            return i;
    }
    return -1;
}

void JsonListModel::append(const QJsonObject& object) {
    beginInsertRows({}, count(), count());
    rows_.append(object);
    endInsertRows();
    emit changed();
}

void JsonListModel::replace(int row, const QJsonObject& object) {
    rows_[row] = object;
    emit dataChanged(index(row), index(row));
    emit changed();
}

void JsonListModel::remove(int row) {
    beginRemoveRows({}, row, row);
    rows_.removeAt(row);
    endRemoveRows();
    emit changed();
}
