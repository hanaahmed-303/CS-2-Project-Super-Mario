#include "level.h"

#include "background.h"
#include "collectible.h"
#include "flag.h"
#include "obstacle.h"

#include <QFile>
#include <QTextStream>
#include <algorithm>
#include <memory>
#include <utility>

Level::Level(QGraphicsScene *scene)
    : scene(scene)
{
}

Level::~Level()
{
    delete root.data();
}

bool Level::loadFromFile(const QString &path, QString *error)
{
    const auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };

    if (!scene)
        return fail(QStringLiteral("No scene available for the level."));

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return fail(QStringLiteral("%1: %2").arg(path, file.errorString()));

    // Optional header lines at the top of the map, starting with '@':
    //   @background black   -> black background (underground, World 1-2)
    //   @sky 160 195        -> columns 160 to 194 are outside (blue sky); without
    //                          the second number: until the end of the level
    //   @warp 103 14 down 196 6
    //                       -> pipe link: entering at column 103, row 14 (down or right)
    //                          brings Mario out with his feet at column 196, row 6
    QTextStream input(&file);
    QStringList rows;
    int columns = 0;
    QColor backgroundColor(92, 148, 252);       // sky blue by default
    int skyColumn = -1;
    int skyEndColumn = -1;
    QList<PipeLink> newPipeLinks;
    while (!input.atEnd()) {
        const QString row = input.readLine();
        if (row.startsWith('@')) {
            const QStringList words = row.mid(1).split(' ', Qt::SkipEmptyParts);
            if (words.size() == 2 && words[0] == "background" && words[1] == "black")
                backgroundColor = Qt::black;
            else if ((words.size() == 2 || words.size() == 3) && words[0] == "sky") {
                skyColumn = words[1].toInt();
                skyEndColumn = words.size() == 3 ? words[2].toInt() : -1;
            }
            else if (words.size() == 6 && words[0] == "warp"
                     && (words[3] == "down" || words[3] == "right")) {
                PipeLink link;
                const int col = words[1].toInt(), r = words[2].toInt();
                if (words[3] == "down") {       // top of a pipe: 2 tiles wide
                    link.direction = PipeLink::Direction::Down;
                    link.entrance = QRectF(col * TILE_SIZE, r * TILE_SIZE, 2 * TILE_SIZE, TILE_SIZE);
                } else {                        // mouth of a sideways pipe: 2 tiles tall
                    link.direction = PipeLink::Direction::Right;
                    link.entrance = QRectF(col * TILE_SIZE, r * TILE_SIZE, TILE_SIZE, 2 * TILE_SIZE);
                }
                link.exit = QPointF(words[4].toInt() * TILE_SIZE, words[5].toInt() * TILE_SIZE);
                newPipeLinks.append(link);
            }
            else
                return fail(QStringLiteral("Unknown header line: %1").arg(row));
            continue;
        }
        columns = std::max(columns, static_cast<int>(row.size()));
        rows.append(row);
    }
    if (input.status() != QTextStream::Ok)
        return fail(QStringLiteral("Could not read %1.").arg(path));

    auto newRoot = std::make_unique<QGraphicsWidget>();
    newRoot->setZValue(-1);  // Characters added directly to the scene draw above the level.
    QList<Obstacle *> newObstacles;
    QList<Collectible *> newCollectibles;
    QList<QPointF> newEnemySpawns;
    QList<QPointF> newKoopaSpawns;
    QList<QPointF> newParatroopaSpawns;
    QList<QPointF> newPiranhaSpawns;
    QList<QPointF> newBlueGoombaSpawns;
    QList<SceneryItem> scenery;
    double newCastleDoorX = -1;
    Flag *newFlag = nullptr;
    QPointF newSpawn;
    bool hasSpawn = false;

    for (int row = 0; row < rows.size(); ++row) {
        for (int column = 0; column < rows[row].size(); ++column) {
            const int x = column * TILE_SIZE;
            const int y = row * TILE_SIZE;
            Obstacle *obstacle = nullptr;

            switch (rows[row][column].unicode()) {
            case '.':
            case ' ':
                break;
            case '#':
                obstacle = new Ground(x, y);
                break;
            case 'B':
                obstacle = new Brick(x, y);
                break;
            // Underground (blue) versions of the ground, bricks and stair blocks
            case '=':
                obstacle = new Ground(x, y, QStringLiteral(":/images/ground_underground.png"));
                break;
            case 'W':
                obstacle = new Brick(x, y, QStringLiteral(":/images/brick_underground.png"));
                break;
            case 'h':
                obstacle = new HardBlock(x, y, QStringLiteral(":/images/hard_block_underground.png"));
                break;
            // Invisible solid tile: under pictures that are only scenery (the coin room's pipe)
            case 'X':
                obstacle = new HardBlock(x, y, QStringLiteral(":/images/invisible.png"));
                break;
            case 'Z':   // the coin room's exit pipe: picture + invisible solid tile
                scenery.append({QStringLiteral(":/images/pipe_room_exit.png"), QPointF(x, y + TILE_SIZE)});
                obstacle = new HardBlock(x, y, QStringLiteral(":/images/invisible.png"));
                break;
            case 'H':
                obstacle = new HardBlock(x, y);
                break;
            // Scenery (no collision): painted into the background,
            // bottom-left corner of the picture at the bottom-left of this tile
            case 'c':
                scenery.append({QStringLiteral(":/images/cloud.png"), QPointF(x, y + TILE_SIZE)});
                break;
            case 'b':
                scenery.append({QStringLiteral(":/images/bush_big.png"), QPointF(x, y + TILE_SIZE)});
                break;
            case 'u':
                scenery.append({QStringLiteral(":/images/bush_small.png"), QPointF(x, y + TILE_SIZE)});
                break;
            case 'm':
                scenery.append({QStringLiteral(":/images/hill_big.png"), QPointF(x, y + TILE_SIZE)});
                break;
            case 'n':
                scenery.append({QStringLiteral(":/images/hill_small.png"), QPointF(x, y + TILE_SIZE)});
                break;
            case 'k':
                scenery.append({QStringLiteral(":/images/castle.png"), QPointF(x, y + TILE_SIZE)});
                newCastleDoorX = x + 80;        // the door is in the middle of the castle
                break;
            case 'K':   // big castle (end of World 1-3), 9 tiles wide
                scenery.append({QStringLiteral(":/images/castle_big.png"), QPointF(x, y + TILE_SIZE)});
                newCastleDoorX = x + 144;       // the middle door
                break;
            case '|':   // tree trunk: scenery under a treetop
                scenery.append({QStringLiteral(":/images/tree_trunk.png"), QPointF(x, y + TILE_SIZE)});
                break;
            case '(':   // treetop: left edge, middle, right edge
                obstacle = new Treetop(x, y, Treetop::Part::Left);
                break;
            case '~':
                obstacle = new Treetop(x, y, Treetop::Part::Middle);
                break;
            case ')':
                obstacle = new Treetop(x, y, Treetop::Part::Right);
                break;
            case 'Q':
                obstacle = new QuestionBlock(x, y);
                break;
            case 'U':   // ? block with a Super Mushroom inside
                obstacle = new QuestionBlock(x, y, QuestionBlock::Content::Mushroom);
                break;
            case 'L':   // ? block with a 1-Up Mushroom
                obstacle = new QuestionBlock(x, y, QuestionBlock::Content::OneUp);
                break;
            case 's':   // ? block with a Starman
                obstacle = new QuestionBlock(x, y, QuestionBlock::Content::Starman);
                break;
            case 'f':   // ? block with a Fire Flower
                obstacle = new QuestionBlock(x, y, QuestionBlock::Content::FireFlower);
                break;
            case 'P': {
                // Look at the neighbouring tiles to know which piece of the pipe this is
                const bool pipeAbove = row > 0 && column < rows[row - 1].size()
                                       && rows[row - 1][column] == 'P';
                const bool pipeLeft  = column > 0 && rows[row][column - 1] == 'P';
                obstacle = new Pipe(x, y, !pipeAbove, !pipeLeft);
                break;
            }
            case 'S':
                obstacle = new Spike(x, y);
                break;
            case 'M':
                obstacle = new MovingPlatform(x, y);
                break;
            case 'v':   // lift going down
            case '^':   // lift going up
                obstacle = new Lift(x, y, rows[row][column] == '^',
                                    rows.size() * TILE_SIZE);
                break;
            case 'C': {
                auto *coin = new Coin(x, y);
                coin->setParentItem(newRoot.get());
                newCollectibles.append(coin);
                break;
            }
            case 'G':
                newEnemySpawns.append(QPointF(x, y));
                break;
            case 'g':   // blue (underground) Goomba
                newBlueGoombaSpawns.append(QPointF(x, y));
                break;
            case 'p':   // Piranha Plant: written just above the left half of its pipe
                newPiranhaSpawns.append(QPointF(x, y + TILE_SIZE));
                break;
            case 'y':   // Koopa Paratroopa (with wings)
                newParatroopaSpawns.append(QPointF(x, y));
                break;
            case 'T':   // Koopa Troopa
                newKoopaSpawns.append(QPointF(x, y));
                break;
            case 'A':
                if (hasSpawn)
                    return fail(QStringLiteral("The map has more than one player spawn (A)."));
                hasSpawn = true;
                newSpawn = QPointF(x, y);
                break;
            case 'F':
                if (newFlag)
                    return fail(QStringLiteral("The map has more than one flag (F)."));
                newFlag = new Flag(x, y);
                newFlag->setParentItem(newRoot.get());
                break;
            default:
                return fail(QStringLiteral("Unknown tile '%1' at row %2, column %3.")
                                .arg(rows[row][column]).arg(row + 1).arg(column + 1));
            }

            if (obstacle) {
                obstacle->setParentItem(newRoot.get());
                newObstacles.append(obstacle);
            }
        }
    }

    if (!hasSpawn || !newFlag)
        return fail(QStringLiteral("The map needs one player spawn (A) and one flag (F)."));

    const QSize size(columns * TILE_SIZE, rows.size() * TILE_SIZE);
    new Background(size, scenery, backgroundColor,
                   skyColumn >= 0 ? skyColumn * TILE_SIZE : -1,
                   skyEndColumn >= 0 ? skyEndColumn * TILE_SIZE : -1, newRoot.get());

    delete root.data();
    root = newRoot.release();
    scene->addItem(root.data());
    bounds = QRectF(QPointF(0, 0), QSizeF(size));
    scene->setSceneRect(bounds);
    playerSpawn = newSpawn;
    enemySpawns = std::move(newEnemySpawns);
    koopaSpawns = std::move(newKoopaSpawns);
    paratroopaSpawns = std::move(newParatroopaSpawns);
    piranhaSpawns = std::move(newPiranhaSpawns);
    blueGoombaSpawns = std::move(newBlueGoombaSpawns);
    obstacles = std::move(newObstacles);
    collectibles = std::move(newCollectibles);
    flag = newFlag;
    pipeLinks = std::move(newPipeLinks);
    castleDoorX = newCastleDoorX >= 0 ? newCastleDoorX : newFlag->x() + 6 * TILE_SIZE;
    if (error)
        error->clear();
    return true;
}

const QList<Obstacle *> &Level::getObstacles() const
{
    static const QList<Obstacle *> empty;
    return root ? obstacles : empty;
}

const QList<Collectible *> &Level::getCollectibles() const
{
    static const QList<Collectible *> empty;
    return root ? collectibles : empty;
}

void Level::removeObstacle(Obstacle *obstacle)
{
    obstacles.removeOne(obstacle);  // no more collisions with it
    delete obstacle;                // also removes it from the scene
}

void Level::updateAll()
{
    for (Obstacle *obstacle : getObstacles())
        obstacle->update();
}

void Level::addCollectible(Collectible *item)
{
    if (!root)
        return;
    item->setParentItem(root.data());   // belongs to the level (deleted with it)
    collectibles.append(item);
}
