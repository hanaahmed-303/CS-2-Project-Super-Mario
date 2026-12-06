#ifndef OBSTACLE_H
#define OBSTACLE_H

#include "gameobject.h"

class Obstacle : public GameObject
{
public:
    using GameObject::GameObject;
};

class StaticObstacle : public Obstacle
{
public:
    using Obstacle::Obstacle;
    void update() override {}
    virtual bool isHazard() const = 0;
};

class MovingObstacle : public Obstacle
{
public:
    using Obstacle::Obstacle;
    virtual QPointF getDisplacement() const = 0;
};

class Ground : public StaticObstacle
{
public:
    // imagePath: brown by default, blue underground (map letter '=')
    Ground(double x, double y, const QString &imagePath = QStringLiteral(":/images/ground.png"));
    bool isHazard() const override { return false; }
};

class Brick : public StaticObstacle
{
public:
    // imagePath: brown by default, blue underground wall/ceiling (map letter 'W')
    Brick(double x, double y, const QString &imagePath = QStringLiteral(":/images/brick.png"));
    bool isHazard() const override { return false; }
    void bump();        // small Mario hits it: it bounces but doesn't break
};

class Pipe : public StaticObstacle
{
public:
    // isTop: the rim at the top of the pipe; isLeft: the left half of the pipe
    Pipe(double x, double y, bool isTop, bool isLeft);
    bool isHazard() const override { return false; }
};

class QuestionBlock : public StaticObstacle
{
public:
    enum class Content { Coin, Mushroom, FireFlower, Starman, OneUp };   // what comes out when hit

    QuestionBlock(double x, double y, Content content = Content::Coin);
    bool isHazard() const override { return false; }
    bool isUsed() const { return used; }
    Content getContent() const { return content; }
    bool hit();          // true only the first time (it gives its content once)

private:
    bool used = false;
    Content content;
};

class HardBlock : public StaticObstacle
{
public:
    // staircase block, can't be broken; blue underground (map letter 'h')
    HardBlock(double x, double y, const QString &imagePath = QStringLiteral(":/images/hard_block.png"));
    bool isHazard() const override { return false; }
};

class Spike : public StaticObstacle
{
public:
    Spike(double x, double y);
    bool isHazard() const override { return true; }
};

class MovingPlatform : public MovingObstacle
{
public:
    MovingPlatform(double x, double y);
    void update() override;
    void setSpeed(double newSpeed) { speed = newSpeed; }    // harder levels: faster platforms
    QPointF getDisplacement() const override { return displacement; }

private:
    double startX;
    double speed = 2;
    QPointF displacement;
};

// Lift: an orange platform that keeps moving up or down (World 1-2).
// When it leaves the level at the bottom it comes back from the top
// (and the other way round), like in the original game.
class Lift : public MovingObstacle
{
public:
    // goingUp: direction; levelHeight: where it wraps around
    Lift(double x, double y, bool goingUp, double levelHeight);
    void update() override;
    QPointF getDisplacement() const override { return displacement; }

private:
    double speed;               // pixels per frame (negative = up)
    double levelHeight;
    QPointF displacement;
};

// Treetop: the green top of a tree you can stand on (World 1-3).
// A treetop is made of a left edge, middle pieces and a right edge;
// the brown trunk underneath is only scenery (painted by Background).
class Treetop : public StaticObstacle
{
public:
    enum class Part { Left, Middle, Right };

    Treetop(double x, double y, Part part);
    bool isHazard() const override { return false; }
};

#endif
