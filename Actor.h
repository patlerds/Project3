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
    virtual bool isBurnable() const { return false; }
    virtual bool isFreezable() const { return false; }

    // Returns true and sets outDir if this actor wants to redirect a lemming.
    // Pheromone: attracts within 5 tiles (dx != 0). OneWayDoor: redirects on contact (dx == 0).
    virtual bool wantsToRedirect(Coord /*lemmingPos*/, int& /*outDir*/) const { return false; }
    virtual int getLaunchHeight() const { return 0; } // "how high this actor launches a lemming (0 = not a launcher)"
    virtual void onFireContact() {}
    virtual void onIceContact() {}
    virtual bool isExit() const { return false; }

protected:
    StudentWorld* getWorld() const; // graphObject might have TODO
    static int flippedDir(int d) { return (d == left ? right : left); } // helper to turn around

private:
    // Rule 5: data members must be private
    StudentWorld* m_world;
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
    virtual bool isBurnable() const override { return true; }
    virtual bool isFreezable() const override { return true; }
    virtual void onFireContact() override { if (isBurnable()) setDead(); }
    virtual void onIceContact() override { if (isFreezable()) setDead(); }

private:
    enum State { WALKING, FALLING, BOUNCING, CLIMBING };
    State m_state; // new state obj
    void setState(State s)   {m_state = s;}

    bool living = true;
    int m_fallDist = 0;
    int m_bounceTarget = 0;  // upward steps to travel (set by launcher)
    int m_bounceSteps  = 0;  // upward steps already attempted

    void setDead();
    void setSaved();
    void startBounce(int bounceDistance);
    void processEnv();

    void doWalking();
    void doFalling();
    void doClimbing();
    void doBouncing();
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

// Base class for actors that kill lemmings on contact
class Hazard : public TickingActor
{
public:
    Hazard(StudentWorld* world, int imageID, Coord startCoord,
           int dir = right, double size = DEFAULT_SPRITE_SCALE);
};

//➋ Ice monsters (roaming hazards)
class IceMonster : public Hazard
{
public:
    IceMonster(Coord startCoord, StudentWorld* world);
    virtual void doSomething() override;
};

//➋ Bonfires (stationary hazards)
class Bonfire : public Hazard
{
public:
    Bonfire(Coord startCoord, StudentWorld* world);
    virtual void doSomething() override;
};

// ------------------------------------------------------------
// Tools & Exit
// ------------------------------------------------------------

// Base class for all passive tool tiles
class Tool : public Actor
{
public:
    Tool(StudentWorld* world, int imageID, Coord startCoord,
         int dir = right, double size = DEFAULT_SPRITE_SCALE);
    virtual void doSomething() override {}  // tools are passive by default
};

// Base class for launcher tools (Spring, Trampoline)
class Launcher : public Tool
{
public:
    Launcher(StudentWorld* world, int imageID, Coord startCoord,
             int dir = right, double size = DEFAULT_SPRITE_SCALE);
    virtual int getLaunchHeight() const override = 0;  // each subclass sets its own height
};

//� Trampolines(a tool tile that launches lemmings)
class Trampoline : public Launcher
{
public:
    Trampoline(Coord startCoord, StudentWorld* world);
    virtual int getLaunchHeight() const override { return 8; }
};
//� Nets(a tool tile that allows climbing)
class Net : public Tool
{
public:
    Net(Coord startCoord, StudentWorld* world);
    virtual bool isClimbable() const override { return true; }
};
//� One - way doors(left - and right - facing)
class OneWayDoor : public Tool
{
public:
    OneWayDoor(Coord startCoord, StudentWorld* world, int dir);
    virtual bool wantsToRedirect(Coord lemmingPos, int& outDir) const override;
};
//� Pheromones(a tool tile that attracts lemmings horizontally)
class Pheromone : public Tool
{
public:
    Pheromone(Coord startCoord, StudentWorld* world);
    virtual bool wantsToRedirect(Coord lemmingPos, int& outDir) const override;
};
//� Springs(a tool tile that launches lemmings)
class Spring : public Launcher
{
public:
    Spring(Coord startCoord, StudentWorld* world);
    virtual int getLaunchHeight() const override { return 4; }
};
//� Exits(lemmings use this to exit the level)
class Exit : public Actor
{
public:
    Exit(Coord startCoord, StudentWorld* world);
    virtual void doSomething() override {}
    virtual bool isExit() const override { return true; }
};


#endif // ACTOR_H_
