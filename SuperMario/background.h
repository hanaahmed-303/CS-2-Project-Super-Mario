#ifndef BACKGROUND_H
#define BACKGROUND_H

#include <QGraphicsPixmapItem>
#include <QList>
#include <QPointF>
#include <QString>
#include <QColor>

// One piece of scenery painted into the background (cloud, bush, hill, castle)
struct SceneryItem
{
    QString imagePath;
    QPointF bottomLeft;     // where the picture's bottom-left corner goes
};

class Background : public QGraphicsPixmapItem
{
public:
    // color:     sky blue by default, black underground
    // skyStartX..skyEndX: part of an underground level that is outside (blue sky)
    //                     (skyEndX = -1: until the end of the level)
    Background(const QSize &size, const QList<SceneryItem> &scenery,
               const QColor &color = QColor(92, 148, 252), int skyStartX = -1,
               int skyEndX = -1, QGraphicsItem *parent = nullptr);
};

#endif
