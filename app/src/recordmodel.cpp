#include "recordmodel.h"

#include "queries.h"
#include "workspace.h"

#include <QSet>

RecordModel::RecordModel(QObject *parent) : QAbstractListModel(parent)
{
    connect(this, &RecordModel::queryChanged, this, &RecordModel::refresh);
    connect(Workspace::instance(), &Workspace::revisionChanged, this, &RecordModel::refresh);
}

QHash<int, QByteArray> RecordModel::roleNames() const
{
    return {{IdRole, "recId"}, {RecRole, "rec"}};
}

QVariantMap RecordModel::at(int row) const
{
    if (row < 0 || row >= m_rows.size())
        return {};
    return Workspace::toMap(m_rows[row]);
}

QVariant RecordModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return {};
    return role == IdRole ? QVariant(m_rows[index.row()].id) : role == RecRole ? QVariant(at(index.row())) : QVariant();
}

void RecordModel::refresh()
{
    const Queries::Found want = m_query.isEmpty()
        ? Queries::Found() : Queries::run(Workspace::instance()->store()->index(), m_query, m_where);
    const qsizetype before = m_rows.size();

    QSet<QString> keep;
    for (const Record *r : want)
        keep.insert(r->id);
    for (int i = int(m_rows.size()) - 1; i >= 0; --i) {
        if (!keep.contains(m_rows[i].id)) {
            beginRemoveRows({}, i, i);
            m_rows.removeAt(i);
            endRemoveRows();
        }
    }
    for (int i = 0; i < want.size(); ++i) {
        const Record &r = *want[i];
        int at = i;
        while (at < m_rows.size() && m_rows[at].id != r.id)
            ++at;
        if (at == m_rows.size()) {
            beginInsertRows({}, i, i);
            m_rows.insert(i, r);
            endInsertRows();
            continue;
        }
        if (at != i) {
            beginMoveRows({}, at, at, {}, i);
            m_rows.move(at, i);
            endMoveRows();
        }
        if (m_rows[i].data != r.data) {
            m_rows[i] = r;
            emit dataChanged(index(i), index(i));
        }
    }
    if (before != m_rows.size())
        emit countChanged();
}
