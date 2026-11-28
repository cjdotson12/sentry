#pragma once

#include <QAbstractListModel>
#include <QStringList>
#include <QVariantList>

// A list of QVariantMaps exposed to QML, one role per field. update() matches
// rows by a key field and only inserts, removes, moves, or changes what
// differs, so a list refreshed every two seconds keeps its selection and
// scroll position instead of jumping back to the top.
class KeyedListModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    // Every role's text joined, for FilterModel's free-text search.
    static constexpr int SearchRole = Qt::UserRole + 1000;

    KeyedListModel(const QString &keyField, const QStringList &fields, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void update(const QVariantList &items);
    void clear() { update({}); }
    Q_INVOKABLE QVariantMap get(int row) const;
    Q_INVOKABLE int indexOf(const QString &key) const;
    int count() const { return int(m_items.size()); }
    QVariantList items() const;

signals:
    void countChanged();

private:
    QString keyOf(const QVariantMap &item) const { return item.value(m_keyField).toString(); }

    QString m_keyField;
    QStringList m_fields;
    QList<QVariantMap> m_items;
};
