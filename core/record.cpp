#include "record.h"

#include <QDateTime>
#include <QRegularExpression>

void Record::set(const QString &field, const QJsonValue &value, const QString &stamp)
{
    data[field] = value;
    stamps[field] = stamp;
}

bool Record::merge(const Record &other)
{
    bool changed = false;
    for (auto it = other.stamps.begin(); it != other.stamps.end(); ++it) {
        if (stamps.value(it.key()).toString() < it.value().toString()) {
            data[it.key()] = other.data.value(it.key());
            stamps[it.key()] = it.value();
            changed = true;
        }
    }
    return changed;
}

QString Clock::next()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (now > m_ms) {
        m_ms = now;
        m_counter = 0;
    } else if (++m_counter > 0xffff) {
        ++m_ms;
        m_counter = 0;
    }
    return QStringLiteral("%1-%2-%3")
        .arg(m_ms, 13, 10, QLatin1Char('0'))
        .arg(m_counter, 4, 16, QLatin1Char('0'))
        .arg(m_node);
}

void Clock::observe(const QString &stamp)
{
    if (!valid(stamp))
        return;
    const qint64 ms = stamp.left(13).toLongLong();
    const int counter = stamp.mid(14, 4).toInt(nullptr, 16);
    if (ms > m_ms) {
        m_ms = ms;
        m_counter = counter;
    } else if (ms == m_ms && counter > m_counter) {
        m_counter = counter;
    }
}

bool Clock::valid(const QString &stamp)
{
    static const QRegularExpression re(QStringLiteral("\\A[0-9]{13}-[0-9a-f]{4}-[a-z0-9]{1,16}\\z"));
    return re.match(stamp).hasMatch();
}
