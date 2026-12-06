#include "paratroopa.h"

Paratroopa::Paratroopa(double x, double y)
    : Koopa(x, y)
{
    wingFrame1 = QPixmap(QStringLiteral(":/images/paratroopa.png"));
    wingFrame2 = QPixmap(QStringLiteral(":/images/paratroopa2.png"));
    showWalkFrame(wingFrame1);
}

void Paratroopa::update()
{
    if (!hasWings) {
        Koopa::update();            // no wings any more: just a normal Koopa
        return;
    }
    if (isDead())
        return;

    patrol();                       // walk forward

    if (onGround) {                 // landed (set by the collision code): hop again
        velocityY = HOP_SPEED;
        onGround = false;
    }

    applyGravity();
    move();

    // Flapping wings
    wingCounter++;
    showWalkFrame((wingCounter / 8) % 2 == 0 ? wingFrame1 : wingFrame2);
}

void Paratroopa::stomp()
{
    if (hasWings) {
        hasWings = false;           // first stomp: loses its wings
        velocityY = 0;
        showWalkFrame(walkFrame1);
        return;
    }
    Koopa::stomp();                 // then it behaves like any Koopa
}
