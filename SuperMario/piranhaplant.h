#ifndef PIRANHAPLANT_H
#define PIRANHAPLANT_H

#include "enemy.h"
#include <QPixmap>

// Piranha Plant (World 1-2): lives in a pipe, comes up, waits, goes back down.
// It can't be stomped (touching it always hurts) but fireballs and the Starman
// defeat it. Like the original, it stays inside while Mario is right next to it.
class PiranhaPlant : public Enemy
{
public:
    PiranhaPlant(double pipeLeftX, double pipeTopY);    // the top-left corner of its pipe

    void update() override;
    void stomp() override {}                            // never called: it can't be stomped
    bool canBeStomped() const override { return false; }

    void setMarioNearby(bool nearby) { marioNearby = nearby; }

private:
    enum class Phase { Hidden, Rising, Up, Sinking };
    Phase phase = Phase::Hidden;

    double baseX;           // centred on the 2-tile-wide pipe
    double pipeTop;
    double shown = 0;       // how many pixels are out of the pipe (0 .. HEIGHT)
    int timer = 0;
    int animationCounter = 0;
    bool marioNearby = false;
    QPixmap frame1;         // mouth open
    QPixmap frame2;         // mouth closed

    void showPart();        // draw only the part that is out of the pipe

    static const int HEIGHT = 48;
    static const int WAIT_FRAMES = 90;          // 1.5 s hidden, 1.5 s up
    static constexpr double MOVE_SPEED = 1.0;   // pixels per frame
};

#endif // PIRANHAPLANT_H
