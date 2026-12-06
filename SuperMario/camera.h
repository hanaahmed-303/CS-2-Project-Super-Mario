#ifndef CAMERA_H
#define CAMERA_H

#include <QGraphicsView>
#include <QGraphicsItem>


class Camera
{
public:
    Camera(QGraphicsView *view);

    void setLevelWidth(int width);
    void follow(QGraphicsItem *target);
    void reset();
    void jumpTo(double x);          // pipe travel: show the place where Mario comes out
    double getLeft() const;

private:
    void apply();

    QGraphicsView *view;
    int viewWidth;
    int viewHeight;
    int levelWidth;
    double left;
    void clampToLevel();
};

#endif // CAMERA_H