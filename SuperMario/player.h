#ifndef PLAYER_H
#define PLAYER_H

#include "character.h"
#include <QGraphicsColorizeEffect>
#include <QPixmap>
#include <QList>

// Small Mario dies when his health runs out; Big Mario (after a Super Mushroom)
// shrinks back to small when he is hit, instead of losing health.
enum class PlayerShape { SMALL, BIG, FIRE };   // FIRE = Fire Mario (throws fireballs)

class Player : public Character
{
private:
    double speed = 4.0;
    bool running = false;
    static constexpr double WALK_SPEED = 4.0;
    static constexpr double RUN_SPEED  = 6.5;
    double jumpStrength = 12.0;

    static const int MAX_LIVES = 3;
    int lives = MAX_LIVES;
    double spawnX;
    double spawnY;

    int damageCooldown = 0;
    int starTimer = 0;                          // frames of Starman left
    QGraphicsColorizeEffect *starEffect;        // makes Mario flash in colours
    static const int STAR_FRAMES = 600;         // 10 seconds at 60 frames per second

    PlayerShape shape = PlayerShape::SMALL;

    // ---- Animation ----
    struct Frames {                 // one set of pictures per shape
        QPixmap stand;
        QPixmap jump;
        QPixmap climb;              // holding the flagpole
        QList<QPixmap> walk;
    };
    Frames smallFrames;
    Frames bigFrames;
    Frames fireFrames;
    QPixmap deadFrame;
    bool facingRight = true;
    int animationCounter = 0;

    const Frames &frames() const;   // the set for the current shape

    void updateAnimation();
    void showFrame(const QPixmap &frame);

public:
    Player(double x, double y, const QString &imagePath);

    void update() override;
    void moveLeft();
    void moveRight();
    void stopMoving();
    void setRunning(bool run);      // holding Shift: faster, legs move faster
    void jump();
    void setOnGround(bool grounded) override;

    int getLives() const;
    void loseLife();
    void resetLives();
    void addLife();
    void respawn();
    void setSpawnPoint(double x, double y);

    void takeDamage(int damage) override;
    void showDeathPose();
    void showClimbPose();           // hugging the flagpole

    PlayerShape getShape() const;
    bool isFacingRight() const { return facingRight; }
    bool becomeFire();              // Fire Flower: SMALL or BIG -> FIRE
    void resetShape();              // a new life starts SMALL
    void startStar();               // Starman: about 10 seconds of invincibility
    bool isInvincible() const { return starTimer > 0; }
    bool grow();                    // Super Mushroom: SMALL -> BIG (false if already big)
    void shrink();                  // hit while BIG: BIG -> SMALL
};

#endif // PLAYER_H
