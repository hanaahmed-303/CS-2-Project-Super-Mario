#include "fireball.h"

Fireball::Fireball(double x, double y, int direction)
    : GameObject(x, y, QStringLiteral(":/images/fireball1.png")),
      velocityX(SPEED * direction)
{
    for (int i = 1; i <= 4; ++i)
        frames.append(QPixmap(QStringLiteral(":/images/fireball%1.png").arg(i)));
    setZValue(15);              // in front of Mario and the blocks
}

bool Fireball::isSolid(Obstacle *obstacle)
{
    // Blocks, pipes, treetops, spikes and platforms all stop or bounce it
    return dynamic_cast<StaticObstacle *>(obstacle) || dynamic_cast<MovingObstacle *>(obstacle);
}

void Fireball::move(const QList<Obstacle *> &obstacles, double levelBottom)
{
    if (finished)
        return;

    // Spin: next picture every 4 frames
    frameCounter++;
    setPixmap(frames[(frameCounter / 4) % frames.size()]);

    // 1. Forward. Hitting a wall (checked without the top/bottom 3 px) ends it.
    moveBy(velocityX, 0);
    QRectF body = getBounds().adjusted(0, 3, 0, -3);
    for (Obstacle *obstacle : obstacles) {
        if (isSolid(obstacle) && body.intersects(obstacle->getBounds())) {
            finish();
            return;
        }
    }

    // 2. Gravity. Landing on something makes it bounce up again.
    velocityY += GRAVITY;
    moveBy(0, velocityY);
    QRectF feet = getBounds().adjusted(3, 0, -3, 0);
    for (Obstacle *obstacle : obstacles) {
        QRectF block = obstacle->getBounds();
        if (isSolid(obstacle) && velocityY > 0 && feet.intersects(block)) {
            moveBy(0, block.top() - getBounds().bottom());   // sit on top of it
            velocityY = BOUNCE;
            break;
        }
    }

    // 3. Fell into a pit
    if (y() > levelBottom)
        finish();
}

void Fireball::finish()
{
    finished = true;
    hide();
}
