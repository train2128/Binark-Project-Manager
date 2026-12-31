#include "visuals.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QQuickWindow>
#include <QSGRectangleNode>
#include <QSvgRenderer>

QImage IconProvider::requestImage(const QString &id, QSize *size, const QSize &requested)
{
    const QString name = id.section('/', 0, 0);
    const QColor color = QColor::fromString(id.section('/', 1));
    const int side = qMax(1, qMax(requested.width(), requested.height()));
    QImage img(side, side, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    if (QFile file(":/theme/icons/" + name + ".svg"); file.open(QFile::ReadOnly)) {
        QByteArray svg = file.readAll();
        svg.replace("currentColor", color.name().toLatin1());
        QSvgRenderer renderer(svg);
        QPainter p(&img);
        p.setOpacity(color.alphaF());
        renderer.render(&p);
    } else {
        qWarning("Unknown icon: %s", qPrintable(name));
    }
    if (size)
        *size = img.size();
    return img;
}

ThemeFile::ThemeFile(QObject *parent) : QObject(parent)
{
    QFile file(":/theme/theme.json");
    if (file.open(QFile::ReadOnly))
        m_values = QJsonDocument::fromJson(file.readAll()).object().toVariantMap();
    if (m_values.isEmpty())
        qWarning("theme.json could not be read");
}

GridPaper::GridPaper(QQuickItem *parent) : QQuickItem(parent)
{
    setFlag(ItemHasContents);
    connect(this, &GridPaper::changed, this, &QQuickItem::update);
}

QSGNode *GridPaper::updatePaintNode(QSGNode *old, UpdatePaintNodeData *)
{
    delete old;
    if (width() <= 0 || height() <= 0)
        return nullptr;
    // Plain rectangle nodes also work with Qt's software renderer.
    auto *root = new QSGNode;
    for (const bool major : {false, true}) {
        for (const bool horizontal : {false, true}) {
            const qreal length = horizontal ? height() : width();
            for (int i = 0; i * 24 < length; ++i) {
                if ((i % 5 == 0) != major)
                    continue;
                QSGRectangleNode *line = window()->createRectangleNode();
                line->setColor(major ? m_major : m_minor);
                line->setRect(horizontal ? QRectF(0, i * 24, width(), 1) : QRectF(i * 24, 0, 1, height()));
                root->appendChildNode(line);
            }
        }
    }
    return root;
}
