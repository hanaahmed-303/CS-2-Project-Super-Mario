#include "player.h"
#include <QTransform>

Player::Player(double x, double y, const QString &imagePath)
    : Character(x, y, imagePath)
{
    spawnX = x;
    spawnY = y;

    // Load every animation picture once
    smallFrames.stand = QPixmap(imagePath);
    smallFrames.jump  = QPixmap(":/images/mario_jump.png");
    smallFrames.climb = QPixmap(":/images/mario_climb.png");
    smallFrames.walk  = { QPixmap(":/images/mario_walk1.png"),
                          QPixmap(":/images/mario_walk2.png"),
                          QPixmap(":/images/mario_walk3.png") };

    bigFrames.stand = QPixmap(":/images/mario_big.png");
    bigFrames.jump  = QPixmap(":/images/mario_big_jump.png");
    bigFrames.climb = QPixmap(":/images/mario_big_climb.png");
    bigFrames.walk  = { QPixmap(":/images/mario_big_walk1.png"),
                        QPixmap(":/images/mario_big_walk2.png"),
                        QPixmap(":/images/mario_big_walk3.png") };

    fireFrames.stand = QPixmap(":/images/mario_fire.png");
    fireFrames.jump  = QPixmap(":/images/mario_fire_jump.png");
    fireFrames.climb = QPixmap(":/images/mario_fire_climb.png");
    fireFrames.walk  = { QPixmap(":/images/mario_fire_walk1.png"),
                         QPixmap(":/images/mario_fire_walk2.png"),
                         QPixmap(":/images/mario_fire_walk3.png") };

    deadFrame = QPixmap(":/images/mario_dead.png");

    // Starman flashing: a colour filter on Mario, off until he takes a star
    starEffect = new QGraphicsColorizeEffect();
    starEffect->setStrength(0.7);
    starEffect->setEnabled(false);
    setGraphicsEffect(starEffect);      // Mario owns the effect
}

void Player::update()
{
    if (damageCooldown > 0)
        damageCooldown--;

    // Starman: cycle through colours, stop after 10 seconds
    if (starTimer > 0) {
        starTimer--;
        static const QColor colours[] = { Qt::red, Qt::yellow, Qt::green, Qt::cyan };
        starEffect->setColor(colours[(starTimer / 4) % 4]);
        if (starTimer == 0)
            starEffect->setEnabled(false);
    }

    applyGravity();
    move();
    updateAnimation();

    // Blink while invincible after being hurt
    if (damageCooldown > 0)
        setOpacity((damageCooldown / 4) % 2 == 0 ? 1.0 : 0.3);
    else
        setOpacity(1.0);
}

void Player::updateAnimation()
{
    // Which way is Mario facing?
    if (velocityX > 0)
        facingRight = true;
    else if (velocityX < 0)
        facingRight = false;

    // In the air -> jump picture
    if (!onGround) {
        showFrame(frames().jump);
        return;
    }

    // Moving on the ground -> cycle the walking pictures
    if (velocityX != 0) {
        animationCounter += running ? 2 : 1;     // legs move twice as fast when running
        int index = (animationCounter / 6) % frames().walk.size();
        showFrame(frames().walk[index]);
    }
    // Standing still
    else {
        animationCounter = 0;
        showFrame(frames().stand);
    }
}

void Player::showFrame(const QPixmap &frame)
{
    if (facingRight)
        setPixmap(frame);
    else
        setPixmap(frame.transformed(QTransform().scale(-1, 1)));  // mirror
}

void Player::showClimbPose()
{
    setOpacity(1.0);
    facingRight = true;
    setPixmap(frames().climb);
}

void Player::showDeathPose()
{
    setOpacity(1.0);
    setPixmap(deadFrame);
}

void Player::moveLeft()
{
    velocityX = -speed;
}

void Player::moveRight()
{
    velocityX = speed;
}

void Player::stopMoving()
{
    velocityX = 0;
}

void Player::setRunning(bool run)
{
    running = run;
    speed = running ? RUN_SPEED : WALK_SPEED;
}

void Player::jump()
{
    if (onGround) {
        velocityY = -jumpStrength;
        onGround = false;
    }
}

void Player::setOnGround(bool grounded)
{
    onGround = grounded;

    if (grounded && velocityY > 0)
        velocityY = 0;
}

int Player::getLives() const
{
    return lives;
}

void Player::loseLife()
{
    if (lives > 0)
        lives--;
}

void Player::resetLives()
{
    lives = MAX_LIVES;
}

void Player::respawn()
{
    // Big and Fire Mario keep their shape in the next level (like the original);
    // they are 2 tiles tall, so start one tile higher to stand on the ground
    double tallerBy = (shape == PlayerShape::SMALL) ? 0 : smallFrames.stand.height();
    setPos(spawnX, spawnY - tallerBy);
    health = maxHealth;
    velocityX = 0;
    velocityY = 0;
    onGround = false;
    damageCooldown = 60;
    starTimer = 0;                  // the Starman ends when Mario dies or the level changes
    starEffect->setEnabled(false);

    show();                         // visible again (hidden after entering the castle)
    facingRight = true;
    animationCounter = 0;
    setOpacity(1.0);
    showFrame(frames().stand);
}

void Player::setSpawnPoint(double x, double y)
{
    spawnX = x;
    spawnY = y;
}

void Player::takeDamage(int damage)
{
    if (damageCooldown > 0 || starTimer > 0 || damage <= 0 || isDead())
        return;                         // blinking after a hit, or Starman: no damage

    if (shape != PlayerShape::SMALL) {
        shrink();                       // Big or Fire Mario: back to small, not hurt
        return;
    }

    Character::takeDamage(damage);
    damageCooldown = 60;
}

void Player::addLife()
{
    lives++;
}

const Player::Frames &Player::frames() const
{
    switch (shape) {
    case PlayerShape::BIG:  return bigFrames;
    case PlayerShape::FIRE: return fireFrames;
    default:                return smallFrames;
    }
}

PlayerShape Player::getShape() const
{
    return shape;
}

bool Player::grow()
{
    if (shape != PlayerShape::SMALL)
        return false;

    shape = PlayerShape::BIG;
    setY(y() - smallFrames.stand.height());    // grow upwards: feet stay on the ground
    showFrame(frames().stand);
    return true;
}

void Player::shrink()
{
    if (shape == PlayerShape::SMALL)
        return;

    shape = PlayerShape::SMALL;
    setY(y() + smallFrames.stand.height());    // shrink downwards: feet stay on the ground
    showFrame(frames().stand);
    damageCooldown = 120;                       // 2 seconds of blinking invincibility
}

bool Player::becomeFire()
{
    if (shape == PlayerShape::FIRE)
        return false;
    if (shape == PlayerShape::SMALL)
        grow();                         // small Mario grows first (feet stay on the ground)

    shape = PlayerShape::FIRE;          // same size as Big Mario, new colours
    showFrame(frames().stand);
    return true;
}

void Player::resetShape()
{
    shape = PlayerShape::SMALL;
}

void Player::startStar()
{
    starTimer = STAR_FRAMES;
    starEffect->setEnabled(true);
}
