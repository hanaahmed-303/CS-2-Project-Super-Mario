#ifndef ENEMY_H
#define ENEMY_H

#include "character.h"

class Enemy : public Character
{
protected:
    double patrolSpeed = 2.0;
    double patrolStart;
    double patrolEnd;
    int direction = -1;
    int contactDamage = 20;

public:
    Enemy(double x, double y, const QString &imagePath);

    virtual void update() = 0;
    virtual void stomp() = 0;                   // Mario jumped on it (each enemy reacts differently)
    virtual void vanish();                      // removed quietly (fell in a pit, hit by a shell)
    virtual bool touchedFromSide(const Character *mario);   // true = handled, Mario is NOT hurt
    virtual bool canBeStomped() const { return true; }      // false: jumping on it hurts (Piranha Plant)

    void patrol();
    void setPatrolRange(double start, double end);
    void reverseDirection();
    void speedUp(double factor);                // harder levels: faster enemies
    int getContactDamage() const;
    void setContactDamage(int damage);          // harder levels: enemies hurt more
};

#endif