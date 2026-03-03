#ifndef ACTOR_H_
#define ACTOR_H_

#include "GraphObject.h"
#include "GameConstants.h"   // IID_* and DEFAULT_SPRITE_SCALE

// Students:  Add code to this file, Actor.cpp, StudentWorld.h, and StudentWorld.cpp
class StudentWorld;  // forward declaration to avoid circular dependency

// 1. Base class for all game objects in the world. 
// Must derive from GraphObject
// Must doSomething() method pure virtual
class Actor : public GraphObject
{
public: // non-default params first. Just added world obj
    Actor(StudentWorld* world, 
        int imageID, 
        Coord startCoord,
        int dir = right, 
        double size = DEFAULT_SPRITE_SCALE);

    virtual ~Actor() = default; // For inheritance needs virtual
	virtual void doSomething() = 0; // pure virtual function makes Actor an abstract class

    // Capability queries (keep these generic; StudentWorld can use them later)
    virtual bool blocksMovement() const { return false; }  // "solid. blocks movement from all directions"
    virtual bool providesSupport() const { return false; } // "can be stood on"
    virtual bool isAlive() const { return true; }
    virtual bool isLaunchable() const { return false; } // "can be launched by trampoline or spring"
    virtual bool isClimbable() const { return false; } // "can be climbed"
    virtual bool attractsLemmingFrom(Coord lemmingPos) const { return false; } // Default: this actor does NOT attract lemmings.

protected:
    StudentWorld* getWorld() const; // graphObject might have TODO

private:
    // Rule 5: data members must be private
    StudentWorld* m_world;
	bool m_alive = true; // Actors start alive by default
};

// � The player�s builder cursor
class Player : public Actor
{
public:
    explicit Player(StudentWorld* world); // Makes sure its world object
    virtual void doSomething() override;

private:
    void handleKey(int ch);
    bool handleDirKey(int ch);
    bool handleToolKey(int ch);
    bool handleOtherKey(int ch); // for future keys that change game state

    void tryMove(int dir);
    void tryPlaceTool(int ch);
};

class TickingActor : public Actor{
    public:
        TickingActor(StudentWorld* world,
                 int imageID,
                 Coord startCoord,
                 int dir = right,
                 double size = DEFAULT_SPRITE_SCALE)
        : Actor(world, imageID, startCoord, dir, size)
    {
    }
    protected:
        int getTicks() const {return m_ticks;}
        void tick() {++m_ticks;}
        void resetTicks() {m_ticks = 0;}

    private:
        int m_ticks = 0;
};

//� Lemming
class Lemming : public TickingActor {
public:
    Lemming(Coord startCoord, StudentWorld* world);
    virtual void doSomething() override;
    virtual bool isAlive() const override {return living;}
    virtual bool isLaunchable() const override { return true; }

private:
    enum State { WALKING, FALLING, BOUNCING, CLIMBING };
    State m_state; // new state obj
    void setState(State s)   {m_state = s;}

    bool living = true;
    int m_fallDist = 0;
    int m_bounceHeight = 0;

    void setDead();

    void doWalking();
    void doFalling();
    void doClimbing();
    void doBouncing();

    static int flippedDir(int d) { return (d == left ? right : left); }
};

//� A lemming factory(that steadily produces lemmings over time)
class LemmingFactory : public TickingActor {
public:
    LemmingFactory(Coord startCoord, StudentWorld* world);
    virtual void doSomething() override;
    int getSpawned() const {return m_spawned;}
    
private:
    void spawnLemming();
    void incSpawn() {m_spawned++;}
    int m_spawned = 0;
};

//� Floor bricks (terrain)
class FloorBrick : public Actor
{
public:
    FloorBrick(Coord startCoord, StudentWorld* world);

    virtual void doSomething() override { /* does nothing */ }

    virtual bool blocksMovement() const override { return true; }
    virtual bool providesSupport() const override { return true; }
};

//� Ice monsters (roaming hazards)
class IceMonster : public Actor
{
public:
    IceMonster(Coord startCoord, StudentWorld* world);

    virtual void doSomething() override;
};

//� Bonfires (stationary hazards)

class Bonfire : public Actor
{
public:
    Bonfire(Coord startCoord, StudentWorld* world);
    virtual void doSomething() override {}
};

// ------------------------------------------------------------
// Tools & Exit
// ------------------------------------------------------------

//� Trampolines(a tool tile that launches lemmings)
class Trampoline : public Actor
{
public:
    Trampoline(Coord startCoord, StudentWorld* world);
    virtual void doSomething() override {}
};
//� Nets(a tool tile that allows climbing)
class Net : public Actor
{
public:
    Net(Coord startCoord, StudentWorld* world);
    virtual void doSomething() override {}
};
//� One - way doors(left - and right - facing)
class OneWayDoor : public Actor
{
public:
    OneWayDoor(Coord startCoord, StudentWorld* world, int dir);
    virtual void doSomething() override {}
};
//� Pheromones(a tool tile that attracts lemmings horizontally)
class Pheromone : public Actor
{
public:
    Pheromone(Coord startCoord, StudentWorld* world);
    virtual bool attractsLemmingFrom(Coord lemmingPos) const override;
    virtual void doSomething() override {};
};
//� Springs(a tool tile that launches lemmings)
class Spring : public Actor
{
public:
    Spring(Coord startCoord, StudentWorld* world);
    virtual void doSomething() override {}
};
//� Exits(lemmings use this to exit the level)
class Exit : public Actor
{
public:
    Exit(Coord startCoord, StudentWorld* world);
    virtual void doSomething() override {}
};


#endif // ACTOR_H_
