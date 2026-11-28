#pragma once

#include <QSortFilterProxyModel>
#include <QVariantMap>

class KeyedListModel;

// Free-text filter over a KeyedListModel, for the `/` key.
class FilterModel : public QSortFilterProxyModel {
    Q_OBJECT
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    explicit FilterModel(KeyedListModel *source, QObject *parent = nullptr);

    QString text() const { return m_text; }
    void setText(const QString &text);
    int count() const { return rowCount(); }
    Q_INVOKABLE QVariantMap get(int row) const;
    Q_INVOKABLE int indexOf(const QString &key) const;

signals:
    void textChanged();
    void countChanged();

private:
    KeyedListModel *m_source;
    QString m_text;
};
