#ifndef PARATROOPA_H
#define PARATROOPA_H

#include "koopa.h"
#include <QPixmap>

// Koopa Paratroopa (World 1-3): a Koopa with wings that hops forward.
// Stomp it once: it loses its wings and becomes a normal Koopa.
// Stomp it again: shell, kick... everything a Koopa does (inherited).
class Paratroopa : public Koopa
{
public:
    Paratroopa(double x, double y);

    void update() override;
    void stomp() override;

private:
    bool hasWings = true;
    QPixmap wingFrame1;
    QPixmap wingFrame2;
    int wingCounter = 0;

    static constexpr double HOP_SPEED = -9.0;   // upward speed of each hop
};

#endif // PARATROOPA_H
