#ifndef LEVEL_H
#define LEVEL_H

#include <QGraphicsScene>
#include <QGraphicsWidget>
#include <QList>
#include <QPointer>

class Collectible;

// A pipe Mario can travel through (World 1-2's hidden coin room):
// stand on it and press Down, or walk into a sideways pipe pressing Right.
struct PipeLink
{
    enum class Direction { Down, Right };
    QRectF entrance;        // the top of the pipe, or the mouth of a sideways pipe
    Direction direction;
    QPointF exit;           // where Mario's feet come out
};

class Flag;
class Obstacle;

class Level
{
public:
    static constexpr int TILE_SIZE = 32;

    explicit Level(QGraphicsScene *scene);
    ~Level();

    Level(const Level &) = delete;
    Level &operator=(const Level &) = delete;

    bool loadFromFile(const QString &path, QString *error = nullptr);
    void updateAll();

    QRectF getBounds() const { return bounds; }
    QPointF getPlayerSpawn() const { return playerSpawn; }
    const QList<QPointF> &getEnemySpawns() const { return enemySpawns; }
    const QList<QPointF> &getKoopaSpawns() const { return koopaSpawns; }
    const QList<QPointF> &getParatroopaSpawns() const { return paratroopaSpawns; }
    const QList<QPointF> &getPiranhaSpawns() const { return piranhaSpawns; }
    const QList<QPointF> &getBlueGoombaSpawns() const { return blueGoombaSpawns; }
    const QList<Obstacle *> &getObstacles() const;
    void removeObstacle(Obstacle *obstacle);     // e.g. a broken brick
    const QList<Collectible *> &getCollectibles() const;
    void addCollectible(Collectible *item);    // e.g. a mushroom coming out of a ? block
    Flag *getFlag() const { return root ? flag : nullptr; }
    double getCastleDoorX() const { return castleDoorX; }   // where Mario enters the castle
    const QList<PipeLink> &getPipeLinks() const { return pipeLinks; }

private:
    QPointer<QGraphicsScene> scene;
    QPointer<QGraphicsWidget> root;
    QRectF bounds;
    QPointF playerSpawn;
    QList<QPointF> enemySpawns;
    QList<QPointF> koopaSpawns;
    QList<QPointF> paratroopaSpawns;    // 'y' in the map
    QList<QPointF> piranhaSpawns;       // 'p' above a pipe: top-left corner of that pipe
    QList<QPointF> blueGoombaSpawns;    // 'g' in the map (underground Goombas)
    QList<Obstacle *> obstacles;
    QList<Collectible *> collectibles;
    Flag *flag = nullptr;
    double castleDoorX = -1;
    QList<PipeLink> pipeLinks;      // '@warp' lines in the map
};

#endif
