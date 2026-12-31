#pragma once
#include <QColor>
#include <QQuickImageProvider>
#include <QQuickItem>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Draws Binark's line icons in any colour: "image://icon/bug/#dc3b40".
class IconProvider : public QQuickImageProvider {
public:
    IconProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &requested) override;
};

// Reads theme/theme.json for Theme.qml.
class ThemeFile : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QVariantMap colors READ colors CONSTANT) // name: [paper, night]
    Q_PROPERTY(QVariantMap sizes READ sizes CONSTANT)
    Q_PROPERTY(QVariantMap fonts READ fonts CONSTANT)
public:
    explicit ThemeFile(QObject *parent = nullptr);
    QVariantMap colors() const { return m_values.value("colors").toMap(); }
    QVariantMap sizes() const { return m_values.value("sizes").toMap(); }
    QVariantMap fonts() const { return m_values.value("fonts").toMap(); }

private:
    QVariantMap m_values;
};

// The drafting-paper background: a 24 px grid with a stronger line every fifth step.
class GridPaper : public QQuickItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QColor minor MEMBER m_minor NOTIFY changed)
    Q_PROPERTY(QColor major MEMBER m_major NOTIFY changed)
public:
    explicit GridPaper(QQuickItem *parent = nullptr);

signals:
    void changed();

protected:
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *) override;

private:
    QColor m_minor, m_major;
};
