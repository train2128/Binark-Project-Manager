#pragma once
#include <QJsonObject>
#include <QString>

// Everything Binark stores (project, item, note, session...) is a Record: an id, a kind and
// a flat JSON object. Each field carries the timestamp of its last edit, so two copies that
// changed different fields of the same record can be merged without losing either change.
struct Record {
    QString id;
    QString kind;
    QJsonObject data;
    QJsonObject stamps;

    static constexpr auto Deleted = "_deleted";

    bool deleted() const { return data.value(QLatin1String(Deleted)).toBool(); }
    void set(const QString &field, const QJsonValue &value, const QString &stamp);
    // Takes every field that is newer in `other`. Returns true if anything changed.
    bool merge(const Record &other);

};

// Hybrid logical clock: wall time plus a counter, so stamps always move forward even if a
// computer's clock is set back. Stamps sort correctly as plain strings.
class Clock {
public:
    explicit Clock(const QString &node = {}) : m_node(node) {}
    void setNode(const QString &node) { m_node = node; }
    QString next();
    void observe(const QString &stamp);
    static bool valid(const QString &stamp);

private:
    QString m_node;
    qint64 m_ms = 0;
    int m_counter = 0;
};
