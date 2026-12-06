#include "leaderboard.h"
#include "game.h"
#include <algorithm>
#include <utility>
#include <cmath>

Game::Game(const QString &playerName, QWidget *parent) : QGraphicsView(parent)
{
    leaderboardPlayerName = playerName;

    state = GameState::START_SCREEN;
    scene = new QGraphicsScene(this);
    scene->setSceneRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
    setScene(scene);

    levelNumber = 1;

    // HUD: score, health bar, lives, level (always on screen)
    hud = new HUD(scene, playerName);     // the logged-in name instead of "MARIO"

    // Sound: music + effects
    sound = new SoundManager(this);

    // TIME countdown: hurry-up sound at 100, Mario dies at 0
    timer = new LevelTimer(this);
    connect(timer, &LevelTimer::hurryUp, this, [this]() { sound->play("hurryup"); });
    connect(timer, &LevelTimer::timeUp, this, [this]() {
        if (state == GameState::PLAYING) {
            timeRanOut = true;          // show TIME UP after the death animation
            handlePlayerDeath();
        }
    });

    setFixedSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    setFrameStyle(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setWindowTitle("Super Mario");
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    // Camera (must come AFTER setFixedSize, it reads the window size)
    camera = new Camera(this);


    // Mario
    player = new Player(100, 300, ":/images/mario.png");
    player->setZValue(10);          // above blocks, below HUD (100)
    scene->addItem(player);
    // TEMPORARY floor with a pit (visual only)


    // Message in the middle of the screen
    message = new MessageScreen();
    scene->addItem(message);

    // Title logo over Level 1 (like the original), black screens for WORLD / GAME OVER
    title = new TitleScreen();
    scene->addItem(title);
    title->showAt(0);

    intro = new LevelIntroScreen();
    scene->addItem(intro);

    // Load the first level (creates the world and places Mario)
    loadLevel(levelNumber);

    // 4. Game loop timer
    gameTimer = new QTimer(this);
    connect(gameTimer, &QTimer::timeout, this, &Game::gameLoop);
    gameTimer->start(FRAME_MS);

    setFocusPolicy(Qt::StrongFocus);
    setFocus();
}
Game::~Game()
{
    clearEnemies();
    delete level;
    delete hud;
    delete camera;

}
void Game::gameLoop()
{
    // Mario's death animation runs on its own; everything else is frozen
    if (state == GameState::DYING) {
        updateDeathAnimation();
        return;
    }

    // End of the level: each step runs on its own
    if (state == GameState::FLAGPOLE) {
        updateFlagpole();
        return;
    }
    if (state == GameState::WALK_TO_CASTLE) {
        updateWalkToCastle();
        return;
    }
    if (state == GameState::TIME_BONUS) {
        updateTimeBonus();
        return;
    }
    if (state == GameState::PIPE_TRAVEL) {
        updatePipeTravel();
        return;
    }

    if (state != GameState::PLAYING)
        return;

    PlayerShape shapeBefore = player->getShape();

    // 1. Moving platforms move first (so they can carry Mario this frame)
    level->updateAll();

    // 2. Remember where Mario was, then let him move
    QRectF previousBounds = player->getBounds();
    handleInput();
    player->update();

    // 3. Collisions with the level (Mohamed's CollisionManager)
    double speedYBefore = player->getVelocityY();
    CollisionManager::resolveObstacles(player, previousBounds, level->getObstacles());

    // Down on a pipe / Right into a sideways pipe: travel through it
    if (checkPipeEntry())
        return;

    // Mario was going up and the collision stopped him -> he hit a block with his head
    if (speedYBefore < 0 && player->getVelocityY() == 0)
        hitBlockAbove();
    CollisionManager::checkHazards(player, level->getObstacles());

    // Enemies: move, collide with blocks, then check against Mario
    // Like the original game, an enemy only starts walking once it
    // comes onto the screen (so it doesn't wander off before Mario arrives)
    double screenRight = camera->getLeft() + WINDOW_WIDTH;

    for (Enemy *enemy : std::as_const(enemies)) {
        if (enemy->isDead())
            continue;

        if (enemy->x() > screenRight + 32)
            continue;                       // still waiting off-screen

        // A Piranha Plant stays in its pipe while Mario is right next to it
        if (PiranhaPlant *plant = dynamic_cast<PiranhaPlant *>(enemy)) {
            double distance = std::abs(player->getBounds().center().x() - (plant->x() + 16));
            plant->setMarioNearby(distance < 56);
        }

        QRectF enemyPrevious = enemy->getBounds();
        enemy->update();

        double speedBefore = enemy->getVelocityX();
        CollisionManager::resolveObstacles(enemy, enemyPrevious, level->getObstacles());

        // Walked into a block or pipe (collision stopped it) -> turn around
        // (a sliding Koopa shell bounces off walls the same way)
        if (speedBefore != 0 && enemy->getVelocityX() == 0)
            enemy->reverseDirection();

        // Spikes are walls for enemies too (CollisionManager only hurts Mario with them)
        for (Obstacle *obstacle : level->getObstacles()) {
            StaticObstacle *spike = dynamic_cast<StaticObstacle *>(obstacle);
            if (spike && spike->isHazard() &&
                enemy->getBounds().intersects(spike->getBounds())) {
                enemy->setX(enemy->x() - (enemy->getBounds().left() - enemyPrevious.left()));
                enemy->reverseDirection();
                break;
            }
        }

        // Start of the level is a wall
        if (enemy->x() < 0) {
            enemy->setX(0);
            enemy->reverseDirection();
        }

        // Fell into a pit -> gone
        if (enemy->y() > level->getBounds().bottom()) {
            enemy->vanish();
            continue;
        }

        // Starman: every enemy Mario touches is knocked out
        if (player->isInvincible() && player->getBounds().intersects(enemy->getBounds())) {
            enemy->vanish();
            addPoints(200, enemy->pos() + QPointF(0, -16));
            sound->play("kick");
            continue;
        }

        // Koopa: was it a still shell before Mario touched it? (then touching = kick)
        Koopa *koopa = dynamic_cast<Koopa *>(enemy);
        bool wasSliding = koopa && koopa->isSlidingShell();

        if (CollisionManager::checkEnemyCollision(player, enemy, previousBounds)) {
            addPoints(100, enemy->pos() + QPointF(0, -16));
            sound->play(koopa ? "kick" : "stomp");
        } else if (koopa && !wasSliding && koopa->isSlidingShell()) {
            // Mario kicked a still shell from the side
            addPoints(400, enemy->pos() + QPointF(0, -16));
            sound->play("kick");
        }
    }

    // Enemies touching each other
    for (int i = 0; i < enemies.size(); ++i) {
        for (int j = i + 1; j < enemies.size(); ++j) {
            Enemy *a = enemies[i];
            Enemy *b = enemies[j];
            if (a->isDead() || b->isDead())
                continue;
            if (!a->getBounds().intersects(b->getBounds()))
                continue;

            // A sliding Koopa shell knocks out whatever it hits
            Koopa *shellA = dynamic_cast<Koopa *>(a);
            Koopa *shellB = dynamic_cast<Koopa *>(b);
            bool aSliding = shellA && shellA->isSlidingShell();
            bool bSliding = shellB && shellB->isSlidingShell();

            if (aSliding || bSliding) {
                Enemy *victim = aSliding ? b : a;
                if (aSliding && bSliding)
                    victim = b;             // two shells: just knock one out
                addPoints(500, victim->pos() + QPointF(0, -16));
                sound->play("kick");
                victim->vanish();
                continue;
            }

            // Otherwise two enemies walking into each other both turn around
            bool aIsLeft = a->x() < b->x();
            bool approaching = (aIsLeft && a->getVelocityX() > 0) ||
                               (!aIsLeft && a->getVelocityX() < 0);
            if (approaching) {
                a->reverseDirection();
                b->reverseDirection();
            }
        }
    }

    // Fireballs: fly, bounce, knock out enemies
    updateFireballs();

    // Collectibles: coins and power-ups
    for (Collectible *item : level->getCollectibles()) {
        if (item->isCollected() || !item->isVisible())
            continue;

        // Power-ups move by themselves (rise out of the block, then slide)
        PowerUp *powerUp = dynamic_cast<PowerUp *>(item);
        if (powerUp) {
            powerUp->move(level->getObstacles(), level->getBounds().bottom());
            if (powerUp->isEmerging())
                continue;                   // can't be taken while coming out
        }

        if (player->getBounds().intersects(item->getBounds())) {
            int collectedPoints = item->collect();
            if (collectedPoints > 0)
                addPoints(collectedPoints, item->scenePos());
            if (powerUp) {
                powerUp->applyTo(player);   // e.g. Mushroom -> Big Mario
                sound->play(dynamic_cast<OneUpMushroom *>(powerUp) ? "1up" : "powerup");
            } else {
                sound->play("coin");
                collectCoin();
            }
        }
    }

    // Two power-ups sliding into each other both turn around (like Goombas),
    // so two mushrooms never end up on top of each other
    const QList<Collectible *> &items = level->getCollectibles();
    for (int i = 0; i < items.size(); ++i) {
        PowerUp *a = dynamic_cast<PowerUp *>(items[i]);
        if (!a || a->isCollected() || !a->isVisible() || a->isEmerging())
            continue;
        for (int j = i + 1; j < items.size(); ++j) {
            PowerUp *b = dynamic_cast<PowerUp *>(items[j]);
            if (!b || b->isCollected() || !b->isVisible() || b->isEmerging())
                continue;
            if (!a->getBounds().intersects(b->getBounds()))
                continue;
            bool aIsLeft = a->x() < b->x();
            bool approaching = (aIsLeft && a->getVelocityX() > b->getVelocityX()) ||
                               (!aIsLeft && a->getVelocityX() < b->getVelocityX());
            if (approaching) {
                a->reverseDirection();
                b->reverseDirection();
            }
        }
    }

    // Big Mario was hit and shrank this frame
    if (shapeBefore != PlayerShape::SMALL && player->getShape() == PlayerShape::SMALL)
        sound->play("powerdown");

    // Flag: touching it finishes the level
    Flag *flag = level->getFlag();
    if (flag && player->getBounds().intersects(flag->getBounds()) && flag->activate()) {
        levelComplete();
        return;
    }

    // 4. Invisible walls: screen's left edge, and the end of the level
    if (player->x() < camera->getLeft())
        player->setX(camera->getLeft());

    double levelRight = level->getBounds().right();
    double marioWidth = player->boundingRect().width();
    if (player->x() + marioWidth > levelRight)
        player->setX(levelRight - marioWidth);

    // 5. Death: fell below the level, or health reached 0
    if (player->y() > level->getBounds().bottom() || player->isDead()) {
        handlePlayerDeath();
        return;
    }

    // 6. Camera + HUD
    updateCamera();
    hud->refresh(player->getHealth(), player->getMaxHealth(),
                 player->getLives(), levelNumber,
                 coins, timer->timeLeft());
}
void Game::keyPressEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat())
        return;

    // P pauses / continues (only while playing)
    if (event->key() == Qt::Key_P) {
        togglePause();
        return;
    }

    // X: Fire Mario throws a fireball (one per key press)
    if (event->key() == Qt::Key_X) {
        if (state == GameState::PLAYING)
            shootFireball();
        return;
    }

    keysPressed.insert(event->key());
}

void Game::togglePause()
{
    if (state == GameState::PLAYING) {
        state = GameState::PAUSED;      // the game loop stops updating everything
        keysPressed.clear();            // don't keep walking when we come back
        timer->pause();                 // TIME stops
        sound->pauseMusic();
        sound->play("pause");
        message->showMessage("PAUSED\nPress P to continue");
    }
    else if (state == GameState::PAUSED) {
        state = GameState::PLAYING;
        message->hideMessage();
        timer->resume();
        sound->play("pause");
        sound->resumeMusic();
    }
}

void Game::keyReleaseEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat())
        return;
    keysPressed.remove(event->key());
}

void Game::handleInput()
{
    bool left  = keysPressed.contains(Qt::Key_Left)  || keysPressed.contains(Qt::Key_A);
    bool right = keysPressed.contains(Qt::Key_Right) || keysPressed.contains(Qt::Key_D);
    bool jump  = keysPressed.contains(Qt::Key_Space) || keysPressed.contains(Qt::Key_Up)
                || keysPressed.contains(Qt::Key_W);
    // Shift = run (faster), like holding B in the original
    player->setRunning(keysPressed.contains(Qt::Key_Shift));

    // Horizontal movement
    if (left)
        player->moveLeft();
    else if (right)
        player->moveRight();
    else
        player->stopMoving();

    if (jump && player->isOnGround()) {
        player->jump();
        sound->play("jump");
    }
}

void Game::mousePressEvent(QMouseEvent *event)
{
    if (state == GameState::START_SCREEN) {
        title->hide();
        showLevelIntro();       // WORLD 1-1 first, then the game starts
    }
    else if (state == GameState::GAME_OVER) {
        resetGame();
    }
    else if (state == GameState::VICTORY) {
        exitGame();
    }

    QGraphicsView::mousePressEvent(event);
}

void Game::startGame()
{
    timer->resume();            // TIME starts counting
    message->hideMessage();
    state = GameState::PLAYING;
    setFocus();
    sound->playMusic();          // ← NEW: background music
}
void Game::updateCamera()
{
    camera->follow(player);
    hud->followCamera(mapToScene(0, 0).x());
}


void Game::handlePlayerDeath()
{
    timer->pause();
    state = GameState::DYING;   // freeze the level, only Mario moves
    keysPressed.clear();

    sound->stopMusic();
    sound->play("death");

    player->showDeathPose();
    deathVelocity = -10;        // the little hop up
    deathFrames = 0;
}

void Game::updateDeathAnimation()
{
    deathFrames++;

    // Short pause in the dead pose (0.5 s), then hop up and fall slowly
    if (deathFrames > 30) {
        player->moveBy(0, deathVelocity);
        deathVelocity += 0.35;          // weaker than normal gravity = slower fall
    }

    // When the death sound is over (~2.8 s), continue the game
    if (deathFrames > 170)
        finishDeath();
}

void Game::finishDeath()
{
    player->loseLife();

    // Ran out of time: show TIME UP for 2 seconds first
    if (timeRanOut) {
        timeRanOut = false;
        state = GameState::LEVEL_INTRO;
        intro->showTimeUp(viewLeft());
        QTimer::singleShot(2000, this, &Game::continueAfterDeath);
        return;
    }

    continueAfterDeath();
}

void Game::continueAfterDeath()
{
    if (player->getLives() == 0) {
        sound->play("gameover");
        gameOver();
        return;
    }

    player->resetShape();   // a new life starts small
    restartLevel();     // rebuild the level, Mario back at the start
    showLevelIntro();   // WORLD 1-1  Mario x 2, then play again
}

void Game::showLevelIntro()
{
    state = GameState::LEVEL_INTRO;     // frozen: clicks and keys do nothing
    keysPressed.clear();
    message->hideMessage();             // e.g. "LEVEL 1 COMPLETE!"

    // The game loop isn't running the HUD now, so update it once here
    hud->refresh(player->getHealth(), player->getMaxHealth(),
                 player->getLives(), levelNumber, coins, timer->timeLeft());
    hud->followCamera(viewLeft());

    intro->showIntro(levelNumber, player->getLives(), viewLeft());

    QTimer::singleShot(INTRO_MS, this, [this]() {
        intro->hide();
        startGame();                    // state = PLAYING, TIME and music start
    });
}

double Game::viewLeft()
{
    return mapToScene(0, 0).x();        // scene x of the window's left edge
}
void Game::restartLevel()
{
    // Rebuild the current level: coins and Goombas come back,
    // Mario returns to the start with full health, camera resets.
    loadLevel(levelNumber);
}


void Game::gameOver()
{
    Leaderboard::saveScore(leaderboardPlayerName, hud->getScore()->getScore());

    state = GameState::GAME_OVER;      // freezes the game loop

    // Show the final numbers (the loop is frozen, so refresh once here)
    hud->refresh(player->getHealth(), player->getMaxHealth(),
                 player->getLives(), levelNumber,
                 coins, timer->timeLeft());

    intro->showGameOver(viewLeft());   // black GAME OVER screen
}

void Game::resetGame()
{
    coins = 0;
    levelNumber = 1;
    hud->getScore()->reset();   // the ONLY place the score is reset
    player->resetLives();
    player->resetShape();

    loadLevel(levelNumber);     // rebuild Level 1 from scratch
    showLevelIntro();           // WORLD 1-1, then play
}

bool Game::loadLevel(int n)
{
    clearEnemies();
    delete level;
    level = new Level(scene);

    QString error;
    QString path = QString(":/levels/level%1.txt").arg(n);
    if (!level->loadFromFile(path, &error)) {
        qDebug() << "Could not load level" << n << ":" << error;
        return false;                                  // ← changed
    }

    camera->setLevelWidth(level->getBounds().width());
    QPointF spawn = level->getPlayerSpawn();
    player->setSpawnPoint(spawn.x(), spawn.y());
    player->respawn();
    camera->reset();

    spawnEnemies();
    timer->reset(LEVEL_TIME[n - 1]);   // every level (and every retry) starts with its own TIME

    // Moving platforms are faster in harder levels
    for (Obstacle *obstacle : level->getObstacles()) {
        if (MovingPlatform *platform = dynamic_cast<MovingPlatform *>(obstacle))
            platform->setSpeed(PLATFORM_SPEED[n - 1]);
    }
    return true;                                       // ← new
}

void Game::spawnEnemies()
{
    for (const QPointF &pos : level->getEnemySpawns()) {
        Goomba *goomba = new Goomba(pos.x(), pos.y());
        goomba->setZValue(5);          // above blocks, below Mario (10)
        scene->addItem(goomba);
        enemies.append(goomba);
    }

    // 'g' in the map: blue Goombas (underground)
    for (const QPointF &pos : level->getBlueGoombaSpawns()) {
        Goomba *goomba = new Goomba(pos.x(), pos.y(), true);
        goomba->setZValue(5);
        scene->addItem(goomba);
        enemies.append(goomba);
    }

    for (const QPointF &pos : level->getPiranhaSpawns()) {
        PiranhaPlant *plant = new PiranhaPlant(pos.x(), pos.y());
        plant->setZValue(5);
        scene->addItem(plant);
        enemies.append(plant);
    }

    for (const QPointF &pos : level->getParatroopaSpawns()) {
        Paratroopa *paratroopa = new Paratroopa(pos.x(), pos.y());
        paratroopa->setZValue(5);
        scene->addItem(paratroopa);
        enemies.append(paratroopa);
    }

    for (const QPointF &pos : level->getKoopaSpawns()) {
        Koopa *koopa = new Koopa(pos.x(), pos.y());
        koopa->setZValue(5);
        scene->addItem(koopa);
        enemies.append(koopa);
    }

    // Increasing difficulty: the higher the level, the faster and stronger every enemy
    for (Enemy *enemy : std::as_const(enemies)) {
        enemy->speedUp(ENEMY_SPEED[levelNumber - 1]);
        enemy->setContactDamage(ENEMY_DAMAGE[levelNumber - 1]);
    }
}

void Game::clearEnemies()
{
    qDeleteAll(enemies);   // delete every enemy (also removes it from the scene)
    enemies.clear();       // empty the list
    clearFireballs();
}

void Game::shootFireball()
{
    if (player->getShape() != PlayerShape::FIRE || fireballs.size() >= MAX_FIREBALLS)
        return;

    // Starts at Mario's hand, flying the way he is facing
    int direction = player->isFacingRight() ? 1 : -1;
    QRectF mario = player->getBounds();
    double x = direction > 0 ? mario.right() : mario.left() - 16;
    Fireball *fireball = new Fireball(x, mario.top() + 16, direction);
    scene->addItem(fireball);
    fireballs.append(fireball);
    sound->play("fireball");
}

void Game::updateFireballs()
{
    double screenLeft = camera->getLeft();
    double screenRight = screenLeft + WINDOW_WIDTH;

    for (Fireball *fireball : std::as_const(fireballs)) {
        fireball->move(level->getObstacles(), level->getBounds().bottom());

        // Left the screen
        if (fireball->x() < screenLeft - 32 || fireball->x() > screenRight + 32)
            fireball->finish();
        if (fireball->isFinished())
            continue;

        // Hit an enemy: it is knocked out (any enemy: Goomba, Koopa...)
        for (Enemy *enemy : std::as_const(enemies)) {
            if (enemy->isDead() || !enemy->isVisible())
                continue;
            if (fireball->getBounds().intersects(enemy->getBounds())) {
                enemy->vanish();
                addPoints(100, enemy->pos() + QPointF(0, -16));
                sound->play("kick");
                fireball->finish();
                break;
            }
        }
    }

    // Remove the finished ones
    for (int i = fireballs.size() - 1; i >= 0; --i) {
        if (fireballs[i]->isFinished()) {
            delete fireballs[i];
            fireballs.removeAt(i);
        }
    }
}

void Game::clearFireballs()
{
    qDeleteAll(fireballs);
    fireballs.clear();
}

void Game::levelComplete()
{
    // Mario grabbed the flagpole
    timer->pause();
    sound->stopMusic();
    sound->play("flagpole");
    keysPressed.clear();
    state = GameState::FLAGPOLE;

    Flag *flag = level->getFlag();

    // The higher he grabs the pole, the more points (like the original)
    double height = (flag->getPoleBottom() - player->getBounds().bottom())
                    / (flag->getPoleBottom() - flag->getPoleTop());
    int points = height > 0.8 ? 5000 : height > 0.6 ? 2000 :
                 height > 0.4 ? 800  : height > 0.2 ? 400  : 100;
    addPoints(points, QPointF(flag->getPoleX() + 12, player->y()));

    // Hug the pole (Mario on its left side)
    player->setVelocityX(0);
    player->setVelocityY(0);
    player->setX(flag->getPoleX() - player->boundingRect().width() + 4);
    player->showClimbPose();
}

void Game::updateFlagpole()
{
    Flag *flag = level->getFlag();

    // The flag and Mario both slide down
    bool flagDown = flag->lowerCloth(4);

    double bottom = flag->getPoleBottom();
    double feet = player->getBounds().bottom();
    if (feet < bottom)
        player->moveBy(0, std::min(4.0, bottom - feet));
    bool marioDown = player->getBounds().bottom() >= bottom;

    if (flagDown && marioDown) {
        // Hop to the other side of the pole and walk to the castle
        player->setX(flag->getPoleX() + 4);
        state = GameState::WALK_TO_CASTLE;
    }

    updateCamera();
}

void Game::updateWalkToCastle()
{
    QRectF previousBounds = player->getBounds();
    player->moveRight();
    player->update();
    CollisionManager::resolveObstacles(player, previousBounds, level->getObstacles());

    // Reached the castle door -> Mario goes inside
    if (player->getBounds().center().x() >= level->getCastleDoorX()) {
        player->hide();
        bonusTime = timer->timeLeft();
        state = GameState::TIME_BONUS;
    }

    updateCamera();
}

void Game::updateTimeBonus()
{
    if (bonusTime > 0) {
        // Every unit of TIME left is worth 50 points, counted down quickly
        int step = std::min(bonusTime, 2);
        bonusTime -= step;
        hud->getScore()->increase(50 * step);
        if (bonusTime % 10 == 0)
            sound->play("beep");

        hud->refresh(player->getHealth(), player->getMaxHealth(),
                     player->getLives(), levelNumber, coins, bonusTime);
        return;
    }

    // Done: show the message, then the next level after 2 seconds
    state = GameState::LEVEL_COMPLETE;
    message->showMessage("LEVEL " + QString::number(levelNumber) + " COMPLETE!");
    QTimer::singleShot(2000, this, &Game::nextLevel);
}

void Game::nextLevel()
{
    levelNumber++;

    // No more levels (or the next file doesn't exist yet) → the player has won
    if (levelNumber > MAX_LEVELS || !loadLevel(levelNumber)) {
        winGame();
        return;
    }

    showLevelIntro();        // WORLD 1-2, then play
}

void Game::winGame()
{
    Leaderboard::saveScore(leaderboardPlayerName, hud->getScore()->getScore());

    sound->stopMusic();
    state = GameState::VICTORY;
    message->showMessage("CONGRATULATIONS!\nYou finished the game\nScore: "
                         + QString::number(hud->getScore()->getScore())
                         + "\nClick to exit");
}

void Game::exitGame()
{
    close();      // closes the window → the program ends
}

void Game::addPoints(int points, const QPointF &where)
{
    hud->getScore()->increase(points);             // add to the score
    scene->addItem(new ScorePopup(points, where));  // show the floating number
}

void Game::hitBlockAbove()
{
    // A point just above the middle of Mario's head
    QRectF mario = player->getBounds();
    QPointF probe(mario.center().x(), mario.top() - 2);

    Brick *brokenBrick = nullptr;
    bool hitSomething = false;

    for (Obstacle *obstacle : level->getObstacles()) {
        if (!obstacle->getBounds().contains(probe))
            continue;

        hitSomething = true;
        QuestionBlock *block = dynamic_cast<QuestionBlock *>(obstacle);
        Brick *brick = dynamic_cast<Brick *>(obstacle);

        if (block && block->hit()) {
            if (block->getContent() == QuestionBlock::Content::FireFlower) {
                // A Fire Flower rises out of the block
                FireFlower *flower = new FireFlower(block->x(), block->y() + 8);
                level->addCollectible(flower);
                sound->play("powerup_appears");
            } else if (block->getContent() == QuestionBlock::Content::OneUp) {
                level->addCollectible(new OneUpMushroom(block->x(), block->y() + 8));
                sound->play("powerup_appears");
            } else if (block->getContent() == QuestionBlock::Content::Starman) {
                // A Starman bounces out of the block
                level->addCollectible(new Starman(block->x(), block->y() + 8));
                sound->play("powerup_appears");
            } else if (block->getContent() == QuestionBlock::Content::Mushroom) {
                // A Super Mushroom rises out of the block (block bounced up 8 px)
                Mushroom *mushroom = new Mushroom(block->x(), block->y() + 8);
                level->addCollectible(mushroom);
                sound->play("powerup_appears");
            } else {
                // A coin jumps out of the block
                scene->addItem(new CoinPop(block->x(), block->y() - 32));
                sound->play("coin");
                addPoints(200, block->scenePos() + QPointF(4, -28));
                collectCoin();
            }
        } else if (brick && player->getShape() != PlayerShape::SMALL) {   // Big or Fire Mario
            brokenBrick = brick;        // break it after the loop (we're reading the list)
        } else if (brick) {
            brick->bump();              // small Mario: it only bounces
            sound->play("bump");
        } else {
            sound->play("bump");
        }
        break;
    }

    if (brokenBrick)
        breakBrick(brokenBrick);
    else if (!hitSomething)
        sound->play("bump");    // hit the edge of a block
}

void Game::breakBrick(Brick *brick)
{
    // 4 pieces fly out: two up high, two lower, to the left and right
    QPointF corner = brick->scenePos();
    scene->addItem(new BrickDebris(corner.x(),      corner.y(),      -2, -10));
    scene->addItem(new BrickDebris(corner.x() + 16, corner.y(),       2, -10));
    scene->addItem(new BrickDebris(corner.x(),      corner.y() + 16, -2, -7));
    scene->addItem(new BrickDebris(corner.x() + 16, corner.y() + 16,  2, -7));

    level->removeObstacle(brick);
    sound->play("break");
    hud->getScore()->increase(50);      // like the original: 50 points, no popup
}

void Game::collectCoin()
{
    coins++;

    // Like the original: every 100 coins gives an extra life
    if (coins >= 100) {
        coins = 0;
        player->addLife();
        sound->play("1up");
    }
}

bool Game::checkPipeEntry()
{
    if (!player->isOnGround())
        return false;

    bool down  = keysPressed.contains(Qt::Key_Down)  || keysPressed.contains(Qt::Key_S);
    bool right = keysPressed.contains(Qt::Key_Right) || keysPressed.contains(Qt::Key_D);
    QRectF mario = player->getBounds();

    for (const PipeLink &link : level->getPipeLinks()) {
        bool enter = false;

        if (link.direction == PipeLink::Direction::Down && down) {
            // Standing on top of the pipe, with his middle over it
            enter = std::abs(mario.bottom() - link.entrance.top()) < 2 &&
                    mario.center().x() > link.entrance.left() &&
                    mario.center().x() < link.entrance.right();
        }
        else if (link.direction == PipeLink::Direction::Right && right) {
            // Pushing against the mouth of a sideways pipe
            enter = mario.right() >= link.entrance.left() - 2 &&
                    mario.right() <= link.entrance.left() + 8 &&
                    mario.bottom() > link.entrance.top() &&
                    mario.top() < link.entrance.bottom();
        }

        if (enter) {
            activeLink = link;
            warpFrames = 0;
            state = GameState::PIPE_TRAVEL;     // only the pipe animation runs now
            keysPressed.clear();
            player->stopMoving();
            player->setVelocityY(0);
            sound->play("pipe");
            return true;
        }
    }
    return false;
}

void Game::updatePipeTravel()
{
    const int GO_IN_FRAMES = 40;
    warpFrames++;

    // Slowly go into the pipe (down, or to the right) and fade away
    if (activeLink.direction == PipeLink::Direction::Down)
        player->moveBy(0, 1);
    else
        player->moveBy(1, 0);
    player->setOpacity(1.0 - double(warpFrames) / GO_IN_FRAMES);

    if (warpFrames < GO_IN_FRAMES)
        return;

    // Come out at the other end, standing on the exit
    player->setPos(activeLink.exit.x(),
                   activeLink.exit.y() - player->boundingRect().height());
    player->setOpacity(1.0);
    camera->jumpTo(activeLink.exit.x());
    updateCamera();
    state = GameState::PLAYING;
}
