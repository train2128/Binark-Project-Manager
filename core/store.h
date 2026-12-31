#pragma once
#include "queries.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QSqlDatabase>

// The client's local database. All records are kept in memory (a personal workspace is small)
// and written through to SQLite, so the app works fully offline.
class Store : public QObject {
    Q_OBJECT
public:
    explicit Store(QObject *parent = nullptr);
    ~Store() override;

    bool open(const QString &path, QString *error = nullptr);
    void close();
    bool isOpen() const { return m_db.isOpen(); }

    const QHash<QString, Record> &records() const { return m_records; }
    const Record *find(const QString &id) const;
    const Queries::Index &index() const;

    QString create(const QString &kind, const QJsonObject &fields);
    bool update(const QString &id, const QJsonObject &fields);
    // Several records as one change.
    bool update(const QHash<QString, QJsonObject> &records);

    // Adds whole records, or merges them into the ones with the same id, as one change. For imports.
    void addRecords(const QList<Record> &records);

    QString meta(const QString &key, const QString &fallback = {}) const;
    void setMeta(const QString &key, const QString &value);

    // What the files in the shared folder looked like when Binark last wrote them.
    QHash<QString, QString> files() const;
    void saveFile(const QString &path, const QString &text);
    void forgetFile(const QString &path);
    void forgetFiles();

signals:
    void changed(const QStringList &ids);
    void writeFailed(const QString &message);

private:
    bool write(const Record &r);
    bool exec(const char *sql);

    QSqlDatabase m_db;
    QString m_connection;
    QHash<QString, Record> m_records;
    mutable Queries::Index m_index;
    mutable bool m_indexed = false;
    Clock m_clock;
};
