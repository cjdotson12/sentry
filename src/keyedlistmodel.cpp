#include "keyedlistmodel.h"

#include <QSet>

KeyedListModel::KeyedListModel(const QString &keyField, const QStringList &fields, QObject *parent)
    : QAbstractListModel(parent), m_keyField(keyField), m_fields(fields) {}

int KeyedListModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : int(m_items.size());
}

QVariant KeyedListModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_items.size())
        return {};
    const QVariantMap &item = m_items.at(index.row());
    if (role == SearchRole) {
        QStringList parts;
        for (const QVariant &value : item)
            if (value.canConvert<QString>())
                parts.append(value.toString());
        return parts.join(' ');
    }
    const int field = role - Qt::UserRole;
    if (field < 0 || field >= m_fields.size())
        return {};
    return item.value(m_fields.at(field));
}

QHash<int, QByteArray> KeyedListModel::roleNames() const {
    QHash<int, QByteArray> names;
    for (int i = 0; i < m_fields.size(); ++i)
        names.insert(Qt::UserRole + i, m_fields.at(i).toUtf8());
    return names;
}

void KeyedListModel::update(const QVariantList &items) {
    const int before = count();
    QSet<QString> keep;
    for (const QVariant &value : items)
        keep.insert(keyOf(value.toMap()));

    for (int row = count() - 1; row >= 0; --row) {
        if (!keep.contains(keyOf(m_items.at(row)))) {
            beginRemoveRows({}, row, row);
            m_items.removeAt(row);
            endRemoveRows();
        }
    }

    for (int i = 0; i < items.size(); ++i) {
        const QVariantMap item = items.at(i).toMap();
        const QString key = keyOf(item);
        if (i < count() && keyOf(m_items.at(i)) == key) {
            if (m_items.at(i) != item) {
                m_items[i] = item;
                emit dataChanged(index(i), index(i));
            }
            continue;
        }
        int existing = -1;
        for (int j = i + 1; j < count(); ++j)
            if (keyOf(m_items.at(j)) == key) {
                existing = j;
                break;
            }
        if (existing >= 0) {
            beginMoveRows({}, existing, existing, {}, i);
            m_items.move(existing, i);
            endMoveRows();
            if (m_items.at(i) != item) {
                m_items[i] = item;
                emit dataChanged(index(i), index(i));
            }
        } else {
            beginInsertRows({}, i, i);
            m_items.insert(i, item);
            endInsertRows();
        }
    }

    if (count() != before)
        emit countChanged();
}

QVariantMap KeyedListModel::get(int row) const {
    return row >= 0 && row < m_items.size() ? m_items.at(row) : QVariantMap();
}

int KeyedListModel::indexOf(const QString &key) const {
    for (int i = 0; i < m_items.size(); ++i)
        if (keyOf(m_items.at(i)) == key)
            return i;
    return -1;
}

QVariantList KeyedListModel::items() const {
    QVariantList list;
    for (const QVariantMap &item : m_items)
        list.append(item);
    return list;
}
