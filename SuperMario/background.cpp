#include "background.h"

#include <QPainter>
#include <QPixmap>

Background::Background(const QSize &size, const QList<SceneryItem> &scenery,
                       const QColor &color, int skyStartX, QGraphicsItem *parent)
    : QGraphicsPixmapItem(parent)
{
    QPixmap picture(size);
    picture.fill(color);                    // sky blue, or black underground

    QPainter painter(&picture);

    // Outside again from skyStartX to the end (end of World 1-2)
    if (skyStartX >= 0)
        painter.fillRect(QRect(skyStartX, 0, size.width() - skyStartX, size.height()),
                         QColor(92, 148, 252));

    // Paint every cloud, bush, hill and the castle on top
    for (const SceneryItem &item : scenery) {
        QPixmap image(item.imagePath);
        painter.drawPixmap(QPointF(item.bottomLeft.x(),
                                   item.bottomLeft.y() - image.height()),
                           image);
    }
    painter.end();

    setPixmap(picture);
    setZValue(-100);        // behind everything else in the level
}
