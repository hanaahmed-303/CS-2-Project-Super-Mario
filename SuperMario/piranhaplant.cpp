#include "piranhaplant.h"

PiranhaPlant::PiranhaPlant(double pipeLeftX, double pipeTopY)
    : Enemy(pipeLeftX + 16, pipeTopY, QStringLiteral(":/images/piranha.png")),
      baseX(pipeLeftX + 16),
      pipeTop(pipeTopY)
{
    health = 20;
    maxHealth = 20;
    contactDamage = 20;
    frame1 = QPixmap(QStringLiteral(":/images/piranha.png"));
    frame2 = QPixmap(QStringLiteral(":/images/piranha2.png"));
    showPart();             // starts hidden inside the pipe
}

void PiranhaPlant::update()
{
    if (isDead())
        return;

    velocityX = 0;          // it never walks
    animationCounter++;

    switch (phase) {
    case Phase::Hidden:
        timer++;
        if (timer >= WAIT_FRAMES && !marioNearby) {   // stays in while Mario is close
            phase = Phase::Rising;
            timer = 0;
        }
        break;
    case Phase::Rising:
        shown += MOVE_SPEED;
        if (shown >= HEIGHT) {
            shown = HEIGHT;
            phase = Phase::Up;
        }
        break;
    case Phase::Up:
        timer++;
        if (timer >= WAIT_FRAMES) {
            phase = Phase::Sinking;
            timer = 0;
        }
        break;
    case Phase::Sinking:
        shown -= MOVE_SPEED;
        if (shown <= 0) {
            shown = 0;
            phase = Phase::Hidden;
        }
        break;
    }

    showPart();
}

void PiranhaPlant::showPart()
{
    // Only the top part of the picture is visible, the rest is "inside the pipe".
    // The visible part is also the part that can touch Mario.
    const QPixmap &frame = (animationCounter / 8) % 2 == 0 ? frame1 : frame2;
    int visible = static_cast<int>(shown);
    setPixmap(visible > 0 ? frame.copy(0, 0, frame.width(), visible) : QPixmap());
    setPos(baseX, pipeTop - visible);
}
