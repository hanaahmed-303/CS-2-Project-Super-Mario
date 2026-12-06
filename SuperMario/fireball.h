#ifndef FIREBALL_H
#define FIREBALL_H

#include "gameobject.h"
#include "obstacle.h"
#include <QList>
#include <QPixmap>

// A fireball thrown by Fire Mario (press X).
// It flies forward, bounces along the ground and knocks out the first
// enemy it touches. It disappears when it hits a wall or falls in a pit.
class Fireball : public GameObject
{
public:
    Fireball(double x, double y, int direction);   // direction: 1 = right, -1 = left

    void update() override {}                       // moved by Game with move()
    void move(const QList<Obstacle *> &obstacles, double levelBottom);

    bool isFinished() const { return finished; }
    void finish();                                  // hit something: disappear

private:
    QList<QPixmap> frames;      // 4 spinning pictures
    int frameCounter = 0;
    double velocityX;
    double velocityY = 4;       // starts by going down
    bool finished = false;

    static bool isSolid(Obstacle *obstacle);

    static constexpr double SPEED   = 8.0;
    static constexpr double GRAVITY = 0.6;
    static constexpr double BOUNCE  = -5.0;    // upward speed after touching the ground
};

#endif // FIREBALL_H
