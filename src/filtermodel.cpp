#include "filtermodel.h"

#include "keyedlistmodel.h"

FilterModel::FilterModel(KeyedListModel *source, QObject *parent)
    : QSortFilterProxyModel(parent), m_source(source) {
    setSourceModel(source);
    setFilterRole(KeyedListModel::SearchRole);
    setFilterCaseSensitivity(Qt::CaseInsensitive);
    connect(this, &QAbstractItemModel::rowsInserted, this, &FilterModel::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &FilterModel::countChanged);
    connect(this, &QAbstractItemModel::modelReset, this, &FilterModel::countChanged);
    connect(this, &QAbstractItemModel::layoutChanged, this, &FilterModel::countChanged);
}

void FilterModel::setText(const QString &text) {
    if (text == m_text)
        return;
    m_text = text;
    setFilterFixedString(text);
    emit textChanged();
    emit countChanged();
}

QVariantMap FilterModel::get(int row) const {
    if (row < 0 || row >= rowCount())
        return {};
    return m_source->get(mapToSource(index(row, 0)).row());
}

int FilterModel::indexOf(const QString &key) const {
    const int sourceRow = m_source->indexOf(key);
    return sourceRow < 0 ? -1 : mapFromSource(m_source->index(sourceRow)).row();
}
