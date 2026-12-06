#include "background.h"

#include <QPainter>
#include <QPixmap>

Background::Background(const QSize &size, const QList<SceneryItem> &scenery,
                       const QColor &color, int skyStartX, int skyEndX,
                       QGraphicsItem *parent)
    : QGraphicsPixmapItem(parent)
{
    QPixmap picture(size);
    picture.fill(color);                    // sky blue, or black underground

    QPainter painter(&picture);

    // Outside again from skyStartX to skyEndX (end of World 1-2;
    // the hidden coin room after it is underground again)
    if (skyStartX >= 0) {
        int end = (skyEndX >= 0) ? skyEndX : size.width();
        painter.fillRect(QRect(skyStartX, 0, end - skyStartX, size.height()),
                         QColor(92, 148, 252));
    }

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
