#pragma once
#include "record.h"

#include <QAbstractListModel>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// The live result of a query. It updates row by row, so views can animate.
class RecordModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString query MEMBER m_query NOTIFY queryChanged) // a name from core/queries.cpp
    Q_PROPERTY(QVariantMap where MEMBER m_where NOTIFY queryChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
public:
    enum Roles { IdRole = Qt::UserRole + 1, RecRole };
    explicit RecordModel(QObject *parent = nullptr);

    int count() const { return int(m_rows.size()); }
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : count(); }
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    Q_INVOKABLE QVariantMap at(int row) const;

signals:
    void queryChanged();
    void countChanged();

private:
    void refresh();
    QList<Record> m_rows;
    QString m_query;
    QVariantMap m_where;
};
